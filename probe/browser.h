/* SPDX-License-Identifier: GPL-3.0-only */
/* Strict read-only VFAT directory enumeration for FM1 firmware packages.
 * Four-character .fwsc extensions require VFAT long-name records. Never
 * substitute an 8.3 alias for an invalid or unrelated long name. */
#ifndef ML_FWSC_BROWSER_H
#define ML_FWSC_BROWSER_H
#include <stdint.h>
#include "usb_storage_fat.h"

#define ML_BROWSER_MAX 32u
#define ML_BROWSER_NAME 256u
#define ML_BROWSER_DIR_SECTORS 1024u

typedef struct {
    uint32_t first,size;
    char name[ML_BROWSER_NAME]; /* full display name; non-ASCII shown as '?' */
    char alias[13];             /* unique 8.3 alias for disambiguation */
} ml_browser_file;

typedef enum {
    ML_BROWSER_OK=0, ML_BROWSER_IO, ML_BROWSER_TOO_MANY, ML_BROWSER_AMBIGUOUS
} ml_browser_rc;

typedef struct {
    uint16_t chars[260];
    unsigned slots,remaining,sum;
} ml_lfn;

static void ml_lfn_reset(ml_lfn *v){v->slots=0;v->remaining=0;v->sum=256u;}

static void ml_lfn_feed(ml_lfn *v,const uint8_t *e){
    static const uint8_t at[13]={1,3,5,7,9,14,16,18,20,22,24,28,30};
    unsigned k=e[0]&31u;
    if((e[0]&0xa0u)||!k||k>20u||e[11]!=15u||e[12]||sf_le(e+26,2)){
        ml_lfn_reset(v);return;
    }
    if(e[0]&64u){v->slots=k*13u;v->remaining=k;v->sum=e[13];}
    if(!v->remaining||v->remaining!=k||v->sum!=e[13]){
        ml_lfn_reset(v);return;
    }
    for(unsigned j=0;j<13;j++)v->chars[(k-1u)*13u+j]=(uint16_t)sf_le(e+at[j],2);
    v->remaining--;
}

static unsigned ml_upper(unsigned c){return c>='a'&&c<='z'?c-32u:c;}

/* Return the validated filename length, or zero. Reject embedded terminators,
 * invalid padding and illegal path/control characters. */
static unsigned ml_lfn_length(const ml_lfn *v,const uint8_t *entry){
    if(!v->slots||v->remaining||v->sum!=sf_checksum(entry))return 0;
    unsigned n=0;
    while(n<v->slots&&v->chars[n]){
        unsigned c=v->chars[n];
        if(c==0xffffu||c<32u||c==127u||c=='/'||c=='\\'||c=='"'||
           c=='*'||c==':'||c=='<'||c=='>'||c=='?'||c=='|')return 0;
        n++;
    }
    if(!n||n>255u)return 0;
    if(n<v->slots){
        /* Terminator must be in the final ordinal's 13-code-unit slot;
         * superfluous LFN records are malformed. */
        if(n+13u<v->slots)return 0;
        for(unsigned j=n+1u;j<v->slots;j++)if(v->chars[j]!=0xffffu)return 0;
    }
    return n;
}

static int ml_fwsc_suffix(const ml_lfn *v,unsigned n){
    return n>5u&&v->chars[n-5u]=='.'&&ml_upper(v->chars[n-4u])=='F'&&
        ml_upper(v->chars[n-3u])=='W'&&ml_upper(v->chars[n-2u])=='S'&&
        ml_upper(v->chars[n-1u])=='C';
}

static void ml_browser_alias(char out[13],const uint8_t *e){
    unsigned j=0;
    for(unsigned i=0;i<8u&&e[i]!=' ';i++)out[j++]=(char)ml_upper(e[i]);
    if(e[8]!=' '){
        out[j++]='.';
        for(unsigned i=8;i<11u&&e[i]!=' ';i++)out[j++]=(char)ml_upper(e[i]);
    }
    out[j]=0;
}

