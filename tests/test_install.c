/* SPDX-License-Identifier: GPL-3.0-only */
#include "install.h"
#include "sha256.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

static struct {
    uint8_t flash[ML_CAPACITY],before[ML_CAPACITY],source[FWSC_PLAN_END];
    uint32_t erased[ML_SECTORS],pages,erase_count,fail_erase,fail_program,corrupt_page;
    int source_fail,probe;
} t;
static ml_install s;
static int source(void *ctx,uint32_t a,uint8_t *d){
    (void)ctx;if(!ml_install_app(a)||t.source_fail)return -1;
    memcpy(d,t.source+a,ML_SECTOR);return 0;
}
static int before(void *ctx,uint32_t a,uint8_t *d,uint32_t n){
    (void)ctx;assert(a<=ML_CAPACITY&&n<=ML_CAPACITY-a);memcpy(d,t.before+a,n);return 0;
}
static int flash(void *ctx,uint32_t a,uint8_t *d,uint32_t n){
    (void)ctx;assert(a<=ML_CAPACITY&&n<=ML_CAPACITY-a);memcpy(d,t.flash+a,n);return 0;
}
static int erase(void *ctx,uint32_t a){
    (void)ctx;assert(ml_install_app(a)||ml_install_reset(a));
    if(t.probe)assert(a==ML_PROBE_ADDR);
    if(t.fail_erase==a)return -1;
    assert(!t.erased[a/ML_SECTOR]);t.erased[a/ML_SECTOR]=++t.erase_count;
    memset(t.flash+a,0xff,ML_SECTOR);return 0;
}
static int program(void *ctx,uint32_t a,const uint8_t *d){
    (void)ctx;assert(!(a&(ML_PAGE-1)));
    if(t.probe)assert((a&~(ML_SECTOR-1))==ML_PROBE_ADDR);else assert(ml_install_app(a&~(ML_SECTOR-1)));
    if(t.fail_program==a)return -1;
    for(unsigned j=0;j<ML_PAGE;j++){assert((t.flash[a+j]&d[j])==d[j]);t.flash[a+j]&=d[j];}
    if(t.corrupt_page==a)t.flash[a]^=1;
    t.pages++;return 0;
}
static ml_install_io io={0,source,before,flash,erase,program,0};
static void setup(void){
    memset(&t,0,sizeof t);memset(&s,0,sizeof s);
    for(uint32_t i=0;i<ML_CAPACITY;i++)t.before[i]=(uint8_t)(i^(i>>8)^(i>>17));
    memcpy(t.flash,t.before,ML_CAPACITY);
    memcpy(t.source,t.before,FWSC_PLAN_END);
    t.source[0x4000]^=1;t.source[0x5000]^=1;t.source[0x92fff]^=1;
    memset(t.source+0x6000,0xff,ML_SECTOR);
    t.fail_erase=t.fail_program=t.corrupt_page=0xffffffffu;
}
static void prepared(void){
    assert(ml_install_prepare(&io,&s)==ML_INSTALL_OK);
    assert(s.prepared&&s.changed==4&&s.matching==139&&s.reset_nonblank==FWSC_PLAN_RESET_COUNT);
    assert(!t.erase_count&&!t.pages);
}
static void verify_sha(void){
    uint8_t hash[32];char str[65];const char *abc="abc";
    ml_sha256((const uint8_t *)abc,3,hash);
    for(unsigned i=0;i<32;i++)sprintf(str+i*2,"%02x",hash[i]);
    assert(!strcmp(str,"ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad"));
    memset(t.source,0xa5,4096);ml_sha256(t.source,4096,hash);
    for(unsigned i=0;i<32;i++)sprintf(str+i*2,"%02x",hash[i]);
    assert(!strcmp(str,"f600eca824e84a43f0691b267bd620e462c50da165c5b80e17aecb7a924f1fa8"));
    printf("SHA256 4096: %s\n",str);
}
int main(void){
    verify_sha();
    setup();
    assert(ml_install_execute(&io,&s)==ML_INSTALL_STATE);
    assert(ml_install_verify(&io,&s)==ML_INSTALL_STATE);
    assert(!t.erase_count);puts("Unprepared install refused");
    setup();t.before[0xff123]^=1;
    assert(ml_install_prepare(&io,&s)==ML_INSTALL_BACKUP_MISMATCH&&!s.prepared&&!t.erase_count);
    puts("Wrong full backup refused");
    setup();t.source_fail=1;
    assert(ml_install_prepare(&io,&s)==ML_INSTALL_SOURCE&&!s.prepared&&!t.erase_count);
    puts("Source IO before writes refused");
    setup();prepared();t.source[0x5000]^=2;
    assert(ml_install_execute(&io,&s)==ML_INSTALL_CHANGED_SOURCE&&!t.erase_count);
    puts("Changed source refused before first erase");
    setup();prepared();t.flash[0x5000]^=1;
    assert(ml_install_execute(&io,&s)==ML_INSTALL_BACKUP_MISMATCH&&!t.erase_count);
    puts("Unexpected target change refused before first erase");
    setup();prepared();t.fail_erase=0x5000;
    assert(ml_install_execute(&io,&s)==ML_INSTALL_ERASE&&!s.executed&&!t.erase_count);
    puts("Erase failure stops");
    setup();prepared();t.fail_program=0x5000;
    assert(ml_install_execute(&io,&s)==ML_INSTALL_PROGRAM&&!s.executed&&t.erase_count==1);
    assert(!t.erased[4]);puts("Program failure stops before header");
    setup();prepared();t.corrupt_page=0x5000;
    assert(ml_install_execute(&io,&s)==ML_INSTALL_READBACK&&!s.executed&&t.erase_count==1);
    puts("Corrupt readback stops");
    setup();prepared();
    assert(ml_install_execute(&io,&s)==ML_INSTALL_OK);
    assert(s.app_written==4&&s.reset_written==FWSC_PLAN_RESET_COUNT&&t.erase_count==4+FWSC_PLAN_RESET_COUNT&&t.erased[4]==4+FWSC_PLAN_RESET_COUNT);
#if defined(ML_SUM1_TRANSITION)
    for(uint32_t a=0;a<ML_CAPACITY;a+=ML_SECTOR){
        int allowed=a==0xfc000u||a==0xfd000u||a==0xfe000u;
        assert(!!ml_install_reset(a)==allowed);
        if(allowed)assert(t.erased[a/ML_SECTOR]);
        else if(!ml_install_app(a))assert(!t.erased[a/ML_SECTOR]);
    }
    assert(!ml_install_reset(0xfc0001u)&&!ml_install_reset(0xfc001u));
#elif defined(ML_MASHINA_CLEAN_POOL)
    /* Independent expected whitelist, exhaustive over the physical chip. */
    for(uint32_t a=0;a<ML_CAPACITY;a+=ML_SECTOR){
        int allowed=(a>=0xa0000u&&a<0xc0000u)||a==0xd8000u||a==0xd9000u;
        assert(!!ml_install_reset(a)==allowed);
        if(allowed)assert(t.erased[a/ML_SECTOR]);
        else if(!ml_install_app(a))assert(!t.erased[a/ML_SECTOR]);
    }
    assert(!ml_install_reset(0xa0001)&&!ml_install_reset(0xd8001));
    assert(!ml_install_reset(0xc0000)&&!ml_install_reset(0xd7000)&&!ml_install_reset(0xda000));
#elif defined(ML_MASHINA_TRANSITION)
    assert(t.erased[0xa0]&&t.erased[0xa1]);
    assert(!t.erased[0xd6]&&!t.erased[0xd7]&&!t.erased[0xfc]&&!t.erased[0xfd]);
    assert(!ml_install_reset(0xd6000)&&!ml_install_reset(0xd7000)&&!ml_install_reset(0xfc000)&&!ml_install_reset(0xfd000));
    assert(ml_install_reset(0xa0000)&&ml_install_reset(0xa1000)&&!ml_install_reset(0xa2000)&&!ml_install_reset(0xa0001));
#else
    assert(!t.erased[0xa0]&&!t.erased[0xa1]);
#endif
    assert(ml_install_verify(&io,&s)==ML_INSTALL_OK&&s.verified==256);
    for(uint32_t a=0;a<ML_CAPACITY;a+=ML_SECTOR){
        if(ml_install_app(a))assert(!memcmp(t.flash+a,t.source+a,ML_SECTOR));
        else if(ml_install_reset(a))for(unsigned j=0;j<ML_SECTOR;j++)assert(t.flash[a+j]==0xff);
        else assert(!memcmp(t.before+a,t.flash+a,ML_SECTOR)&&!t.erased[a/ML_SECTOR]);
    }
    assert(ml_install_execute(&io,&s)==ML_INSTALL_STATE);
    assert(!ml_install_app(0)&&!ml_install_app(0x93000)&&!ml_install_app(0x4001)&&!ml_install_app(0xffffffffu));
    puts("Exact complete install; every excluded byte unchanged; header last");
    t.flash[0xff000]^=1;
    assert(ml_install_verify(&io,&s)==ML_INSTALL_READBACK&&s.verified<256);
    puts("Post-install protected-byte corruption caught");
    setup();prepared();assert(ml_install_execute(&io,&s)==ML_INSTALL_OK);
    t.before[0xff000]^=1;
    assert(ml_install_verify(&io,&s)==ML_INSTALL_CHANGED_SOURCE&&s.verified<256);
    puts("Changed preserved-data source caught");
#ifdef ML_MASHINA_CLEAN_POOL
    /* Blank sectors must remain un-erased; sample bytes which happen to
     * resemble torn FPS1 headers must not survive in the clean pool. */
    setup();
    memset(t.before+0xa1000,0xff,ML_SECTOR);
    memset(t.before+0xd9000,0xff,ML_SECTOR);
    memcpy(t.flash,t.before,ML_CAPACITY);
    t.before[0xaa000]=t.flash[0xaa000]=0xf7;
    t.before[0xaa001]=t.flash[0xaa001]=0xf7;
    t.before[0xaa002]=t.flash[0xaa002]=0xf7;
    t.before[0xaa003]=t.flash[0xaa003]=0xf7;
    assert(ml_install_prepare(&io,&s)==ML_INSTALL_OK&&s.reset_nonblank==32);
    assert(ml_install_execute(&io,&s)==ML_INSTALL_OK&&s.reset_written==32);
    assert(!t.erased[0xa1]&&!t.erased[0xd9]);
    assert(ml_install_verify(&io,&s)==ML_INSTALL_OK&&s.verified==256);
    for(uint32_t a=0xa0000u;a<0xc0000u;a+=ML_SECTOR)
        for(unsigned j=0;j<ML_SECTOR;j++)assert(t.flash[a+j]==0xff);
    for(uint32_t a=0xd8000u;a<0xda000u;a+=ML_SECTOR)
        for(unsigned j=0;j<ML_SECTOR;j++)assert(t.flash[a+j]==0xff);
    puts("Full clean pool/witness blank; already-blank sectors not erased");
#endif
#if defined(ML_MASHINA_TRANSITION) || defined(ML_SUM1_TRANSITION)
    setup();prepared();
    assert(ml_probe_restore(&io,&s)==ML_INSTALL_STATE&&!t.erase_count);
    puts("HYBRID single-sector probe disabled in MASHINA transition");
    puts("All cross-family NOR tests passed");
#else
    setup();t.probe=1;prepared();
    assert(ml_probe_restore(&io,&s)==ML_INSTALL_OK&&s.verified==256);
    assert(t.erase_count==1&&t.erased[ML_PROBE_ADDR/ML_SECTOR]==1&&t.pages==16);
    assert(!memcmp(t.flash,t.before,ML_CAPACITY));
    assert(ml_probe_restore(&io,&s)==ML_INSTALL_STATE);
    puts("Single-sector erase + restore preserves every flash byte");
    setup();t.probe=1;prepared();t.before[ML_PROBE_ADDR]^=1;
    assert(ml_probe_restore(&io,&s)==ML_INSTALL_CHANGED_SOURCE&&!t.erase_count);
    puts("Single-sector changed recovery source refused");
    setup();t.probe=1;prepared();t.fail_program=ML_PROBE_ADDR;
    assert(ml_probe_restore(&io,&s)==ML_INSTALL_PROGRAM&&t.erase_count==1&&!s.executed);
    assert(!memcmp(t.flash,t.before,ML_PROBE_ADDR));
    assert(!memcmp(t.flash+ML_PROBE_ADDR+ML_SECTOR,t.before+ML_PROBE_ADDR+ML_SECTOR,ML_CAPACITY-ML_PROBE_ADDR-ML_SECTOR));
    puts("Single-sector program failure cannot touch other sectors");
    setup();t.probe=1;prepared();t.flash[0x10]^=1;
    assert(ml_probe_restore(&io,&s)==ML_INSTALL_READBACK&&!s.executed);
    puts("Post-restore full-flash mismatch caught");
    puts("All 15 installation and single-sector tests passed");
#endif
    return 0;
}
