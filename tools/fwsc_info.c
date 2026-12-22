/* SPDX-License-Identifier: GPL-3.0-only */
#include "fwsc.h"
#include <stdio.h>
#include <string.h>
static int read_at(void *ctx,uint32_t at,uint8_t *p,uint32_t n){
    FILE *f=ctx;
    return fseek(f,(long)at,SEEK_SET)||fread(p,1,n,f)!=n;
}
int main(int argc,char **argv){
    int deep=argc==3&&!strcmp(argv[1],"--deep");
    if(argc!=2&&!deep){fprintf(stderr,"usage: fwsc-info [--deep] PACKAGE.fwsc\n");return 2;}
    const char *path=argv[deep?2:1];
    FILE *f=fopen(path,"rb");if(!f){perror(path);return 2;}
    if(fseek(f,0,SEEK_END)){fclose(f);return 2;}
    long n=ftell(f);
    if(n<0||n>FWSC_MAX_BYTES){fclose(f);fprintf(stderr,"PACKAGE SIZE UNSUPPORTED\n");return 1;}
    static fwsc_work work;static fwsc_info info;
    fwsc_rc rc=fwsc_inspect(read_at,f,(uint32_t)n,&work,&info);
    if(rc!=FWSC_OK){fclose(f);fprintf(stderr,"%s\n",fwsc_error(rc));return 1;}
    printf("%s: %u members, %u marker blocks, %u logical bytes\n",info.identity,info.count,info.prefix,info.logical_size);
    for(uint32_t i=0;i<info.count;i++){
        fwsc_member *m=&info.members[i];
        printf("%s type %04X offset %08X size %u CRC %04X raw %04X%s\n",
               m->name,(unsigned)m->type,(unsigned)m->offset,(unsigned)m->size,
               (unsigned)m->crc,(unsigned)m->raw_crc,m->raw_crc==m->crc?" MATCH":" UNVERIFIED");
    }
    printf("FLASH.BIN CRC OK; %u non-flash raw CRC mismatches (encoding unverified)\n",info.raw_crc_mismatches);
    if(deep){
        fwsc_app_info app;
        rc=fwsc_inspect_app(read_at,f,(uint32_t)n,&work,&info,&app);
        if(rc!=FWSC_OK){fclose(f);fprintf(stderr,"%s\n",fwsc_error(rc));return 1;}
        printf("APP CRC OK: %u bytes; cfg %u bytes; key %04X; base %08X; entry %08X\n",app.app_size,app.cfg_size,(unsigned)app.package_key,(unsigned)app.base,(unsigned)app.entry);
        printf("Known single-bank layout; PRCT end %08X; %u files, %u regions; area CRC %s\n",(unsigned)app.prct_end,(unsigned)app.file_count,(unsigned)app.region_count,app.area_crc_match?"MATCH":"UNVERIFIED");
        if(app.layout_tag[0])printf("Layout tag: %s\n",app.layout_tag);
    }
    fclose(f);
    puts("READ ONLY - NOT INSTALL AUTHORIZATION");
    return 0;
}
