/* SPDX-License-Identifier: GPL-3.0-only */
/* Strict read-only VFAT directory enumeration for FM1 firmware packages.
 * Four-character .fwsc extensions require VFAT long-name records. Never
 * substitute an 8.3 alias for an invalid or unrelated long name. */
#ifndef ML_FWSC_BROWSER_H
#define ML_FWSC_BROWSER_H
#include <stdint.h>
#include "usb_storage_fat.h"

#define ML_BROWSER_NAME 256u
#define ML_BROWSER_CACHE 12u /* RAM cache, not a directory/file limit */

typedef struct {
    uint32_t first,size,lba;
    uint8_t slot;
    char name[ML_BROWSER_NAME]; /* full display name; non-ASCII shown as '?' */
    char alias[13];             /* unique 8.3 alias for disambiguation */
} ml_browser_file;

typedef enum {
    ML_BROWSER_OK=0, ML_BROWSER_IO, ML_BROWSER_AMBIGUOUS, ML_BROWSER_CHANGED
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

/* Stream the whole directory with constant traversal memory. Brent cycle
 * detection plus the actual volume cluster count bound replaces the former
 * arbitrary 1024-sector cutoff. Retain LFN state across sector/cluster edges. */
typedef ml_browser_rc (*ml_browser_visit)(void *,const ml_browser_file *);
static ml_browser_rc ml_browser_walk(sqfat_t *fat,uint32_t c,ml_browser_visit visit,void *ctx){
    ml_lfn v;ml_lfn_reset(&v);
    uint32_t checkpoint=c,power=1u,span=0,clusters=0;
    while(sf_cluster(fat,c)){
        if(++clusters>fat->max-1u)return ML_BROWSER_IO;
        for(uint32_t s=0;s<fat->spc;s++){
            uint32_t lba=sf_lba(fat,c)+s;
            if(sf_read(fat,lba))return ML_BROWSER_IO;
            for(const uint8_t *e=fat->sec;e<fat->sec+512;e+=32){
                if(!e[0])return ML_BROWSER_OK;
                if(e[0]==0xe5){ml_lfn_reset(&v);continue;}
                if(e[11]==15u){ml_lfn_feed(&v,e);continue;}
                unsigned n=ml_lfn_length(&v,e);
                if(!(e[11]&0x1eu)&&ml_fwsc_suffix(&v,n)){
                    ml_browser_file item;
                    memset(&item,0,sizeof item);
                    item.first=((sf_le(e+20,2)<<16)|sf_le(e+26,2))&0x0fffffffu;
                    item.size=sf_le(e+28,4);
                    item.lba=lba;item.slot=(uint8_t)((e-fat->sec)/32u);
                    for(unsigned i=0;i<n;i++){
                        unsigned x=ml_upper(v.chars[i]);
                        item.name[i]=(char)(x>126u?'?':x);
                    }
                    ml_browser_alias(item.alias,e);
                    ml_browser_rc rc=visit(ctx,&item);
                    if(rc!=ML_BROWSER_OK)return rc;
                }
                ml_lfn_reset(&v);
            }
        }
        c=sf_next(fat,c);
        if(c>=0x0ffffff8u)return ML_BROWSER_OK;
        if(c==checkpoint)return ML_BROWSER_IO;
        if(++span==power){checkpoint=c;power*=2u;span=0;}
    }
    return ML_BROWSER_IO;
}
/* Full sort key, including physical entry position to break ties even when
 * limited-font Unicode display names collide. Never resolve by display text. */
static int ml_browser_cmp(const ml_browser_file *a,const ml_browser_file *b){
    int d=memcmp(a->name,b->name,sizeof a->name);
    if(d)return d;
    d=memcmp(a->alias,b->alias,sizeof a->alias);
    if(d)return d;
    if(a->lba!=b->lba)return a->lba<b->lba?-1:1;
    return (int)a->slot-(int)b->slot;
}
static int ml_browser_same(const ml_browser_file *a,const ml_browser_file *b){
    return !ml_browser_cmp(a,b)&&a->first==b->first&&a->size==b->size;
}
typedef struct {
    ml_browser_file files[ML_BROWSER_CACHE];
    uint32_t total,base,used;
} ml_browser_page;
typedef struct {
    ml_browser_page *page;
    const ml_browser_file *anchor;
    uint32_t eligible;
    unsigned matched;
    int reverse;
} ml_browser_page_ctx;
static ml_browser_rc ml_browser_page_visit(void *v,const ml_browser_file *item){
    ml_browser_page_ctx *ctx=v;
    ml_browser_page *p=ctx->page;
    if(p->total==UINT32_MAX)return ML_BROWSER_IO;
    p->total++;
    if(ctx->anchor){
        int cmp=ml_browser_cmp(item,ctx->anchor);
        if(!cmp){
            if(!ml_browser_same(item,ctx->anchor)||ctx->matched++)return ML_BROWSER_CHANGED;
            return ML_BROWSER_OK;
        }
        if(ctx->reverse?cmp>0:cmp<0)return ML_BROWSER_OK;
    }
    ctx->eligible++;
    unsigned k=0;
    while(k<p->used){
        int cmp=ml_browser_cmp(&p->files[k],item);
        if(ctx->reverse?cmp<0:cmp>0)break;
        k++;
    }
    if(k>=ML_BROWSER_CACHE)return ML_BROWSER_OK;
    if(p->used<ML_BROWSER_CACHE)p->used++;
    for(unsigned j=p->used-1u;j>k;j--)p->files[j]=p->files[j-1u];
    p->files[k]=*item;
    return ML_BROWSER_OK;
}
/* First/last page uses NULL anchor; next/previous uses the last/first
 * retained entry. Each scan selects only the nearest cache-sized batch.
 * Memory stays constant regardless of total file count. Pages are ascending. */
static ml_browser_rc ml_browser_load(sqfat_t *fat,uint32_t root,ml_browser_page *page,
                                    const ml_browser_file *anchor,int reverse){
    ml_browser_file copy;
    if(anchor){copy=*anchor;anchor=&copy;} /* anchor may point into old page */
    page->base=page->used=page->total=0;
    ml_browser_page_ctx ctx={page,anchor,0,0,reverse};
    ml_browser_rc rc=ml_browser_walk(fat,root,ml_browser_page_visit,&ctx);
    if(rc!=ML_BROWSER_OK)return rc;
    if(anchor&&!ctx.matched)return ML_BROWSER_CHANGED;
    page->base=reverse?ctx.eligible-page->used:page->total-ctx.eligible;
    if(reverse)for(unsigned i=0;i<page->used/2u;i++){
        ml_browser_file tmp=page->files[i];
        page->files[i]=page->files[page->used-1u-i];page->files[page->used-1u-i]=tmp;
    }
    return ML_BROWSER_OK;
}
static int ml_browser_contains(const ml_browser_page *page,uint32_t rank){
    return rank>=page->base&&rank-page->base<page->used;
}
typedef struct {
    const ml_browser_file *selected;
    uint32_t total;
    unsigned matched;
} ml_browser_validate_ctx;
static ml_browser_rc ml_browser_validate_visit(void *v,const ml_browser_file *item){
    ml_browser_validate_ctx *ctx=v;const ml_browser_file *selected=ctx->selected;
    if(ctx->total==UINT32_MAX)return ML_BROWSER_IO;
    ctx->total++;
    if((item->lba==selected->lba&&item->slot==selected->slot)){
        if(!ml_browser_same(item,selected)||ctx->matched++)return ML_BROWSER_CHANGED;
    }else if(!memcmp(item->alias,selected->alias,sizeof item->alias)||
             (item->first>=2u&&item->first==selected->first)){
        return ML_BROWSER_AMBIGUOUS;
    }
    return ML_BROWSER_OK;
}
/* Before opening any chosen package, rescan across ALL pages to ensure
 * its directory entry still matches and no competing FWSC shares its
 * alias or first cluster (including names outside the retained cache). */
static ml_browser_rc ml_browser_validate(sqfat_t *fat,uint32_t root,const ml_browser_file *selected,uint32_t total){
    ml_browser_validate_ctx ctx={selected,0,0};
    ml_browser_rc rc=ml_browser_walk(fat,root,ml_browser_validate_visit,&ctx);
    if(rc!=ML_BROWSER_OK)return rc;
    return ctx.matched==1u&&ctx.total==total?ML_BROWSER_OK:ML_BROWSER_CHANGED;
}
/* SELECT encoder 0: one detent is four transitions. Use the FM1
 * input HAL's quadrature direction (0x4182 clockwise), but discard
 * ambiguous two-state jumps rather than inventing motion. PLAY and
 * optional OCT-/OCT+ are release-gated and debounced at ~1 ms. */
typedef enum {ML_KEY_NONE,ML_KEY_NEXT,ML_KEY_PREV,ML_KEY_SELECT} ml_browser_event;
typedef struct {
    uint8_t raw,stable,samples,ready,enc_started,enc_prev;
    int8_t enc_sub;
} ml_browser_keys;
static ml_browser_event ml_browser_tick(ml_browser_keys *k,unsigned buttons,unsigned enc){
    unsigned d=buttons&7u;
    if(d!=k->raw){k->raw=(uint8_t)d;k->samples=1;}
    else if(k->samples<12u)k->samples++;
    ml_browser_event event=ML_KEY_NONE;
    if(!k->ready){
        if(!d&&k->samples==12u){k->ready=1;k->stable=0;}
        k->enc_started=0;return ML_KEY_NONE;
    }
    if(k->samples==12u&&k->stable!=k->raw){
        unsigned prev=k->stable;
        k->stable=k->raw;
        if(!k->stable){
            if(prev==1u)event=ML_KEY_SELECT;
            else if(prev==2u)event=ML_KEY_PREV;
            else if(prev==4u)event=ML_KEY_NEXT;
        }
    }
    /* Do not move the highlighted file while PLAY (or OCT) is held. */
    if(d||k->stable||event!=ML_KEY_NONE){k->enc_started=0;return event;}
    enc&=3u;
    if(!k->enc_started){k->enc_started=1;k->enc_prev=(uint8_t)enc;k->enc_sub=0;return ML_KEY_NONE;}
    if(enc==k->enc_prev)return ML_KEY_NONE;
    unsigned idx=((unsigned)k->enc_prev<<2)|enc;
    k->enc_prev=(uint8_t)enc;
    if((0x4182u>>idx)&1u)k->enc_sub++;
    else if((0x2814u>>idx)&1u)k->enc_sub--;
    else k->enc_sub=0;
    if(k->enc_sub>=4){k->enc_sub=0;return ML_KEY_NEXT;}
    if(k->enc_sub<=-4){k->enc_sub=0;return ML_KEY_PREV;}
    return ML_KEY_NONE;
}
/* Independent dialog input. A fresh all-keys-released interval is required.
 * PLAY confirms only as a complete, distinct press/release. OCT +/- goes
 * back, including a mixed PLAY/OCT gesture: never interpret a chord as a
 * destructive confirmation. Timeout wins even if PLAY is still held. */
#define ML_BROWSER_DIALOG_TIMEOUT_MS 120000u
typedef enum {ML_DIALOG_WAIT=0,ML_DIALOG_INSTALL,ML_DIALOG_BACK,ML_DIALOG_TIMEOUT} ml_browser_dialog_event;
typedef struct {ml_browser_keys keys;uint8_t gesture;} ml_browser_dialog_keys;
static ml_browser_dialog_event ml_browser_dialog_tick(ml_browser_dialog_keys *dialog,
                                                       unsigned buttons,uint32_t elapsed_ms,
                                                       int allow_install){
    if(elapsed_ms>=ML_BROWSER_DIALOG_TIMEOUT_MS)return ML_DIALOG_TIMEOUT;
    ml_browser_keys *k=&dialog->keys;
    unsigned d=buttons&7u,was_ready=k->ready,was_stable=k->stable;
    if(was_ready&&d)dialog->gesture|=(uint8_t)d;
    (void)ml_browser_tick(k,d,0);
    if(!was_ready){dialog->gesture=0;return ML_DIALOG_WAIT;}
    if(!d&&!k->stable&&k->samples==12u){
        unsigned gesture=dialog->gesture;dialog->gesture=0;
        if(was_stable){
            if(gesture&6u)return ML_DIALOG_BACK;
            if(gesture==1u&&allow_install)return ML_DIALOG_INSTALL;
        }
    }
    return ML_DIALOG_WAIT;
}
#define ML_BROWSER_ROWS 6u
/* Keep the selected row visible, moving the viewport only at an edge. */
static uint32_t ml_browser_top(uint32_t top,uint32_t selected){
    if(selected<top)return selected;
    if(selected-top>=ML_BROWSER_ROWS)return selected-ML_BROWSER_ROWS+1u;
    return top;
}
#endif

