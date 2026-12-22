/* SPDX-License-Identifier: GPL-3.0-only
 * Minimal read-only WL82 SPI0 NOR/eFuse selection driver.
 * Register sequence adapted from jvitkauskas/m-bootloader (MIT),
 * commit 6e6aeaa62cda3bcb8dc6487d684b00c6f480379f
 * rust/src/platform.rs and docs/SPEC.md §§3.4–3.5.
 * Default build has no erase/program/write-enable path. Experimental
 * separately-linked ML_DEVICE_WRITE adds bounded erase/program only;
 * no status-write, unprotect or eFuse burn path in any build.
 * Attribution retained in phase3/UPSTREAM-MIT.txt.
 */
#include "device_read.h"
#include "fm1_time.h"
#define R(a) (*(volatile uint32_t *)(uintptr_t)(a))
#define SPI_CON R(0x11c00u)
#define SPI_BAUD R(0x11c04u)
#define SPI_BUF R(0x11c08u)
#define P33_CON R(0x13e08u)
#define P33_BUF R(0x13e0cu)
#define SFC_CON R(0x40200u)
#define PORTD(off) R(0x500c0u+(off))
#define MUX0 R(0x5101cu)
#define MUX1 R(0x51020u)
#define DMA_MUX R(0x13000u)
static int fault,active;
static uint32_t capacity;
#if defined(ML_DEVICE_STATUS) || defined(ML_DEVICE_WRITE)
#include "install.h"
static uint32_t write_jedec;
static int armed;
#ifdef ML_STANDARD_INSTALL
static uint8_t write_mask[ML_STD_MASK_BYTES];
#endif
#endif
static void sync(void){__asm__ volatile("csync" ::: "memory");}
static int poll(volatile uint32_t *reg,uint32_t mask,int set){
    for(uint32_t n=0;n<3000000u;n++)if(!!(*reg&mask)==!!set)return 0;
    fault=1;return -1;
}
static void cs(int high){
    if(high)PORTD(0)|=1u;else PORTD(0)&=~1u;
    fm1_delay_us(2);
}
static uint8_t spi_byte(uint8_t b,int rx){
    if(fault)return 0xff;
    if(rx)SPI_CON|=1u<<12;else SPI_CON&=~(1u<<12);
    SPI_BUF=b;sync();
    if(poll(&SPI_CON,1u<<15,1))return 0xff;
    uint8_t v=(uint8_t)SPI_BUF;SPI_CON|=1u<<14;return v;
}
static void select_single(void){
    SPI_CON=(SPI_CON&~((3u<<10)|(1u<<12)))|8u;cs(0);
}
static uint8_t p33_byte(uint8_t b){
    if(fault)return 0xff;
    P33_CON|=12u;P33_BUF=b;P33_CON|=16u;sync();
    if(poll(&P33_CON,2u,0))return 0xff;
    return (uint8_t)P33_BUF;
}
static uint8_t p33_access(uint8_t addr,uint8_t op,uint8_t data){
    P33_CON&=~(1u<<8);P33_CON|=1u;
    p33_byte(op);p33_byte(addr);uint8_t out=p33_byte(data);P33_CON&=~1u;
    return out;
}
static int efuse_key(uint16_t *out){
    unsigned count=(R(0x10200u)&255u)?4u:3u;
    uint32_t value=0;
    // B0/B1 are volatile read-bank/row/byte selectors, not fuse programming.
    p33_access(0xb0,0,1u<<6);
    for(unsigned j=0;j<count;j++){
        p33_access(0xb1,0,(uint8_t)((3u<<6)|(j<<2)|2u));
        fm1_delay_us(50);
        value|=(uint32_t)p33_access(0xb2,0x80,0x5e)<<(8u*j);
        p33_access(0xb1,0,0);
        if(fault)return -1;
    }
    *out=(uint16_t)(value>>8);return 0;
}
int ml_device_open(ml_device_hw *out){
#if defined(ML_DEVICE_STATUS) || defined(ML_DEVICE_WRITE)
    armed=0;write_jedec=0;
#endif
    fault=0;active=0;capacity=0;out->jedec=0;out->capacity=0;out->efuse_key=0;
    // All code and buffers are in RAM. Wait for inherited SFC to go idle.
    if(poll(&SFC_CON,1u<<31,0))return -1;
    SFC_CON=0;DMA_MUX=0;MUX1&=~2u;MUX0&=~(0x20u|0x10000u);
    // GPIO PD0 = CS; PD4/PD5 outputs, PD1 input; PD2/PD3 high.
    PORTD(0)=(PORTD(0)&~((1u<<4)|(1u<<5)))|1u|(1u<<2)|(1u<<3);
    PORTD(8)=(PORTD(8)&~(1u|(1u<<2)|(1u<<3)|(1u<<4)|(1u<<5)))|(1u<<1);
    PORTD(0x0c)|=1u<<1;PORTD(0x10)&=~(1u<<1);PORTD(0x14)&=~(1u<<1);
    PORTD(0x1c)|=1u<<4;
    SPI_CON=0x28u;SPI_BAUD=5u;SPI_CON|=(1u<<14)|1u;active=1;cs(1);
    // Exit possible continuous-read state, following the upstream read setup.
    select_single();spi_byte(0xff,0);spi_byte(0xff,0);cs(1);
    select_single();spi_byte(0x9f,0);
    uint32_t id=0;for(unsigned i=0;i<3;i++)id=(id<<8)|spi_byte(0xff,1);cs(1);
    if(fault||!id||id==0xffffffu||!(id>>16)||(id>>16)==255u)return -1;
    unsigned e=id&255u;out->jedec=id;
    if(e<16||e>24)return -1;
    capacity=1u<<e;out->capacity=capacity;
#if defined(ML_DEVICE_STATUS) || defined(ML_DEVICE_WRITE)
    write_jedec=id;
#endif
    return efuse_key(&out->efuse_key);
}
int ml_device_read(void *ctx,uint32_t at,uint8_t *out,uint32_t n){
    (void)ctx;if(fault||!capacity||at>capacity||n>capacity-at)return -1;
    if(!n)return 0;
    select_single();spi_byte(0x03,0);
    spi_byte((uint8_t)(at>>16),0);spi_byte((uint8_t)(at>>8),0);spi_byte((uint8_t)at,0);
    for(uint32_t i=0;i<n&&!fault;i++)out[i]=spi_byte(0xff,1);
    cs(1);return fault?-1:0;
}
void ml_device_close(void){
#if defined(ML_DEVICE_STATUS) || defined(ML_DEVICE_WRITE)
    armed=0;write_jedec=0;
#endif
    if(active){cs(1);SPI_CON=0;active=0;}capacity=0;
}
#if defined(ML_DEVICE_STATUS) || defined(ML_DEVICE_WRITE)
/* P4b only. Hardware protocol follows pinned upstream platform.rs.
 * Refuse any protection bits rather than rewriting a status register. */
