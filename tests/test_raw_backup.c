/* SPDX-License-Identifier: GPL-3.0-only */
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#define MASHINA_HOST_TEST 1
#define ML_USB_BACKUP_TEST 1
#include "session.h"
#define BLOCKS 70000u
#define FAT 32u
#define FATSZ 600u
#define DATA (FAT+2*FATSZ)
static uint8_t *disk,sector[512];
static unsigned writes,flushes,fail_write,fail_flush,fail_readback,source_fail;
static unsigned phase;
static uint8_t *at(unsigned lba){assert(lba<BLOCKS);return disk+lba*512u;}
static uint8_t *clu(unsigned c){return at(DATA+c-2);}
static int rd(void *ctx,uint32_t lba){
    (void)ctx;memcpy(sector,at(lba),512);
    if(fail_readback==1&&phase==1&&lba==DATA+4)sector[0]^=1;
    if(fail_readback==2&&phase==3&&lba==DATA+4)sector[0]^=1;
    return 0;
}
static int wr(void *ctx,uint32_t lba){(void)ctx;if(++writes==fail_write)return -1;memcpy(at(lba),sector,512);return 0;}
static int flush(void *ctx){(void)ctx;return ++flushes==fail_flush?-1:0;}
static void linkc(unsigned c,uint32_t v){for(unsigned t=0;t<2;t++)sf_put(at(FAT+t*FATSZ+c/128)+4*(c%128),4,v);}
static void entry(uint8_t *e,const char *name,unsigned attr,unsigned c,unsigned size){
    memset(e,0,32);memcpy(e,name,11);e[11]=attr;sf_put(e+20,2,c>>16);sf_put(e+26,2,c);sf_put(e+28,4,size);
}
static void format(void){
    memset(disk,0,BLOCKS*512u);uint8_t *b=at(0);
    sf_put(b+11,2,512);b[13]=1;sf_put(b+14,2,FAT);b[16]=2;sf_put(b+32,4,BLOCKS);sf_put(b+36,4,FATSZ);sf_put(b+44,4,2);
    sf_put(b+48,2,1);sf_put(b+50,2,6);b[510]=0x55;b[511]=0xaa;
    for(unsigned i=1;i<=7;i+=6){uint8_t *p=at(i);sf_put(p,4,0x41615252);sf_put(p+484,4,0x61417272);sf_put(p+488,4,42);sf_put(p+492,4,5);sf_put(p+508,4,0xaa550000);}
    linkc(0,0xffffff8);linkc(1,0xfffffff);
    for(unsigned c=2;c<=5;c++)linkc(c,0xfffffff);
    entry(clu(2),"LOADER     ",16,3,0);
    entry(clu(3),"BEFORE  BIN",32,4,3);memcpy(clu(4),"old",3);
    entry(clu(3)+32,"BACK0001BIN",32,5,4);memcpy(clu(5),"keep",4);
    writes=flushes=fail_write=fail_flush=fail_readback=source_fail=phase=0;
}
static sqfat_t mount(void){
    sqfat_t f={.blocks=BLOCKS,.sec=sector,.read=rd,.write=wr,.flush=flush};assert(!sf_mount(&f));return f;
}
static int source(void *ctx,uint32_t off,uint8_t *out,uint32_t n){
    (void)ctx;assert(off<=ML_RAW_BACKUP_BYTES&&n<=ML_RAW_BACKUP_BYTES-off);
    if(source_fail&&off>=4096)return -1;
    for(uint32_t i=0;i<n;i++)out[i]=(uint8_t)((off+i)*31u+((off+i)>>9));
    return 0;
}
static void progress(unsigned stage,uint32_t at){(void)at;phase=stage;}
static void untouched(void){
    assert(!memcmp(clu(3),"BEFORE  BIN",11)&&!memcmp(clu(4),"old",3));
    assert(!memcmp(clu(3)+32,"BACK0001BIN",11)&&!memcmp(clu(5),"keep",4));
    assert(at(0)[510]==0x55&&at(0)[511]==0xaa);
}
static void verify(sqfat_t *f,const char alias[11]){
    uint32_t a,n;uint8_t got[512],expected[512];
    assert(!probe_find(f,3,alias,0,&a,&n)&&n==ML_RAW_BACKUP_BYTES);
    sqfat_file_t file={f,a,a,0,n};
    for(uint32_t i=0;i<n;i+=512){assert(!source(0,i,expected,512));assert(!sf_file(&file,i,got,512));assert(!memcmp(got,expected,512));}
    assert(sf_next(f,file.cluster)>=0x0ffffff8);
}
int main(void){
    disk=malloc(BLOCKS*512u);assert(disk);
    char name[9];format();sqfat_t f=mount();
    assert(ml_backup_create(&f,3,source,0,progress,name)==ML_BAK_OK&&!strcmp(name,"BACK0002"));
    untouched();assert(!memcmp(at(FAT),at(FAT+FATSZ),FATSZ*512u));
    assert(sf_le(at(1)+488,4)==0xffffffff&&sf_le(at(7)+492,4)==0xffffffff);
    verify(&f,"BACK0002BIN");
    assert(ml_backup_create(&f,3,source,0,progress,name)==ML_BAK_OK&&!strcmp(name,"BACK0003"));
    verify(&f,"BACK0002BIN");verify(&f,"BACK0003BIN");untouched();
    puts("PASS: full 1 MiB capture and reopened byte match, unique filenames, existing files intact, FAT mirrors and FSInfo");
    format();f=mount();fail_write=16;
    assert(ml_backup_create(&f,3,source,0,progress,name)==ML_BAK_WRITE&&!clu(3)[64]&&!sf_next(&f,6));untouched();
    format();f=mount();source_fail=1;
    assert(ml_backup_create(&f,3,source,0,progress,name)==ML_BAK_SOURCE&&!clu(3)[64]&&!sf_next(&f,6));untouched();
    format();f=mount();fail_flush=2;
    assert(ml_backup_create(&f,3,source,0,progress,name)==ML_BAK_WRITE&&!clu(3)[64]&&!sf_next(&f,6));untouched();
    format();f=mount();fail_readback=1;
    assert(ml_backup_create(&f,3,source,0,progress,name)==ML_BAK_VERIFY&&!clu(3)[64]&&!sf_next(&f,6));untouched();
    format();f=mount();fail_readback=2;
    assert(ml_backup_create(&f,3,source,0,progress,name)==ML_BAK_REOPEN);untouched();
    format();f=mount();fail_write=2049;
    assert(ml_backup_create(&f,3,source,0,progress,name)==ML_BAK_PUBLISH&&!clu(3)[64]);untouched();
    puts("PASS: source/read/write/flush failures do not grant success; no directory publication before verified data");
    format();f=mount();sf_put(at(FAT+FATSZ)+6*4,4,0xfffffff);
    assert(ml_backup_create(&f,3,source,0,progress,name)==ML_BAK_SPACE&&!writes);untouched();
    format();f=mount();for(unsigned c=6;c<=f.max;c++)linkc(c,0xfffffff);
    assert(ml_backup_create(&f,3,source,0,progress,name)==ML_BAK_SPACE&&!writes);
    format();f=mount();for(unsigned i=2;i<16;i++)entry(clu(3)+32*i,"OTHER   TXT",32,4,3);
    assert(ml_backup_create(&f,3,source,0,progress,name)==ML_BAK_SPACE&&!writes);
    puts("PASS: full/fragmented space, full directory, FAT mirror disagreement fail closed");
    /* The combined installer must use only a new same-session backup.
     * A previous file or a cancelled install must never create a duplicate. */
    format();f=mount();ml_backup_session state={0};sqfat_file_t saved;
    int created=-1;
    assert(ml_backup_session_get(&f,3,&state,source,0,progress,&saved,&created)==ML_BAK_OK&&created==1);
    assert(!strcmp(state.name,"BACK0002")&&saved.size==ML_RAW_BACKUP_BYTES);
    unsigned after=writes;
    assert(ml_backup_session_get(&f,3,&state,source,0,progress,&saved,&created)==ML_BAK_OK&&created==0&&writes==after);
    assert(!clu(3)[96]); /* no BACK0003 on a return to the list */
    assert(ml_backup_session_match(&f,3,&state,source,0,progress,&saved)==ML_BAK_OK&&writes==after);
    assert(ml_backup_session_get(&f,2,&state,source,0,progress,&saved,&created)==ML_BAK_REOPEN&&writes==after);
    clu(state.first)[0]^=1;
    assert(ml_backup_session_match(&f,3,&state,source,0,progress,&saved)==ML_BAK_VERIFY&&writes==after);
    clu(state.first)[0]^=1;
    fail_flush=flushes+1;
    assert(ml_backup_session_match(&f,3,&state,source,0,progress,&saved)==ML_BAK_REOPEN&&writes==after);
    fail_flush=0;
    sf_put(clu(3)+64+26,2,5); /* changed directory entry */
    assert(ml_backup_session_get(&f,3,&state,source,0,progress,&saved,&created)==ML_BAK_REOPEN&&writes==after);
    untouched();
    puts("PASS: new session backup only, reuse without duplicate writes, final match, reject changed identity/data/flush");
    free(disk);
}
