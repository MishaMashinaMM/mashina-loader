/* SPDX-License-Identifier: GPL-3.0-only */
/* Standard FWSC policy: use declared package bytes, never erase guessed
 * firmware-specific storage. Type 101 address field and resource containment
 * semantics follow the documented UFW format and m-flasher v0.13.0.
 * No embedded updater is run; unknown/unaddressed resources are refused. */
#include "standard.h"
#include <stddef.h>
void *memset(void *,int,size_t);
int memcmp(const void *,const void *,size_t);
static uint16_t crc16(uint16_t c,const uint8_t *b,uint32_t n){
    while(n--){c^=(uint16_t)*b++<<8;for(unsigned i=0;i<8;i++)c=(uint16_t)((c<<1)^((c&0x8000u)?0x1021u:0));}
    return c;
}
static uint32_t crc32(uint32_t c,const uint8_t *b,uint32_t n){
    while(n--){c^=*b++;for(unsigned i=0;i<8;i++)c=(c>>1)^((c&1u)?0xedb88320u:0);}
    return c;
}
static int mark(ml_standard_plan *p,uint32_t member,uint32_t base,uint32_t size,uint32_t src){
    if(base<ML_STD_FIRST||base>=ML_STD_LIMIT||!size||size>ML_STD_LIMIT-base||
       (base&(ML_STD_SECTOR-1u))||(size&(ML_STD_SECTOR-1u)))return -1;
    for(uint32_t a=base;a<base+size;a+=ML_STD_SECTOR){
        unsigned i=a/ML_STD_SECTOR;
        if(ml_standard_mask_has(p->mask,a))return -1;
        p->mask[i>>3]|=(uint8_t)(1u<<(i&7u));p->member[i]=(uint8_t)member;p->offset[i]=src+a-base;
    }
    return 0;
}
static int resource_ok(const fwsc_app_info *app,uint32_t base,uint32_t size){
    if(base<app->prct_end||base>=ML_STD_LIMIT||!size||size>ML_STD_LIMIT-base||
       (base&(ML_STD_SECTOR-1u))||(size&(ML_STD_SECTOR-1u)))return 0;
    for(unsigned i=0;i<app->region_count;i++){
        uint32_t a=app->regions[i].offset,n=app->regions[i].size;
        if(a<app->prct_end||a>=ML_STD_LIMIT||n>ML_STD_LIMIT-a)continue;
        /* Never write a resource into a radio identity/automatic BTIF range. */
        if(!memcmp(app->regions[i].name,"BTIF",5))continue;
        if(base>=a&&base-a<=n&&size<=n-(base-a))return 1;
    }
    return 0;
}
int ml_standard_plan_valid(const ml_standard_plan *p){
    if(!p->prepared||!ml_standard_mask_valid(p->mask)||p->app_end<=ML_STD_FIRST||
       p->app_end>ML_STD_LIMIT||(p->app_end&(ML_STD_SECTOR-1u)))return 0;
    uint32_t app=0,res=0;
    for(uint32_t a=0;a<ML_STD_SECTORS*ML_STD_SECTOR;a+=ML_STD_SECTOR){
        unsigned i=a/ML_STD_SECTOR;int has=ml_standard_mask_has(p->mask,a);
        if(has!=(p->member[i]!=ML_STD_NONE))return 0;
        if(a>=ML_STD_FIRST&&a<p->app_end){if(!has)return 0;app++;}
        else if(has)res++;
    }
    return app==p->app_sectors&&res==p->resource_sectors;
}
fwsc_rc ml_standard_prepare(fwsc_read_at read,void *ctx,uint32_t size,fwsc_work *w,
                            const fwsc_info *info,const fwsc_app_info *app,ml_standard_plan *p){
    memset(p,0,sizeof *p);memset(p->member,ML_STD_NONE,sizeof p->member);
    if(size<4096u||size>FWSC_MAX_BYTES||info->prefix<20u||info->prefix>64u||
       info->logical_size!=size-info->prefix||info->count>FWSC_MAX_MEMBERS||
       info->flash_index>=info->count||app->base!=ML_STD_FIRST||app->region_count>8||
       app->prct_end<=ML_STD_FIRST||app->prct_end>ML_STD_LIMIT||
       (app->prct_end&(ML_STD_SECTOR-1u)))return FWSC_APP_LAYOUT;
    const fwsc_member *image=&info->members[info->flash_index];
    if(image->size!=app->prct_end||image->type!=0||memcmp(image->name,"flash.bin",10))
        return FWSC_APP_LAYOUT;
    p->app_end=image->size;p->app_sectors=(image->size-ML_STD_FIRST)/ML_STD_SECTOR;
    if(mark(p,info->flash_index,ML_STD_FIRST,image->size-ML_STD_FIRST,ML_STD_FIRST))return FWSC_APP_LAYOUT;
    for(unsigned i=0;i<info->count;i++){
        if(i==info->flash_index)continue;
        const fwsc_member *m=&info->members[i];
        if(m->type==100&&!memcmp(m->name,"ota.bin",8))continue; /* never execute */
        if(m->type!=101)return FWSC_STANDARD_MEMBER;
        if(!resource_ok(app,m->target,m->size)||mark(p,i,m->target,m->size,0))return FWSC_STANDARD_RESOURCE;
        p->resource_sectors+=m->size/ML_STD_SECTOR;
    }
    /* Re-read entire flash and each addressed resource, corroborating the
     * outer member CRCs and sealing a raw-sector fingerprint for the writer. */
    for(unsigned i=0;i<info->count;i++){
        const fwsc_member *m=&info->members[i];
        if(i!=info->flash_index&&m->type!=101)continue;
        uint16_t full=0;
        for(uint32_t off=0;off<m->size;off+=ML_STD_SECTOR){
            uint32_t sum=0xffffffffu;
            for(uint32_t z=0;z<ML_STD_SECTOR;z+=sizeof w->block){
                fwsc_rc rc=fwsc_read_member(read,ctx,size,w,info,i,off+z,w->block,sizeof w->block);
                if(rc)return rc;
                full=crc16(full,w->block,sizeof w->block);sum=crc32(sum,w->block,sizeof w->block);
            }
            if(i==info->flash_index&&off<ML_STD_FIRST)continue;
            uint32_t a=i==info->flash_index?off:m->target+off;
            unsigned si=a/ML_STD_SECTOR;
            if(!ml_standard_mask_has(p->mask,a)||p->member[si]!=i||p->offset[si]!=off)return FWSC_STANDARD_RESOURCE;
            p->crc[si]=~sum;
        }
        if(full!=m->crc)return i==info->flash_index?FWSC_FLASH_CRC:FWSC_STANDARD_RESOURCE_CRC;
    }
    uint8_t tail;if(read(ctx,size-1,&tail,1))return FWSC_IO;
    p->key=app->package_key;p->prepared=1;
    if(!ml_standard_plan_valid(p)){p->prepared=0;return FWSC_APP_LAYOUT;}
    return FWSC_OK;
}
fwsc_rc ml_standard_compare(fwsc_read_at read,void *ctx,fwsc_work *w,
                            const fwsc_device_info *dev,ml_standard_plan *p){
    p->compared=0;p->changed=p->matching=0;
    if(!ml_standard_plan_valid(p))return FWSC_PLAN_NOT_PREPARED;
    if(dev->capacity!=ML_STD_SECTORS*ML_STD_SECTOR||dev->app_base!=ML_STD_FIRST||
       dev->effective_key!=p->key||dev->config_key!=p->key)return FWSC_DEVICE_KEY;
    uint32_t changed=0,matching=0;
    for(uint32_t a=ML_STD_FIRST;a<ML_STD_LIMIT;a+=ML_STD_SECTOR){
        if(!ml_standard_mask_has(p->mask,a))continue;
        uint32_t sum=0xffffffffu;
        for(uint32_t z=0;z<ML_STD_SECTOR;z+=sizeof w->block){
            if(read(ctx,a+z,w->block,sizeof w->block))return FWSC_DEVICE_IO;
            sum=crc32(sum,w->block,sizeof w->block);
        }
        if(~sum==p->crc[a/ML_STD_SECTOR])matching++;else changed++;
    }
    p->changed=changed;p->matching=matching;p->compared=1;
    return FWSC_OK;
}
fwsc_rc ml_standard_sector(fwsc_read_at read,void *ctx,uint32_t size,fwsc_work *w,
                           const fwsc_info *info,const ml_standard_plan *p,uint32_t a,uint8_t *out){
    if(!p->prepared||!p->compared||!ml_standard_mask_has(p->mask,a))return FWSC_PLAN_NOT_PREPARED;
    unsigned i=a/ML_STD_SECTOR;
    fwsc_rc rc=fwsc_read_member(read,ctx,size,w,info,p->member[i],p->offset[i],out,ML_STD_SECTOR);
    if(rc)return rc;
    return ~crc32(0xffffffffu,out,ML_STD_SECTOR)==p->crc[i]?FWSC_OK:FWSC_FLASH_CRC;
}
