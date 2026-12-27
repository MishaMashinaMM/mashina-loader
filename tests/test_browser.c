/* SPDX-License-Identifier: GPL-3.0-only */
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#define MASHINA_HOST_TEST 1
#include "reader.h"
#include "browser.h"
#define ML_STANDARD_INSTALL 1
#include "../src/flash/device_read.h"

#define FAT 32u
#define FATSZ 600u
#define DATA (FAT+FATSZ)
#define TOTAL 70000u
#define DIR_CLUSTERS 1200u
#define DIR_ENTRIES (DIR_CLUSTERS*16u)
static uint8_t dir[DIR_ENTRIES][32],block[512];
static ml_browser_page page;
#define files page.files
static uint32_t used,reads,count,cycle,iofail,no_folder;
static void put16(uint8_t *p,uint32_t v){p[0]=(uint8_t)v;p[1]=(uint8_t)(v>>8);}
static void put32(uint8_t *p,uint32_t v){for(unsigned i=0;i<4;i++)p[i]=(uint8_t)(v>>(8u*i));}
static void entry(uint8_t *e,const char *alias,unsigned attr,uint32_t first,uint32_t size){
    memset(e,0,32);memcpy(e,alias,11);e[11]=(uint8_t)attr;
    put16(e+20,first>>16);put16(e+26,first);put32(e+28,size);
}
static void reset(void){
    memset(dir,0,sizeof dir);used=reads=count=cycle=iofail=no_folder=0;
    memset(&page,0,sizeof page);
}
static int reader(void *ctx,uint32_t lba){
    (void)ctx;reads++;memset(block,0,512);
    if(lba==0){
        put16(block+11,512);block[13]=1;put16(block+14,FAT);block[16]=1;
        put32(block+32,TOTAL);put32(block+36,FATSZ);put32(block+44,2);
        put16(block+510,0xaa55);return 0;
    }
    if(lba>=FAT&&lba<FAT+FATSZ){
        uint32_t first=(lba-FAT)*128u;
        for(unsigned i=0;i<128u;i++){
            uint32_t c=first+i;
            if(c==2)put32(block+i*4,0x0fffffff);
            if(c>=3u&&c<3u+DIR_CLUSTERS)
                put32(block+i*4,c==2+DIR_CLUSTERS?(cycle?3u:0x0fffffffu):c+1u);
        }
        return 0;
    }
    if(lba==DATA){
        if(!no_folder)entry(block,"FIRMWARE   ",0x10,3,0);
        return 0;
    }
    if(lba>=DATA+1&&lba<DATA+1+DIR_CLUSTERS){
        if(iofail&&lba==DATA+2)return -1;
        memcpy(block,dir[(lba-DATA-1)*16u],512);return 0;
    }
    return -1;
}
/* Independently produce conventional VFAT entries; no scanner helper used
 * for encoding, including the checksum. */
