/* SPDX-License-Identifier: GPL-3.0-only */
/* Portable package -> exact physical write simulation. The Python runner
 * independently computes expected full flash bytes. */
#include "standard.h"
#include "install.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>

static uint8_t original[ML_CAPACITY],flash[ML_CAPACITY];
static uint8_t *pkg;
static uint32_t pkg_size,fail_at=0xffffffffu,erase_count,erasures[ML_SECTORS];
static fwsc_work w;
static fwsc_info info;
static fwsc_app_info app;
static fwsc_device_info dev;
static ml_standard_plan plan;
static ml_install state;

static int package_read(void *ctx,uint32_t a,uint8_t *out,uint32_t n){
    (void)ctx;if(a>pkg_size||n>pkg_size-a||(fail_at>=a&&fail_at-a<n))return -1;
    memcpy(out,pkg+a,n);return 0;
}
static int from_flash(void *ctx,uint32_t a,uint8_t *out,uint32_t n){
    (void)ctx;if(a>ML_CAPACITY||n>ML_CAPACITY-a)return -1;
    memcpy(out,flash+a,n);return 0;
}
static int backup(void *ctx,uint32_t a,uint8_t *out,uint32_t n){
    (void)ctx;if(a>ML_CAPACITY||n>ML_CAPACITY-a)return -1;
    memcpy(out,original+a,n);return 0;
}
static int source(void *ctx,uint32_t a,uint8_t *out){
    (void)ctx;return ml_standard_sector(package_read,0,pkg_size,&w,&info,&plan,a,out)!=FWSC_OK;
}
static int erase(void *ctx,uint32_t a){
    (void)ctx;assert(a>=ML_STD_FIRST&&a<ML_STD_LIMIT&&!(a&4095u));
    assert(ml_standard_mask_has(state.allowed,a));assert(!erasures[a/ML_SECTOR]);
    erasures[a/ML_SECTOR]=++erase_count;memset(flash+a,0xff,ML_SECTOR);return 0;
}
static int program(void *ctx,uint32_t a,const uint8_t *data){
    (void)ctx;assert(!(a&255)&&ml_standard_mask_has(state.allowed,a&~4095u));
    for(unsigned i=0;i<256;i++){assert((flash[a+i]&data[i])==data[i]);flash[a+i]&=data[i];}
    return 0;
}
int main(int argc,char **argv){
    if(argc!=5)return 2;
    FILE *f=fopen(argv[1],"rb");if(!f||fseek(f,0,SEEK_END))return 2;
    long n=ftell(f);if(n<0||n>0x1000000)return 2;
    pkg_size=(uint32_t)n;pkg=malloc(pkg_size);if(!pkg)return 2;
    rewind(f);if(fread(pkg,1,pkg_size,f)!=pkg_size)return 2;fclose(f);
    f=fopen(argv[2],"rb");if(!f||fread(original,1,ML_CAPACITY,f)!=ML_CAPACITY)return 2;fclose(f);
    memcpy(flash,original,ML_CAPACITY);
    fwsc_rc rc=fwsc_inspect(package_read,0,pkg_size,&w,&info);
    if(!rc)rc=fwsc_inspect_app(package_read,0,pkg_size,&w,&info,&app);
    if(!rc)rc=fwsc_check_device(from_flash,0,ML_CAPACITY,0x980f,&app,info.members[info.flash_index].size,&dev);
    if(!rc)rc=ml_standard_prepare(package_read,0,pkg_size,&w,&info,&app,&plan);
    if(!rc)rc=ml_standard_compare(from_flash,0,&w,&dev,&plan);
    if(rc){puts(fwsc_error(rc));free(pkg);return 1;}
    printf("PLAN OK %u %u %u %u\n",plan.app_sectors,plan.resource_sectors,plan.changed,plan.matching);
    ml_install_io io={0,source,backup,from_flash,erase,program,0};
    assert(ml_install_execute(&io,&state)==ML_INSTALL_STATE&&!erase_count);
    if(!strcmp(argv[4],"wrong-backup"))original[0xff001]^=1;
    ml_install_rc ir=ml_install_prepare_standard(&io,&state,&plan);
    if(ir){puts(ml_install_error(ir));assert(!erase_count);free(pkg);return 1;}
    assert(!erase_count&&!state.reset_nonblank&&state.changed==plan.changed);
    if(!strcmp(argv[4],"changed-source")){
        uint32_t index=ML_STD_FIRST/ML_SECTOR;
        /* Mutate first app-body sector so failure occurs before first erase. */
        index++;
        const fwsc_member *m=&info.members[plan.member[index]];
        pkg[info.prefix+m->offset+plan.offset[index]]^=1;
    }
    ir=ml_install_execute(&io,&state);
    if(!ir)ir=ml_install_verify(&io,&state);
    if(ir){puts(ml_install_error(ir));assert(!erase_count);free(pkg);return 1;}
    assert(state.verified==256&&!state.reset_written&&state.app_written==plan.changed);
    if(erasures[4])assert(erasures[4]==erase_count);
    for(uint32_t a=0;a<ML_CAPACITY;a+=ML_SECTOR)
        if(!ml_standard_mask_has(plan.mask,a))assert(!memcmp(flash+a,original+a,ML_SECTOR)&&!erasures[a/ML_SECTOR]);
    f=fopen(argv[3],"wb");if(!f||fwrite(flash,1,ML_CAPACITY,f)!=ML_CAPACITY)return 2;fclose(f);
    printf("INSTALL OK verified %u reset %u written %u\n",state.verified,state.reset_written,state.app_written);
    free(pkg);return 0;
}
