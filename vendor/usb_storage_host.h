/* SPDX-License-Identifier: GPL-3.0-only
 * USB host / MSC BOT transport adapted from PHREAK by dag, source
 * https://github.com/dagnazty/phreak-fm1/blob/a5b32b3c1ed9b4618fc6dfc0089ddec3646a615d/firmware/src/usbstick.c
 * Retains upstream license; no WAV conversion or playback code.
 */
enum { US_DEVCTL = 15, US_TXTYPE = 24, US_RXTYPE = 26, US_RXCOUNT2 = 23, US_EOUT = 1, US_EIN = 2 };
static uint8_t us_ep0[64 + 4] __attribute__((aligned(4)));
static uint8_t us_txb[64] __attribute__((aligned(4)));
static uint8_t us_rxb[64 + 4] __attribute__((aligned(4)));
static uint8_t us_sec[512] __attribute__((aligned(4)));
static uint8_t us_buf[64], us_cbw[32];
static uint32_t us_mps, us_bin, us_bout, us_lba = ~0u, us_tag, us_blocks;
static const char *us_err;
#define US_DIM 0u

static void us_wait_ms(uint32_t ms)
{
    while (ms--) {
        fm1_wdt_feed();
#if defined(MASHINA_USB_BACKUP) && MASHINA_USB_BACKUP
        usb_backup_ble_tick();
#endif
        fm1_delay_us(1000u);
    }
}

/* MASHINA LOADER probe: no synthesizer UI or BLE dependencies. */
static void us_line(uint32_t row,const char *s,uint16_t c){(void)row;(void)c;probe_status(s);}

static uint32_t us_le(const uint8_t *p, uint32_t n)   /* little-endian, n bytes */
{
    uint32_t v = 0;
    while (n--)
        v = v << 8 | p[n];
    return v;
}

static int us_fail(const char *e)
{
    us_err = e;
    return -1;
}

/* wait for a set bit (or a cleared one, clr) of an SIE register; stall / error bits fail */
static int us_poll(uint32_t reg, uint32_t set, uint32_t clr, uint32_t bad)
{
    uint32_t t = fm1_ticks(), r;
    for (;;) {
        fm1_wdt_feed();
        r = sie_rd(reg);
        if (r & bad) {
            sie_wr(reg, 0);
            return us_fail("NO ANSWER");
        }
        if ((r & set) || (clr && !(r & clr)))
            return 0;
#if defined(MASHINA_USB_BACKUP) && MASHINA_USB_BACKUP
        usb_backup_ble_tick();
#endif
        if (fm1_ticks() - t > 1000u * 1000u * FM1_TICKS_PER_US)
            return us_fail("TIMEOUT");
    }
}

static int us_csr0(uint32_t go, uint32_t set, uint32_t clr)
{
    sie_wr(S_INDEX, 0);
    sie_wr(S_CSR0, go);
    return us_poll(S_CSR0, set, clr, 0x14u);              /* RxStall, Error */
}

/* a control request to addr, its data stage (if any) in: the bytes read into us_buf, or -1 */
static int us_ctl(uint32_t addr, uint32_t rt, uint32_t req, uint32_t val, uint32_t idx, uint32_t len)
{
    uint32_t got = 0, n;
    uint8_t *s = us_ep0;
    sie_wr(S_FADDR, addr);
    s[0] = (uint8_t)rt, s[1] = (uint8_t)req, s[2] = (uint8_t)val, s[3] = (uint8_t)(val >> 8);
    s[4] = (uint8_t)idx, s[5] = (uint8_t)(idx >> 8), s[6] = (uint8_t)len, s[7] = (uint8_t)(len >> 8);
    fm1_usb_ep0_send(us_ep0, 8);
    if (us_csr0(0x0Au, 0, 0x02u))                          /* SetupPkt | TxPktRdy */
        return -1;
    while (got < len) {
        if (us_csr0(0x20u, 0x01u, 0))                      /* ReqPkt -> RxPktRdy */
            return -1;
        n = sie_rd(S_COUNT0);
        fm1_usb_rx_sync();
        if (n > 64u || n > len - got) return us_fail("BAD USB PACKET");
        memcpy(us_buf + got, us_ep0, n);
        sie_wr(S_CSR0, 0);
        got += n;
        if (n < us_mps)
            break;
    }
    if (len) {
        fm1_usb_ep0_send(us_ep0, 0);
        return us_csr0(0x42u, 0, 0x02u) ? -1 : (int)got;   /* status out */
    }
    if (us_csr0(0x60u, 0x01u, 0))                          /* status in */
        return -1;
    sie_wr(S_CSR0, 0);
    return 0;
}

static int us_bulk_out(const uint8_t *p, uint32_t n)
{
    uint32_t k;
    for (; n; p += k, n -= k) {
        k = n < 64u ? n : 64u;
        memcpy(us_txb, p, k);
        sie_wr(S_INDEX, US_EOUT);
        sie_wr(US_TXTYPE, 0x20u | us_bout);                /* bulk, the stick's endpoint */
        fm1_usb_ep_send(US_EOUT, us_txb, k);
        sie_wr(S_TXCSR1, 1);
        if (us_poll(S_TXCSR1, 0, 1, 0x24u))                /* RxStall, Error */
            return -1;
    }
    return 0;
}