static ml_browser_rc ml_browser_scan(sqfat_t *fat,uint32_t c,ml_browser_file *files,
                                      uint32_t cap,uint32_t *count){
    ml_lfn v;ml_lfn_reset(&v);*count=0;
    unsigned sectors=0;
    if(cap>ML_BROWSER_MAX)cap=ML_BROWSER_MAX;
    while(sf_cluster(fat,c)){
        for(uint32_t s=0;s<fat->spc;s++){
            if(++sectors>ML_BROWSER_DIR_SECTORS||sf_read(fat,sf_lba(fat,c)+s))
                return ML_BROWSER_IO;
            for(const uint8_t *e=fat->sec;e<fat->sec+512;e+=32){
                if(!e[0])return ML_BROWSER_OK;
                if(e[0]==0xe5){ml_lfn_reset(&v);continue;}
                if(e[11]==15u){ml_lfn_feed(&v,e);continue;}
                unsigned n=ml_lfn_length(&v,e);
                /* Only visible ordinary files, including read-only/archive.
                 * Skip directories, hidden/system files and volume labels. */
                if(!(e[11]&0x1eu)&&ml_fwsc_suffix(&v,n)){
                    ml_browser_file item;
                    memset(&item,0,sizeof item);
                    item.first=((sf_le(e+20,2)<<16)|sf_le(e+26,2))&0x0fffffffu;
                    item.size=sf_le(e+28,4);
                    for(unsigned i=0;i<n;i++){
                        unsigned x=ml_upper(v.chars[i]);
                        item.name[i]=(char)(x>126u?'?':x);
                    }
                    ml_browser_alias(item.alias,e);
                    /* Corrupt/aliased directory entries must not present two
                     * apparently independent candidate files. Invalid empty
                     * files can be listed and then rejected on selection. */
                    for(unsigned j=0;j<*count;j++)
                        if(!memcmp(files[j].alias,item.alias,sizeof item.alias)||
                           (item.first>=2u&&files[j].first==item.first))
                            return ML_BROWSER_AMBIGUOUS;
                    if(*count>=cap)return ML_BROWSER_TOO_MANY;
                    unsigned k=0;
                    while(k<*count){
                        int diff=memcmp(files[k].name,item.name,sizeof item.name);
                        if(diff>0||(!diff&&memcmp(files[k].alias,item.alias,sizeof item.alias)>0))break;
                        k++;
                    }
                    for(unsigned j=(*count)++;j>k;j--)files[j]=files[j-1u];
                    files[k]=item;
                }
                ml_lfn_reset(&v);
            }
        }
        c=sf_next(fat,c);
        if(c>=0x0ffffff8u)return ML_BROWSER_OK;
    }
    return ML_BROWSER_IO;
}

/* Single tested hardware button: release on entry, short press/release moves
 * next, long hold selects. Sample every 10 ms; 3 samples debounce transitions.
 * The selection event alone never authorizes writes. */
typedef enum {ML_KEY_NONE,ML_KEY_NEXT,ML_KEY_SELECT,ML_KEY_TIMEOUT} ml_browser_event;
typedef struct {
    uint16_t idle,held;
    uint8_t raw,stable,samples,ready;
} ml_browser_keys;
static ml_browser_event ml_browser_tick(ml_browser_keys *k,int down){
    if(++k->idle>=12000u)return ML_KEY_TIMEOUT;
    unsigned d=!!down;
    if(d!=k->raw){k->raw=(uint8_t)d;k->samples=1;}
    else if(k->samples<3u)k->samples++;
    if(!k->ready){
        if(!d&&k->samples==3u){k->ready=1;k->stable=0;k->held=0;}
        return ML_KEY_NONE;
    }
    if(k->samples==3u&&k->stable!=k->raw){
        k->stable=k->raw;
        if(k->stable){k->held=0;k->idle=0;}
        else {
            unsigned held=k->held;k->held=0;
            if(held>=3u){k->idle=0;return ML_KEY_NEXT;}
        }
    }
    if(k->stable&&d&&++k->held>=100u)return ML_KEY_SELECT;
    return ML_KEY_NONE;
}
#endif
