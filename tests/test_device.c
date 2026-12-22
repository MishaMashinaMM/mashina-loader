/* SPDX-License-Identifier: GPL-3.0-only */
#include "fwsc.h"
#include <stdio.h>
#include <stdlib.h>
static int read_at(void *ctx,uint32_t at,uint8_t *p,uint32_t n){
    FILE *f=ctx;return fseek(f,(long)at,SEEK_SET)||fread(p,1,n,f)!=n;
}
int main(int argc,char **argv){
    if(argc!=5)return 2;
    FILE *f=fopen(argv[1],"rb");if(!f)return 2;
    uint32_t cap=(uint32_t)strtoul(argv[2],0,0);
    uint16_t efuse=(uint16_t)strtoul(argv[3],0,0),pkey=(uint16_t)strtoul(argv[4],0,0);
    fwsc_app_info pkg={.base=0x4000,.prct_end=0xa000,.package_key=pkey};
    fwsc_device_info dev;
    fwsc_rc rc=fwsc_check_device(read_at,f,cap,efuse,&pkg,0xa000,&dev);
    fclose(f);
    if(rc!=FWSC_OK){puts(fwsc_error(rc));return 1;}
    printf("DEVICE MATCH OK: effective %04X config %04X fallback %u\n",(unsigned)dev.effective_key,(unsigned)dev.config_key,(unsigned)dev.used_fallback);
    return 0;
}