/* up to n bytes in: the count read, or -1 (a stall: the endpoint cleared, -2) */
static int us_bulk_in(uint8_t *d, uint32_t n)
{
    uint32_t got = 0, k;
    while (got < n) {
        sie_wr(S_INDEX, US_EIN);
        sie_wr(US_RXTYPE, 0x20u | us_bin);
        sie_wr(S_RXCSR1, 0x20);                            /* ReqPkt */
        if (us_poll(S_RXCSR1, 1, 0, 0x44u)) {              /* RxStall, Error */
            us_ctl(1, 0x02u, 1, 0, us_bin | 0x80u, 0);     /* CLEAR_FEATURE ENDPOINT_HALT */
            sie_wr(S_INDEX, US_EIN);
            sie_wr(S_RXCSR1, 0x80);                        /* the toggle back to DATA0 */
            return -2;
        }
        k = sie_rd(S_RXCOUNT1) | sie_rd(US_RXCOUNT2) << 8;
        fm1_usb_rx_sync();
        if (k > 64u || k > n - got) return us_fail("BAD USB PACKET");
        memcpy(d + got, us_rxb, k);
        sie_wr(S_RXCSR1, 0x10);                            /* the packet taken */
        got += k;
        if (k < 64u)
            break;
    }
    return (int)got;
}

/* a SCSI command, its data (if any) in: bulk-only transport (CBW, data, CSW). 0, 1 the stick refused it, -1 */
#if defined(ML_USB_BACKUP_TEST) || defined(ML_USB_AUTO_BACKUP)
static int us_scsi_dir(const uint8_t *cdb, uint32_t clen, uint8_t *d, uint32_t n,int write)
{
    uint8_t *c = us_cbw;
    memset(c, 0, 31);
    memcpy(c, "USBC", 4);
    us_tag++;
    memcpy(c + 4, &us_tag, 4);
    memcpy(c + 8, &n, 4);
    c[12] = n && !write ? 0x80u : 0;
    c[14] = (uint8_t)clen;
    memcpy(c + 15, cdb, clen);
    if (us_bulk_out(c, 31))
        return -1;
    int got=n?(write?(us_bulk_out(d,n)?-1:(int)n):us_bulk_in(d,n)):0;
    if(got==-1)return -1;
    if (us_bulk_in(c, 13) != 13 && us_bulk_in(c, 13) != 13)  /* the CSW (again after a stall) */
        return -1;
    if(memcmp(c,"USBS",4)||us_le(c+4,4)!=us_tag)return us_fail("BAD USB REPLY");
    if(!c[12])return got==(int)n&&!us_le(c+8,4)?0:us_fail("SHORT USB TRANSFER");
    us_err = "STICK ERROR";
    return 1;                                              /* (the command went through; the stick said no) */
}

static int us_scsi(const uint8_t *cdb,uint32_t clen,uint8_t *d,uint32_t n){
    return us_scsi_dir(cdb,clen,d,n,0);
}
static int us_write(uint32_t lba){
    uint8_t cdb[10]={0x2a,0,lba>>24,lba>>16,lba>>8,lba,0,0,1,0};
    us_lba=~0u;
    return lba>=us_blocks?us_fail("BAD SECTOR"):us_scsi_dir(cdb,10,us_sec,512,1);
}
static int us_flush(void){
    static const uint8_t cdb[10]={0x35};
    us_lba=~0u;
    return us_scsi(cdb,10,0,0);
}

#else
static int us_scsi(const uint8_t *cdb, uint32_t clen, uint8_t *d, uint32_t n)
{
    uint8_t *c = us_cbw;
    memset(c, 0, 31);
    memcpy(c, "USBC", 4);
    us_tag++;
    memcpy(c + 4, &us_tag, 4);
    memcpy(c + 8, &n, 4);
    c[12] = n ? 0x80u : 0;
    c[14] = (uint8_t)clen;
    memcpy(c + 15, cdb, clen);
    if (us_bulk_out(c, 31))
        return -1;
    int got=n?us_bulk_in(d,n):0;
    if(got==-1)return -1;
    if (us_bulk_in(c, 13) != 13 && us_bulk_in(c, 13) != 13)  /* the CSW (again after a stall) */
        return -1;
    if(memcmp(c,"USBS",4)||us_le(c+4,4)!=us_tag)return us_fail("BAD USB REPLY");
    if(!c[12])return got==(int)n&&!us_le(c+8,4)?0:us_fail("SHORT USB READ");
    us_err = "STICK ERROR";
    return 1;                                              /* (the command went through; the stick said no) */
}

#endif

