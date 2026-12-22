/* SPDX-License-Identifier: GPL-3.0-only */
#include "fwsc.h"
#include <stdio.h>
static int read_at(void *ctx,uint32_t at,uint8_t *p,uint32_t n){
    FILE *f=ctx;
    return fseek(f,(long)at,SEEK_SET)||fread(p,1,n,f)!=n;
}
int main(int argc,char **argv){
    if(argc!=2){fprintf(stderr,"usage: fwsc-info PACKAGE.fwsc\n");return 2;}
    FILE *f=fopen(argv[1],"rb");if(!f){perror(argv[1]);return 2;}
    if(fseek(f,0,SEEK_END)){fclose(f);return 2;}
    long n=ftell(f);
    if(n<0||n>FWSC_MAX_BYTES){fclose(f);fprintf(stderr,"PACKAGE SIZE UNSUPPORTED\n");return 1;}
    static fwsc_work work;static fwsc_info info;
    fwsc_rc rc=fwsc_inspect(read_at,f,(uint32_t)n,&work,&info);fclose(f);
    if(rc!=FWSC_OK){fprintf(stderr,"%s\n",fwsc_error(rc));return 1;}
    printf("%s: %u members, %u marker blocks, %u logical bytes\n",info.identity,info.count,info.prefix,info.logical_size);
    for(uint32_t i=0;i<info.count;i++){
        fwsc_member *m=&info.members[i];
        printf("%s type %04X offset %08X size %u CRC %04X raw %04X%s\n",
               m->name,(unsigned)m->type,(unsigned)m->offset,(unsigned)m->size,
               (unsigned)m->crc,(unsigned)m->raw_crc,m->raw_crc==m->crc?" MATCH":" UNVERIFIED");
    }
    printf("FLASH.BIN CRC OK; %u non-flash raw CRC mismatches (encoding unverified)\n",info.raw_crc_mismatches);
    puts("READ ONLY - NOT INSTALL AUTHORIZATION");
    return 0;
}