static uint8_t alias_sum(const char *alias){
    uint8_t s=0;
    for(unsigned i=0;i<11u;i++)s=(uint8_t)((s>>1)+(s&1u?128u:0u)+(uint8_t)alias[i]);
    return s;
}
static void add16(const uint16_t *name,unsigned n,const char *alias,unsigned attr,
                  uint32_t first,uint32_t size){
    const unsigned off[]={1,3,5,7,9,14,16,18,20,22,24,28,30};
    unsigned pieces=(n+12u)/13u;
    assert(n&&n<=255u&&used+pieces+1u<DIR_ENTRIES);
    for(unsigned k=pieces;k;k--){
        uint8_t *e=dir[used++];
        memset(e,0,32);e[0]=(uint8_t)(k|(k==pieces?64u:0u));e[11]=0x0f;e[13]=alias_sum(alias);
        for(unsigned j=0;j<13u;j++){
            unsigned i=(k-1u)*13u+j;
            put16(e+off[j],i<n?name[i]:i==n?0:0xffffu);
        }
    }
    entry(dir[used++],alias,attr,first,size);
}
static void add(const char *name,const char *alias,unsigned attr,uint32_t first,uint32_t size){
    uint16_t wide[255];unsigned n=0;
    while(name[n]){assert(n<255u);wide[n]=(uint8_t)name[n];n++;}
    add16(wide,n,alias,attr,first,size);
}
static void add_deleted(unsigned n){while(n--)dir[used++][0]=0xe5;}
static ml_browser_rc load(const ml_browser_file *anchor,int reverse){
    sqfat_t f={TOTAL,0,0,0,0,0,0,block,reader,0};uint32_t c=0,size=0;
    assert(!sf_mount(&f));
    if(probe_find(&f,f.root,"FIRMWARE   ",1,&c,&size))return ML_BROWSER_IO;
    ml_browser_rc rc=ml_browser_load(&f,c,&page,anchor,reverse);
    count=page.total;
    return rc;
}
static ml_browser_rc scan(void){return load(0,0);}
static ml_browser_rc validate(const ml_browser_file *selected){
    sqfat_t f={TOTAL,0,0,0,0,0,0,block,reader,0};uint32_t c=0,size=0;
    assert(!sf_mount(&f)&&!probe_find(&f,f.root,"FIRMWARE   ",1,&c,&size));
    return ml_browser_validate(&f,c,selected,count);
}
static void expect_name(unsigned i,const char *name,uint32_t c){
    assert(i<page.used&&!strcmp(files[i].name,name)&&files[i].first==c);
}
static void basic(void){
    reset();
    add("sum1-v0.8.11.fwsc","SUM1-V~1FWS",0x20,100,55555);
    add("MASHINA v1.1.FWSC","MASHIN~1FWS",0x21,101,66666);
    add("alpha.MiXeD.FwSc","ALPHAM~1FWS",0x20,102,77777);
    add("MISLEADING.fwsc.txt","MISLEA~1TXT",0x20,103,1024);
    add("TEST.FWS","TEST    FWS",0x20,104,1024);
    add("hidden.fwsc","HIDDEN~1FWS",0x22,105,1024);
    add("system.fwsc","SYSTEM~1FWS",0x24,106,1024);
    add("folder.fwsc","FOLDER~1FWS",0x10,107,0);
    add("bad-dir-entry.fwsc","BAD-DI~1FWS",0x08,108,0);
    entry(dir[used++],"OLD     FWS",0x20,109,1024);
    assert(scan()==ML_BROWSER_OK&&count==3);
    expect_name(0,"ALPHA.MIXED.FWSC",102);expect_name(1,"MASHINA V1.1.FWSC",101);
    expect_name(2,"SUM1-V0.8.11.FWSC",100);
    assert(files[1].size==66666&&!strcmp(files[1].alias,"MASHIN~1.FWS"));
    puts("Mixed-case original filenames, sort, alias, non-FWSC and hidden entries OK");
}
static void crossing(void){
    reset();add_deleted(15);
    add("Long firmware name spanning the next cluster [924].fwsc","LONGFI~1FWS",0x20,900,4096);
    assert(scan()==ML_BROWSER_OK&&count==1);
    expect_name(0,"LONG FIRMWARE NAME SPANNING THE NEXT CLUSTER [924].FWSC",900);
    puts("Long-name chain crossing a directory sector/cluster OK");
}
static void length(void){
    reset();char name[256];memset(name,'a',250);memcpy(name+250,".fwsc",6);
    add(name,"LONGNA~1FWS",0x20,400,4096);
    /* Exact multiples of 13: no terminator if all slots are occupied. */
    add("12345678.fwsc","EXACT ~1FWS",0x20,401,4096);
    uint16_t other[]={0x010d,'A','.','f','w','s','c'};
    add16(other,7,"UNICOD~1FWS",0x20,402,4096);
    assert(scan()==ML_BROWSER_OK&&count==3);
    assert(strlen(files[2].name)==255&&files[2].name[249]=='A'&&!strcmp(files[2].name+250,".FWSC"));
    expect_name(0,"12345678.FWSC",401);expect_name(1,"?A.FWSC",402);
    puts("255-character name, exact slot length, non-ASCII display OK");
}
static void invalid(void){
    for(unsigned bad=0;bad<8;bad++){
        reset();add("Broken longer test name.fwsc","BROKEN~1FWS",0x20,10,4096);
        switch(bad){
        case 0:dir[0][13]^=1;break;           /* checksum */
        case 1:dir[1][0]^=1;break;            /* order */
        case 2:dir[0][0]|=128u;break;         /* reserved ordinal bits */
        case 3:dir[0][12]=1;break;            /* type */
        case 4:dir[0][26]=1;break;            /* cluster field */
        case 5:dir[0][0]=0xe5;break;          /* deleted LFN */
        case 6:put16(dir[0]+30,'x');break;    /* non-padding after NUL */
        case 7:put16(dir[used-2]+1,'/');break;/* illegal path character */
        }
        add("good.fwsc","GOOD  ~1FWS",0x20,11,4096);
        assert(scan()==ML_BROWSER_OK&&count==1);
        expect_name(0,"GOOD.FWSC",11);
    }
    puts("Eight malformed/replaced LFN chains ignored without using aliases OK");
}
static void bounds(void){
    reset();assert(scan()==ML_BROWSER_OK&&count==0);
    reset();no_folder=1;assert(scan()==ML_BROWSER_IO);
    reset();add_deleted(16);iofail=1;assert(scan()==ML_BROWSER_IO);
    reset();memset(dir,0xe5,sizeof dir);cycle=1;
    assert(scan()==ML_BROWSER_IO&&reads<12000u);
    reset();add_deleted(1025u*16u);
    add("Late.fwsc","LATE    FWS",0x20,54,4096);
    assert(scan()==ML_BROWSER_OK&&count==1&&page.used==1);
    expect_name(0,"LATE.FWSC",54);
    assert(validate(&files[0])==ML_BROWSER_OK);
    reset();add("One.fwsc","FIRST ~1FWS",0x20,55,4096);add("Two.fwsc","SECOND~1FWS",0x20,55,4096);
    assert(scan()==ML_BROWSER_OK&&validate(&files[0])==ML_BROWSER_AMBIGUOUS);
    reset();add("One.fwsc","SAME  ~1FWS",0x20,55,4096);add("Two.fwsc","SAME  ~1FWS",0x20,56,4096);
    assert(scan()==ML_BROWSER_OK&&validate(&files[0])==ML_BROWSER_AMBIGUOUS);
    puts("Missing/empty folder, IO error, cycle detection, >1024 sectors and selected-entry ambiguity OK");
}
static void expect_page(unsigned base,unsigned total){
    assert(page.base==base&&page.total==total);
    unsigned n=total-base;
    if(n>ML_BROWSER_CACHE)n=ML_BROWSER_CACHE;
    assert(page.used==n);
    for(unsigned i=0;i<n;i++){
        char name[40];snprintf(name,sizeof name,"FIRMWARE %04u.FWSC",base+i);
        expect_name(i,name,2000u+base+i);
        assert(ml_browser_contains(&page,base+i));
    }
    assert(!ml_browser_contains(&page,base+page.used));
    if(base)assert(!ml_browser_contains(&page,base-1u));
}
static void pagination(void){
    const unsigned total=257u;
    reset();
    /* Permuted directory order: sorted pages must not depend on placement. */
    for(unsigned i=0;i<total;i++){
        unsigned rank=(i*73u)%total;
        char name[40],alias[12];
        snprintf(name,sizeof name,"Firmware %04u.fwsc",rank);
        snprintf(alias,sizeof alias,"FILE%04uFWS",rank);
        add(name,alias,0x20,2000u+rank,4096);
    }
    assert(scan()==ML_BROWSER_OK);expect_page(0,total);
    for(unsigned i=ML_BROWSER_CACHE;i<total;i+=ML_BROWSER_CACHE){
        assert(load(&files[page.used-1u],0)==ML_BROWSER_OK);
        expect_page(i,total);
    }
    assert(validate(&files[page.used-1u])==ML_BROWSER_OK);
    while(page.base){
        unsigned before=page.base>ML_BROWSER_CACHE?page.base-ML_BROWSER_CACHE:0;
        assert(load(&files[0],1)==ML_BROWSER_OK);
        expect_page(before,total);
    }
    /* Wrap to end: previous from first may yield a full tail cache. */
    assert(load(0,1)==ML_BROWSER_OK);expect_page(total-ML_BROWSER_CACHE,total);
    assert(load(0,0)==ML_BROWSER_OK);expect_page(0,total);
    /* Duplicate beyond the cached page, and changed anchor. */
    add("zzzz.fwsc","OTHER   FWS",0x20,2000u,4096);
    assert(scan()==ML_BROWSER_OK&&count==total+1u);
    assert(validate(&files[0])==ML_BROWSER_AMBIGUOUS);
    ml_browser_file original=files[page.used-1u];
    original.size++;
    assert(load(&original,0)==ML_BROWSER_CHANGED);
    reset();
    add("Old.fwsc","OLD     FWS",0x20,55,4096);
    assert(scan()==ML_BROWSER_OK);
    ml_browser_file chosen=files[0];
    dir[used-1u][28]^=1u;
    assert(validate(&chosen)==ML_BROWSER_CHANGED);
    puts("257 files: all sorted pages, reverse, wrap, remote duplicate and changed directory rejection OK");
}
static void tick(ml_browser_keys *k,unsigned n,unsigned buttons,unsigned enc,ml_browser_event expected){
    for(unsigned i=0;i<n;i++)
        assert(ml_browser_tick(k,buttons,enc)==(i+1u==n?expected:ML_KEY_NONE));
}
static void keys(void){
    ml_browser_keys k={0};
    tick(&k,200,1,0,ML_KEY_NONE);
    tick(&k,12,0,0,ML_KEY_NONE);
    tick(&k,1,0,0,ML_KEY_NONE);
    /* CW 00->01->11->10->00, then CCW. */
    tick(&k,1,0,1,ML_KEY_NONE);tick(&k,1,0,3,ML_KEY_NONE);
    tick(&k,1,0,2,ML_KEY_NONE);tick(&k,1,0,0,ML_KEY_NEXT);
    tick(&k,1,0,2,ML_KEY_NONE);tick(&k,1,0,3,ML_KEY_NONE);
    tick(&k,1,0,1,ML_KEY_NONE);tick(&k,1,0,0,ML_KEY_PREV);
    tick(&k,1,0,1,ML_KEY_NONE);tick(&k,1,0,0,ML_KEY_NONE); /* bounce */
    tick(&k,1,0,3,ML_KEY_NONE);tick(&k,1,0,0,ML_KEY_NONE); /* invalid */
    tick(&k,1,1,0,ML_KEY_NONE);tick(&k,1,0,0,ML_KEY_NONE);
    tick(&k,20,1,0,ML_KEY_NONE);tick(&k,12,0,0,ML_KEY_SELECT);
    tick(&k,20,2,0,ML_KEY_NONE);tick(&k,12,0,0,ML_KEY_PREV);
    tick(&k,20,4,0,ML_KEY_NONE);tick(&k,12,0,0,ML_KEY_NEXT);
    tick(&k,20,3,0,ML_KEY_NONE);tick(&k,12,0,0,ML_KEY_NONE);
    assert(ml_browser_top(0,5)==0&&ml_browser_top(0,6)==1);
    assert(ml_browser_top(4,3)==3&&ml_browser_top(26,0)==0);
    assert(ml_device_supported_read(0x856014,1048576));
    assert(ml_device_supported_read(0xb36014,1048576));
    assert(!ml_device_supported_read(0xc86014,1048576));
    assert(!ml_device_supported_read(0xb36014,2097152));
    assert(ml_device_supported_write(0x856014,1048576));
    assert(ml_device_supported_write(0xb36014,1048576));
    assert(!ml_device_supported_write(0xc86014,1048576));
    assert(!ml_device_supported_write(0xb36014,2097152));
    assert(!ml_device_supported_write(0x856014,2097152));
    puts("SELECT clockwise/counterclockwise, bounce, PLAY release, OCT fallback, viewport, NOR gates OK");
}
static void dialog_ticks(ml_browser_dialog_keys *k,unsigned n,unsigned buttons,int allow,
                         ml_browser_dialog_event expected){
    for(unsigned i=0;i<n;i++)
        assert(ml_browser_dialog_tick(k,buttons,0,allow)==(i+1u==n?expected:ML_DIALOG_WAIT));
}
static void confirmation(void){
    ml_browser_dialog_keys k={0};
    /* Held on entry cannot confirm by merely releasing. */
    dialog_ticks(&k,100,1,1,ML_DIALOG_WAIT);
    dialog_ticks(&k,12,0,1,ML_DIALOG_WAIT);
    dialog_ticks(&k,1,1,1,ML_DIALOG_WAIT);
    dialog_ticks(&k,12,0,1,ML_DIALOG_WAIT); /* bounce */
    dialog_ticks(&k,30,1,1,ML_DIALOG_WAIT);
    dialog_ticks(&k,12,0,1,ML_DIALOG_INSTALL);
    dialog_ticks(&k,100,0,1,ML_DIALOG_WAIT);
    for(unsigned oct=2;oct<=4;oct+=2){
        memset(&k,0,sizeof k);
        dialog_ticks(&k,12,0,1,ML_DIALOG_WAIT);
        dialog_ticks(&k,20,oct,1,ML_DIALOG_WAIT);
        dialog_ticks(&k,12,0,1,ML_DIALOG_BACK);
    }
    /* A chord, including releasing OCT before PLAY, cannot install. */
    memset(&k,0,sizeof k);
    dialog_ticks(&k,12,0,1,ML_DIALOG_WAIT);
    dialog_ticks(&k,20,3,1,ML_DIALOG_WAIT);
    dialog_ticks(&k,20,1,1,ML_DIALOG_WAIT);
    dialog_ticks(&k,12,0,1,ML_DIALOG_BACK);
    /* Exact timeout while released or held, never a flash authorization. */
    memset(&k,0,sizeof k);
    dialog_ticks(&k,12,0,1,ML_DIALOG_WAIT);
    assert(ml_browser_dialog_tick(&k,0,119999,1)==ML_DIALOG_WAIT);
    assert(ml_browser_dialog_tick(&k,0,120000,1)==ML_DIALOG_TIMEOUT);
    memset(&k,0,sizeof k);
    dialog_ticks(&k,12,0,1,ML_DIALOG_WAIT);
    dialog_ticks(&k,20,1,1,ML_DIALOG_WAIT);
    assert(ml_browser_dialog_tick(&k,1,120000,1)==ML_DIALOG_TIMEOUT);
    ml_browser_keys list={0};
    tick(&list,20,1,0,ML_KEY_NONE);
    tick(&list,12,0,0,ML_KEY_NONE); /* timed-out held PLAY release is suppressed */
    tick(&list,130000,0,0,ML_KEY_NONE); /* list remains usable indefinitely */
    tick(&list,20,1,0,ML_KEY_NONE);
    tick(&list,12,0,0,ML_KEY_SELECT);
    /* Dry run never installs; OCT and timeout still go back. */
    memset(&k,0,sizeof k);
    dialog_ticks(&k,12,0,0,ML_DIALOG_WAIT);
    dialog_ticks(&k,20,1,0,ML_DIALOG_WAIT);
    dialog_ticks(&k,12,0,0,ML_DIALOG_WAIT);
    dialog_ticks(&k,20,4,0,ML_DIALOG_WAIT);
    dialog_ticks(&k,12,0,0,ML_DIALOG_BACK);
    assert(ml_browser_dialog_tick(&k,0,120000,0)==ML_DIALOG_TIMEOUT);
    puts("Independent PLAY confirmation, OCT back, chord rejection, timeout, fresh browser and dry run OK");
}
int main(void){basic();crossing();length();invalid();bounds();pagination();keys();confirmation();
    puts("All native FWSC browser tests passed");return 0;}

