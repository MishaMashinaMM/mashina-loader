/* SPDX-License-Identifier: GPL-3.0-only */
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#define MASHINA_HOST_TEST 1
#include "reader.h"
#define FAT 32u
#define FATSZ 600u
#define DATA (FAT+FATSZ)
#define TOTAL 70000u
static uint8_t expected[PROBE_SIZE], loaded[PROBE_SIZE];
static const unsigned chain[]={4,8,5,11};
enum fault {GOOD, BAD_BOOT, NO_FOLDER, BAD_FILE, DUPLICATE, WRONG_SIZE, TRUNCATED, CYCLE, EXTRA_CHAIN, CORRUPT, IO_ERROR, DIR_CYCLE};
struct fake { uint8_t block[512]; unsigned fault,base,reads; };
static void put32(uint8_t *p,uint32_t v){for(unsigned i=0;i<4;i++)p[i]=(uint8_t)(v>>(8*i));}
static void put16(uint8_t *p,uint16_t v){p[0]=(uint8_t)v;p[1]=(uint8_t)(v>>8);}
static void entry(uint8_t *e,const char name[11],unsigned attr,unsigned first,unsigned size){memcpy(e,name,11);e[11]=attr;put16(e+26,(uint16_t)first);put32(e+28,size);}
static int read_fake(void *ctx,uint32_t lba){
    struct fake *m=ctx;uint8_t *b=m->block;memset(b,0,512);++m->reads;
    if(lba>=m->base+TOTAL)return -1;
    if(lba==0&&m->base){b[450]=0x0c;put32(b+454,m->base);put32(b+458,TOTAL);put16(b+510,0xaa55);return 0;}
    if(lba<m->base)return -1;
    lba-=m->base;
    if(lba==0){if(m->fault==BAD_BOOT)return 0;put16(b+11,512);b[13]=1;put16(b+14,FAT);b[16]=1;put32(b+32,TOTAL);put32(b+36,FATSZ);put32(b+44,2);put16(b+510,0xaa55);return 0;}
    if(lba==FAT){put32(b+8,m->fault==DIR_CYCLE?2:0x0fffffff);put32(b+12,0x0fffffff);put32(b+16,m->fault==TRUNCATED?0x0fffffff:8);put32(b+8*4,m->fault==CYCLE?4:5);put32(b+5*4,11);put32(b+11*4,m->fault==EXTRA_CHAIN?4:0x0fffffff);return 0;}
    if(lba==DATA){if(m->fault==DIR_CYCLE){memset(b,0xe5,512);return 0;}if(m->fault!=NO_FOLDER)entry(b,"LOADER     ",0x10,3,0);return 0;}
    if(lba==DATA+1){if(m->fault!=BAD_FILE){entry(b,"PROBE   BIN",0x20,4,m->fault==WRONG_SIZE?1024:PROBE_SIZE);if(m->fault==DUPLICATE)entry(b+32,"PROBE   BIN",0x20,4,PROBE_SIZE);}return 0;}
    for(unsigned i=0;i<4;i++)if(lba==DATA+chain[i]-2){if(m->fault==IO_ERROR&&i==2)return -1;memcpy(b,expected+512*i,512);if(m->fault==CORRUPT&&i==3)b[400]^=1;return 0;}
    return 0;
}
static void run(enum fault mode,unsigned base,enum probe_rc want){
    struct fake m={{0},mode,base,0};sqfat_t fat={base+TOTAL,0,0,0,0,0,0,m.block,read_fake,&m};
    memset(loaded,0,PROBE_SIZE);enum probe_rc got=probe_load(&fat,loaded,expected);
    if(got!=want)fprintf(stderr,"fault=%u base=%u got=%u expected=%u\n",mode,base,got,want);
    assert(got==want);if(got==PROBE_OK)assert(!memcmp(loaded,expected,PROBE_SIZE));assert(m.reads<2100);
}
int main(void){
    for(unsigned i=0;i<PROBE_SIZE;i++)expected[i]=(uint8_t)((i*31+i/512*61)^0xa5);
    run(GOOD,0,PROBE_OK);run(GOOD,2048,PROBE_OK);run(BAD_BOOT,0,PROBE_FAT);run(NO_FOLDER,0,PROBE_FOLDER);run(BAD_FILE,0,PROBE_FILE);
    run(DUPLICATE,0,PROBE_FILE);run(WRONG_SIZE,0,PROBE_LENGTH);run(TRUNCATED,0,PROBE_CHAIN);run(CYCLE,0,PROBE_CHAIN);run(EXTRA_CHAIN,0,PROBE_CHAIN);
    run(CORRUPT,2048,PROBE_BYTES);run(IO_ERROR,0,PROBE_CHAIN);run(DIR_CYCLE,0,PROBE_FOLDER);
    puts("PASS: 13 read-only FAT32 cases (including fragmented file, MBR, corruption and bounded loops)");return 0;
}
