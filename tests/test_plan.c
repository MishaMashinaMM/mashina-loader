/* SPDX-License-Identifier: GPL-3.0-only */
#include "fwsc.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct { FILE *f; uint32_t size,fail_at; } test_source;
static int read_at(void *ctx,uint32_t at,uint8_t *dst,uint32_t n){
    test_source *s=ctx;
    if(at>s->size||n>s->size-at||
       (at<=s->fail_at&&s->fail_at-at<n))return -1;
    return fseek(s->f,(long)at,SEEK_SET)||fread(dst,1,n,s->f)!=n;
}
static int open_source(test_source *s,const char *name,const char *mode){
    s->f=fopen(name,mode);s->fail_at=0xffffffffu;
    if(!s->f||fseek(s->f,0,SEEK_END))return -1;
    long size=ftell(s->f);
    if(size<0||size>0x1000000)return -1;
    s->size=(uint32_t)size;return 0;
}
int main(int argc,char **argv){
    if(argc!=4)return 2;
    test_source pkg,dev;
    if(open_source(&pkg,argv[1],"r+b")||open_source(&dev,argv[2],"rb"))return 2;
    fwsc_work w;fwsc_info info;fwsc_app_info app;fwsc_device_info device;fwsc_plan plan={0};
    fwsc_rc rc=fwsc_inspect(read_at,&pkg,pkg.size,&w,&info);
    if(!rc)rc=fwsc_inspect_app(read_at,&pkg,pkg.size,&w,&info,&app);
    if(rc)goto fail;
    if(!strcmp(argv[3],"mutate")){
        uint32_t at=info.prefix+info.members[info.flash_index].offset+0x80000u;
        if(fseek(pkg.f,(long)at,SEEK_SET))return 2;
        int old=fgetc(pkg.f);
        if(old==EOF||fseek(pkg.f,(long)at,SEEK_SET)||fputc(old^1,pkg.f)==EOF||fflush(pkg.f))return 2;
    }
    if(strcmp(argv[3],"unprepared")){
        rc=fwsc_prepare_plan(read_at,&pkg,pkg.size,&w,&info,&app,&plan);
        if(rc)goto fail;
    }
    rc=fwsc_check_device(read_at,&dev,dev.size,0x980f,&app,info.members[info.flash_index].size,&device);
    if(rc)goto fail;
    if(!strcmp(argv[3],"io"))dev.fail_at=0x80000u;
    if(!strcmp(argv[3],"reset_io"))dev.fail_at=fwsc_reset_addr(FWSC_PLAN_RESET_COUNT-1)+0x123u;
    rc=fwsc_compare_plan(read_at,&dev,&w,&device,&plan);
    if(rc){
        if(plan.compared||plan.changed||plan.matching||plan.reset_nonblank)return 3;
        goto fail;
    }
    if(!plan.prepared||!plan.compared)return 3;
    uint8_t sector[FWSC_PLAN_SECTOR];
    if(!strcmp(argv[3],"mutate_sector")){
        uint32_t at=info.prefix+info.members[info.flash_index].offset+0x80000u;
        if(fseek(pkg.f,(long)at,SEEK_SET))return 2;
        int old=fgetc(pkg.f);
        if(old==EOF||fseek(pkg.f,(long)at,SEEK_SET)||fputc(old^1,pkg.f)==EOF||fflush(pkg.f))return 2;
        rc=fwsc_plan_sector(read_at,&pkg,pkg.size,&w,&info,&plan,0x80000u,sector);
        if(rc)goto fail;
        return 3;
    }
    for(uint32_t a=FWSC_PLAN_FIRST;a<FWSC_PLAN_END;a+=FWSC_PLAN_SECTOR)
        if(fwsc_plan_sector(read_at,&pkg,pkg.size,&w,&info,&plan,a,sector)!=FWSC_OK)return 3;
    if(fwsc_plan_sector(read_at,&pkg,pkg.size,&w,&info,&plan,0,sector)==FWSC_OK||
       fwsc_plan_sector(read_at,&pkg,pkg.size,&w,&info,&plan,FWSC_PLAN_END,sector)==FWSC_OK||
       fwsc_plan_sector(read_at,&pkg,pkg.size,&w,&info,&plan,FWSC_PLAN_FIRST+1,sector)==FWSC_OK)return 3;
    printf("DRY RUN OK: %u %u %u\n",(unsigned)plan.changed,(unsigned)plan.matching,(unsigned)plan.reset_nonblank);
    printf("CRC32 %08x %08x\n",(unsigned)plan.expected[0],(unsigned)plan.expected[FWSC_PLAN_COUNT-1]);
    fclose(pkg.f);fclose(dev.f);return 0;
fail:
    puts(fwsc_error(rc));fclose(pkg.f);fclose(dev.f);return 1;
}