static int us_read(uint32_t lba)                           /* a 512-byte sector into us_sec */
{
    uint8_t cdb[10] = {0x28, 0, (uint8_t)(lba >> 24), (uint8_t)(lba >> 16), (uint8_t)(lba >> 8), (uint8_t)lba,
                       0, 0, 1, 0};
    if(lba>=us_blocks)return us_fail("BAD SECTOR");
    if (lba == us_lba)
        return 0;
    us_lba = ~0u;
#ifdef US_TEST_READ                                        /* tests/usbstick_test.c: a disk image */
    if (US_TEST_READ(lba, us_sec))
        return us_fail("READ ERROR");
    us_lba = lba;
    return 0;
#endif
    if (us_scsi(cdb, 10, us_sec, 512))
        return -1;
    us_lba = lba;
    return 0;
}

static int us_mount(void)
{
    static const uint8_t INQ[6] = {0x12, 0, 0, 0, 36, 0}, TUR[6] = {0}, SENSE[6] = {0x03, 0, 0, 0, 18, 0};
    uint32_t t, i; int got;
    uint8_t *e;
    us_err = "PLUG IN A USB STICK";
    us_line(3, "LOOKING FOR A STICK", US_DIM);
    us_lba = ~0u;
    fm1_usb_host_off();
    us_wait_ms(10);
    fm1_usb_host_on(us_ep0);
    us_wait_ms(10);
    fm1_usb_ep_rxbuf(US_EIN, us_rxb);
    sie_wr(US_DEVCTL, 3);                                  /* session + host request */
    for (t = 0; !(sie_rd(US_DEVCTL) & 0x40u); t++)         /* a full-speed device pulls DP up */
        if (t > 500u)
            return -1;
        else
            us_wait_ms(1);
    sie_wr(S_POWER, 8);                                    /* bus reset */
    us_wait_ms(20);
    sie_wr(S_POWER, 0);
    us_wait_ms(20);
    us_err = "NOT A STICK";
    us_mps = 8;
    if (us_ctl(0, 0x80u, 6, 0x100u, 0, 8) < 8)
        return -1;
    us_mps=us_buf[7];if(us_mps!=8&&us_mps!=16&&us_mps!=32&&us_mps!=64)return us_fail("BAD EP0 SIZE");
    if (us_ctl(0, 0, 5, 1, 0, 0) < 0)                      /* SET_ADDRESS 1 */
        return -1;
    us_wait_ms(5);
    got=us_ctl(1,0x80u,6,0x200u,0,64);
    if(got<18||us_buf[0]!=9||us_buf[9]!=9||us_buf[14]!=8u||us_buf[15]!=6u||us_buf[16]!=0x50u)
        return us_fail("NOT A STICK");                     /* the first interface: mass storage, bulk-only */
    us_bin = us_bout = 0;
    for(e=us_buf+18;e+2<=us_buf+got&&e[0]>=2&&e+e[0]<=us_buf+got;e+=e[0])
        if(e[0]>=7&&e[1]==5u&&(e[3]&3u)==2u&&us_le(e+4,2)==64u)               /* a bulk endpoint */
            *(e[2] & 0x80u ? &us_bin : &us_bout) = e[2] & 15u;
    if (!us_bin || !us_bout)
        return -1;
    if (us_ctl(1, 0, 9, us_buf[5], 0, 0) < 0)              /* SET_CONFIGURATION */
        return -1;
    sie_wr(S_INDEX, US_EOUT), sie_wr(S_TXMAXP, 0xFF), sie_wr(S_TXCSR1, 0x48);   /* (the SDK's usb_h_ep_config:
                                                           * MAXP 1023, the DMA count sizes the packets), toggles to DATA0 */
    sie_wr(S_INDEX, US_EIN), sie_wr(S_RXMAXP, 0xFF), sie_wr(S_RXCSR1, 0x90);
    us_line(3, "STICK FOUND, ASKING IT", US_DIM);
    if (us_scsi(INQ, 6, us_buf, 36) < 0)
        return us_fail(us_err[0] == 'T' ? "STICK: NO ANSWER (TIMEOUT)" : "STICK: NO ANSWER");
    for (i = 0; (t = (uint32_t)us_scsi(TUR, 6, 0, 0)) != 0; i++) {   /* ready (some sticks take a few seconds) */
        if ((int)t < 0 || i > 30u)
            return us_fail("STICK NOT READY");
        us_scsi(SENSE, 6, us_buf, 18);
        us_wait_ms(100);
    }
    us_line(3, "READING THE STICK", US_DIM);
    const uint8_t cap[10]={0x25};
    if(us_scsi(cap,10,us_buf,8)||us_buf[4]||us_buf[5]||us_buf[6]!=2||us_buf[7])return us_fail("512 BYTE SECTORS ONLY");
    us_blocks=((uint32_t)us_buf[0]<<24)|((uint32_t)us_buf[1]<<16)|((uint32_t)us_buf[2]<<8)|us_buf[3];
    if(us_blocks==UINT32_MAX)return us_fail("STICK TOO LARGE");
    us_blocks++;
    return 0;
}
