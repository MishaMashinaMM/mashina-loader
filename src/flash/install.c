/* SPDX-License-Identifier: GPL-3.0-only */
/* Shared controlled install; standard builds use a validated sector mask.
 * Source adapter must first pass all FWSC package, layout, chip-key checks.
 * Before the first erase: exact full-device backup comparison, SHA-256 seal
 * of each intended final sector, then fresh physical confirmation (caller).
 * SHA-256 assures consistency, not package publisher authenticity. */
#include "install.h"
#include "sha256.h"
#include <stddef.h>
void *memset(void *,int,size_t);
int memcmp(const void *,const void *,size_t);
#ifdef ML_STANDARD_INSTALL
static int source_allowed(const ml_install *s,uint32_t a){return ml_standard_mask_has(s->allowed,a);}
int ml_install_app(uint32_t a){(void)a;return 0;} /* no fixed profile in this build */
int ml_install_reset(uint32_t a){(void)a;return 0;}
#else
int ml_install_app(uint32_t a){return !(a&(ML_SECTOR-1))&&a>=FWSC_PLAN_FIRST&&a<FWSC_PLAN_END;}
int ml_install_reset(uint32_t a){return fwsc_reset_sector(a);}
static int source_allowed(const ml_install *s,uint32_t a){(void)s;return ml_install_app(a);}
#endif
static int blank(const uint8_t *b,uint32_t n){while(n--)if(*b++!=0xff)return 0;return 1;}
static int seal_matches(ml_install *s,uint32_t a){
    uint8_t hash[32];ml_sha256(s->staged,ML_SECTOR,hash);
    return !memcmp(hash,s->digest[a/ML_SECTOR],32);
}
#ifdef ML_STANDARD_INSTALL
ml_install_rc ml_install_prepare_standard(const ml_install_io *io,ml_install *s,const ml_standard_plan *p){
    memset(s,0,sizeof *s);
    if(!ml_standard_plan_valid(p)||!p->compared)return ML_INSTALL_STATE;
    for(unsigned i=0;i<sizeof s->allowed;i++)s->allowed[i]=p->mask[i];
#else
ml_install_rc ml_install_prepare(const ml_install_io *io,ml_install *s){
    memset(s,0,sizeof *s);
#endif
    for(uint32_t a=0;a<ML_CAPACITY;a+=ML_SECTOR){
        s->at=a;
        if(io->backup(io->ctx,a,s->staged,ML_SECTOR))return ML_INSTALL_BACKUP;
        if(io->flash(io->ctx,a,s->readback,ML_SECTOR))return ML_INSTALL_FLASH;
        if(memcmp(s->staged,s->readback,ML_SECTOR))return ML_INSTALL_BACKUP_MISMATCH;
        ml_sha256(s->staged,ML_SECTOR,s->original_digest[a/ML_SECTOR]);
        if(source_allowed(s,a)){
            if(io->source(io->ctx,a,s->staged))return ML_INSTALL_SOURCE;
            if(memcmp(s->staged,s->readback,ML_SECTOR))s->changed++;else s->matching++;
        }else if(ml_install_reset(a)){
            if(!blank(s->readback,ML_SECTOR))s->reset_nonblank++;
            memset(s->staged,0xff,ML_SECTOR);
        }
        ml_sha256(s->staged,ML_SECTOR,s->digest[a/ML_SECTOR]);
    }
    s->prepared=1;return ML_INSTALL_OK;
}
static ml_install_rc replace(const ml_install_io *io,ml_install *s,uint32_t a){
    s->at=a;
    if(source_allowed(s,a)){
        if(io->source(io->ctx,a,s->staged))return ML_INSTALL_SOURCE;
    }else if(ml_install_reset(a))memset(s->staged,0xff,ML_SECTOR);
    else return ML_INSTALL_STATE;
    if(!seal_matches(s,a))return ML_INSTALL_CHANGED_SOURCE;
    if(io->flash(io->ctx,a,s->readback,ML_SECTOR))return ML_INSTALL_FLASH;
    /* A sector not yet touched by us must still equal the sealed original.
     * Unexpected flash changes, read errors or address aliasing stop before
     * an erase rather than silently accepting a different starting state. */
    uint8_t original[32];ml_sha256(s->readback,ML_SECTOR,original);
    if(memcmp(original,s->original_digest[a/ML_SECTOR],32))return ML_INSTALL_BACKUP_MISMATCH;
    if(!memcmp(s->staged,s->readback,ML_SECTOR))return ML_INSTALL_OK;
    if(io->progress)io->progress(io->ctx,a);
    if(io->erase(io->ctx,a))return ML_INSTALL_ERASE;
    if(io->flash(io->ctx,a,s->readback,ML_SECTOR)||!blank(s->readback,ML_SECTOR))return ML_INSTALL_READBACK;
    for(uint32_t p=0;p<ML_SECTOR;p+=ML_PAGE)
        if(!blank(s->staged+p,ML_PAGE)&&io->program(io->ctx,a+p,s->staged+p))return ML_INSTALL_PROGRAM;
    if(io->flash(io->ctx,a,s->readback,ML_SECTOR)||memcmp(s->staged,s->readback,ML_SECTOR))return ML_INSTALL_READBACK;
    if(source_allowed(s,a))s->app_written++;else s->reset_written++;
    return ML_INSTALL_OK;
}
ml_install_rc ml_install_execute(const ml_install_io *io,ml_install *s){
    if(!s->prepared||s->started)return ML_INSTALL_STATE;
    s->started=1;
    /* Write application body, then explicit clean markers, then app header.
     * This is not atomic, and a failed/interrupted run requires PC recovery. */
    ml_install_rc rc;
#ifdef ML_STANDARD_INSTALL
    if(!ml_standard_mask_valid(s->allowed))return ML_INSTALL_STATE;
    for(uint32_t a=ML_STD_FIRST+ML_SECTOR;a<ML_STD_LIMIT;a+=ML_SECTOR)
        if(source_allowed(s,a)&&(rc=replace(io,s,a)))return rc;
#else
    for(uint32_t a=FWSC_PLAN_FIRST+ML_SECTOR;a<FWSC_PLAN_END;a+=ML_SECTOR)
        if((rc=replace(io,s,a)))return rc;
    for(uint32_t a=FWSC_PLAN_END;a<ML_CAPACITY;a+=ML_SECTOR)
        if(ml_install_reset(a)&&(rc=replace(io,s,a)))return rc;
#endif
    if((rc=replace(io,s,FWSC_PLAN_FIRST)))return rc;
    if(s->app_written!=s->changed||s->reset_written!=s->reset_nonblank)return ML_INSTALL_STATE;
    s->executed=1;return ML_INSTALL_OK;
}
ml_install_rc ml_install_verify(const ml_install_io *io,ml_install *s){
    if(!s->executed)return ML_INSTALL_STATE;
    s->verified=0;
    /* Verify all 256 sectors against sealed intended contents and exact
     * source bytes, including the entire boot and unit-specific reserve. */
    for(uint32_t a=0;a<ML_CAPACITY;a+=ML_SECTOR){
        s->at=a;
        if(source_allowed(s,a)){
            if(io->source(io->ctx,a,s->staged))return ML_INSTALL_SOURCE;
        }else if(ml_install_reset(a))memset(s->staged,0xff,ML_SECTOR);
        else if(io->backup(io->ctx,a,s->staged,ML_SECTOR))return ML_INSTALL_BACKUP;
        if(!seal_matches(s,a))return ML_INSTALL_CHANGED_SOURCE;
        if(io->flash(io->ctx,a,s->readback,ML_SECTOR)||memcmp(s->staged,s->readback,ML_SECTOR))return ML_INSTALL_READBACK;
        s->verified++;
    }
    return ML_INSTALL_OK;
}
#if !defined(ML_MASHINA_TRANSITION) && !defined(ML_SUM1_TRANSITION) && !defined(ML_STANDARD_INSTALL)
static int original_matches(ml_install *s,uint32_t a){
    uint8_t hash[32];ml_sha256(s->staged,ML_SECTOR,hash);
    return !memcmp(hash,s->original_digest[a/ML_SECTOR],32);
}
#endif
ml_install_rc ml_probe_restore(const ml_install_io *io,ml_install *s){
#if defined(ML_MASHINA_TRANSITION) || defined(ML_SUM1_TRANSITION) || defined(ML_STANDARD_INSTALL)
    /* Cross-family installers must never expose the HYBRID erase/restore operation. */
    (void)io;(void)s;return ML_INSTALL_STATE;
#else
    if(!s->prepared||s->started)return ML_INSTALL_STATE;
    s->started=1;s->at=ML_PROBE_ADDR;s->verified=0;
    /* Re-read sealed original bytes, require nonblank target to exercise
     * both erase and programming. No app, boot, or other reset writes. */
    if(io->backup(io->ctx,ML_PROBE_ADDR,s->staged,ML_SECTOR))return ML_INSTALL_BACKUP;
    if(!original_matches(s,ML_PROBE_ADDR))return ML_INSTALL_CHANGED_SOURCE;
    if(io->flash(io->ctx,ML_PROBE_ADDR,s->readback,ML_SECTOR))return ML_INSTALL_FLASH;
    if(memcmp(s->staged,s->readback,ML_SECTOR))return ML_INSTALL_BACKUP_MISMATCH;
    if(blank(s->staged,ML_SECTOR))return ML_INSTALL_STATE;
    if(io->progress)io->progress(io->ctx,ML_PROBE_ADDR);
    if(io->erase(io->ctx,ML_PROBE_ADDR))return ML_INSTALL_ERASE;
    if(io->flash(io->ctx,ML_PROBE_ADDR,s->readback,ML_SECTOR)||!blank(s->readback,ML_SECTOR))return ML_INSTALL_READBACK;
    for(uint32_t p=0;p<ML_SECTOR;p+=ML_PAGE)
        if(!blank(s->staged+p,ML_PAGE)&&io->program(io->ctx,ML_PROBE_ADDR+p,s->staged+p))return ML_INSTALL_PROGRAM;
    if(io->flash(io->ctx,ML_PROBE_ADDR,s->readback,ML_SECTOR)||memcmp(s->staged,s->readback,ML_SECTOR))return ML_INSTALL_READBACK;
    if(io->progress)io->progress(io->ctx,ML_CAPACITY);
    for(uint32_t a=0;a<ML_CAPACITY;a+=ML_SECTOR){
        s->at=a;
        if(io->backup(io->ctx,a,s->staged,ML_SECTOR))return ML_INSTALL_BACKUP;
        if(!original_matches(s,a))return ML_INSTALL_CHANGED_SOURCE;
        if(io->flash(io->ctx,a,s->readback,ML_SECTOR)||memcmp(s->staged,s->readback,ML_SECTOR))return ML_INSTALL_READBACK;
        s->verified++;
    }
    s->executed=1;return ML_INSTALL_OK;
#endif
}
const char *ml_install_error(ml_install_rc rc){
    switch(rc){
    case ML_INSTALL_OK:return "OK";
    case ML_INSTALL_SOURCE:return "FWSC SECTOR READ OR CRC ERROR";
    case ML_INSTALL_BACKUP:return "BACKUP READ FAILED";
    case ML_INSTALL_FLASH:return "DEVICE READ FAILED";
    case ML_INSTALL_BACKUP_MISMATCH:return "BACKUP DOES NOT MATCH DEVICE";
    case ML_INSTALL_CHANGED_SOURCE:return "SOURCE CHANGED";
    case ML_INSTALL_ERASE:return "ERASE FAILED";
    case ML_INSTALL_PROGRAM:return "PROGRAM FAILED";
    case ML_INSTALL_READBACK:return "READBACK MISMATCH";
    default:return "INSTALL STATE ERROR";
    }
}
