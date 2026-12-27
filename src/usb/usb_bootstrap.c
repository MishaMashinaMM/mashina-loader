/* SPDX-License-Identifier: GPL-3.0-only */
/* Shared USB bootstrap. No flash API; read the proposed second-stage file.
 * Transport and SIE wrappers are taken unchanged from the tested RAM probe. */
#include <stdint.h>
#include <stddef.h>
void *memset(void *,int,size_t);
void *memcpy(void *,const void *,size_t);
int memcmp(const void *,const void *,size_t);
#include "fm1_time.h"
#include "fm1_sys.h"
#include "fm1_usb.h"
#include "reader.h"
#ifdef ML_USB_INSTALLER_BOOT
#include "../bootloader/app_chain.h"
#define USB_LOAD_AT ML_APP_ADDRESS
#define USB_LOAD_MAX ML_APP_LIMIT
#define USB_LOAD_MIN 16u
#else
#define USB_LOAD_AT 0x01c28000u
#define USB_LOAD_MAX 0x8000u
#define USB_LOAD_MIN 9u
#endif
static void probe_status(const char *s){(void)s;}
/* SIE register subset from the Felucca USB driver. Each access is bounded. */
enum {S_FADDR=0,S_POWER=1,S_INDEX=14,S_TXMAXP=16,S_CSR0=17,S_TXCSR1=17,S_RXMAXP=19,S_RXCSR1=20,S_COUNT0=22,S_RXCOUNT1=22};
static int sie_fault;
static void sie_wr(uint32_t r,uint32_t v){
    if(!fm1_usb_sie_on()){sie_fault=1;return;}
    fm1_usb_sie_wr_start(r,v);uint32_t n=20000;
    while(!fm1_usb_sie_done()&&--n){}if(!n)sie_fault=1;
}
static uint32_t sie_rd(uint32_t r){
    if(!fm1_usb_sie_on()){sie_fault=1;return 0;}
    fm1_usb_sie_rd_start(r);uint32_t n=20000;
    while(!fm1_usb_sie_done()&&--n){}if(!n){sie_fault=1;return 0;}
    return fm1_usb_sie_data();
}
#include "usb_storage_host.h"
static int read_sector(void *ctx,uint32_t lba){(void)ctx;int r=us_read(lba);return r||sie_fault;}

uint32_t ml_usb_stage2(void) {
    fm1_time_init();
    fm1_usb_host_off();
    int mounted=0;
    for(unsigned i=0;i<3;i++){
        sie_fault=0;
        if(!us_mount()&&!sie_fault){mounted=1;break;}
        fm1_usb_host_off();us_wait_ms(300);
    }
    uint32_t n=0,folder,size,first;
    if(mounted){
        sqfat_t fat={us_blocks,0,0,0,0,0,0,us_sec,read_sector,0};
        if(!sf_mount(&fat) &&
           !probe_find(&fat,fat.root,"LOADER     ",1,&folder,&size) &&
           !probe_find(&fat,folder,"LOADER  BIN",0,&first,&size) &&
           size>=USB_LOAD_MIN && size<=USB_LOAD_MAX){
            sqfat_file_t file={&fat,first,first,0,size};
            if(!sf_file(&file,0,(uint8_t *)(uintptr_t)USB_LOAD_AT,size) &&
               sf_next(&fat,file.cluster)>=0x0ffffff8u && !sie_fault)
                n=size;
        }
    }
    fm1_usb_host_off();
    return n;
}