static uint8_t status(uint8_t op){
    select_single();spi_byte(op,0);uint8_t v=spi_byte(0xff,1);cs(1);return v;
}
int ml_device_check_write_ready(void){
    if(!active||fault||!ml_device_supported_write(write_jedec,capacity))return -1;
    uint8_t a=status(0x05),b=status(0x35);
    return fault||(a&0x7fu)||(b&0x40u)?-1:0;
}
#endif
#ifdef ML_DEVICE_WRITE
int ml_device_arm(void){
    armed=0;
#ifdef ML_STANDARD_INSTALL
    return -1; /* never permit arming the standard writer without a sealed mask */
#else
    if(ml_device_check_write_ready())return -1;
    armed=1;return 0;
#endif
}
#ifdef ML_STANDARD_INSTALL
int ml_device_arm_standard(const uint8_t *mask){
    armed=0;
    if(!mask||!ml_standard_mask_valid(mask)||ml_device_check_write_ready())return -1;
    for(unsigned i=0;i<sizeof write_mask;i++)write_mask[i]=mask[i];
    armed=1;return 0;
}
#endif
void ml_device_disarm(void){armed=0;}
static int write_enable(void){
    if(!armed||ml_device_check_write_ready())return -1;
    select_single();spi_byte(0x06,0);cs(1);
    uint8_t a=status(0x05);
    return fault||(a&0x7fu)!=2u?-1:0;
}
static void address24(uint32_t a){
    spi_byte((uint8_t)(a>>16),0);spi_byte((uint8_t)(a>>8),0);spi_byte((uint8_t)a,0);
}
static int write_complete(void){
    /* Bounded ~3 s busy timeout. WEL must clear when erase/program ends. */
    for(unsigned i=0;i<30000u&&!fault;i++){
        uint8_t a=status(0x05);
        if(fault)break;
        if(!(a&1u))return (a&2u)?-1:0;
        fm1_delay_us(100);
    }
    fault=1;return -1;
}
int ml_device_erase(void *ctx,uint32_t a){
    (void)ctx;
#if defined(ML_STANDARD_INSTALL)
    if(!ml_standard_mask_has(write_mask,a))return -1;
#elif defined(ML_DEVICE_ONE_SECTOR)
    if(a!=ML_PROBE_ADDR)return -1;
#else
    if(!ml_install_app(a)&&!ml_install_reset(a))return -1;
#endif
    if(write_enable())return -1;
    select_single();spi_byte(0x20,0);address24(a);cs(1);
    return write_complete();
}
int ml_device_program(void *ctx,uint32_t a,const uint8_t *page){
    (void)ctx;
#if defined(ML_STANDARD_INSTALL)
    if((a&(ML_PAGE-1))||!page||!ml_standard_mask_has(write_mask,a&~(ML_SECTOR-1)))return -1;
#elif defined(ML_DEVICE_ONE_SECTOR)
    if((a&(ML_PAGE-1))||(a&~(ML_SECTOR-1))!=ML_PROBE_ADDR||!page)return -1;
#else
    if((a&(ML_PAGE-1))||!ml_install_app(a&~(ML_SECTOR-1))||!page)return -1;
#endif
    if(write_enable())return -1;
    select_single();spi_byte(0x02,0);address24(a);
    for(unsigned i=0;i<ML_PAGE&&!fault;i++)spi_byte(page[i],0);
    cs(1);return write_complete();
}
#endif
