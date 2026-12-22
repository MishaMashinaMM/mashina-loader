/* SPDX-License-Identifier: GPL-3.0-only */
#include "fwsc.h"
#include <stddef.h>
void *memset(void *,int,size_t);
void *memcpy(void *,const void *,size_t);
int memcmp(const void *,const void *,size_t);

static uint16_t le16(const uint8_t *p){return (uint16_t)(p[0]|(uint16_t)p[1]<<8);}
static uint32_t le32(const uint8_t *p){return (uint32_t)le16(p)|((uint32_t)le16(p+2)<<16);}
static uint16_t crc16(uint16_t crc,const uint8_t *p,uint32_t n){
    while(n--){
        crc^=(uint16_t)*p++<<8;
        for(unsigned k=0;k<8;k++)crc=(uint16_t)((crc<<1)^((crc&0x8000)?0x1021:0));
    }
    return crc;
}
static void enc(uint8_t *p,uint32_t n){
    uint16_t key=0xffff;
    while(n--){
        *p++^=(uint8_t)key;
        key=(uint16_t)((key<<1)^((key&0x8000)?0x1021:0));
    }
}
typedef struct {
    fwsc_read_at read;void *ctx;fwsc_work *w;uint32_t prefix,total;
} image;
static int physical(image *v,uint32_t at,uint8_t *p,uint32_t n){
    if(at>v->total||n>v->total-at)return -1;
    if(at<FWSC_PREFIX_CACHE){
        uint32_t k=FWSC_PREFIX_CACHE-at;if(k>n)k=n;
        memcpy(p,v->w->prefix+at,k);p+=k;at+=k;n-=k;
    }
    return n?v->read(v->ctx,at,p,n):0;
}
static int logical(image *v,uint32_t at,uint8_t *p,uint32_t n){
    const uint32_t end=v->prefix*47u, total=v->total-v->prefix;
    if(at>total||n>total-at)return -1;
    while(n&&at<end){
        uint32_t k=47u-at%47u;if(k>n)k=n;
        if(physical(v,at/47u*48u+at%47u,p,k))return -1;
        p+=k;at+=k;n-=k;
    }
    return n?physical(v,at+v->prefix,p,n):0;
}
static int same_name(const char *a,const char *b){
    for(unsigned i=0;i<17;i++){if(a[i]!=b[i])return 0;if(!a[i])return 1;}
    return 1;
}
static int name_is(const char a[17],const char *b,unsigned n){
    return !memcmp(a,b,n)&&a[n]==0;
}
fwsc_rc fwsc_inspect(fwsc_read_at read,void *ctx,uint32_t size,fwsc_work *w,fwsc_info *out){
    memset(out,0,sizeof *out);
    if(size<4096||size>FWSC_MAX_BYTES)return FWSC_SIZE;
    if(read(ctx,0,w->prefix,FWSC_PREFIX_CACHE))return FWSC_IO;
    uint32_t prefix=20;
    while(prefix<64&&w->prefix[prefix*48u+47]==0x7d)prefix++;
    if(prefix==64&&w->prefix[prefix*48u+47]==0x7d)return FWSC_PREFIX;
    unsigned idlen=0;int ended=0;
    for(unsigned i=0;i<prefix;i++){
        uint8_t mark=w->prefix[i*48u+47u];
        if(mark==0x7d){ended=1;continue;}
        if(ended||idlen>=32)return FWSC_PREFIX;
        uint8_t ch=(uint8_t)(mark-i-1u);
        if(ch<32||ch>126)return FWSC_PREFIX;
        out->identity[idlen++]=(char)ch;
    }
    if(!ended||!idlen)return FWSC_PREFIX;
    if(idlen<6||memcmp(out->identity,"FM-1_",5))return FWSC_MODEL;
    for(unsigned i=5;i<idlen;i++)if(out->identity[i]<'0'||out->identity[i]>'9')return FWSC_MODEL;
    out->prefix=prefix;out->logical_size=size-prefix;
    image v={read,ctx,w,prefix,size};
    uint8_t head[64],record[80];
    if(logical(&v,0,head,64))return FWSC_IO;
    enc(head,64);
    if(crc16(0,head+2,62)!=le16(head)||le32(head+4)!=out->logical_size||
       memcmp(head+16,"AC791N",6))return FWSC_HEADER;
    uint32_t count=le16(head+8);
    if(!count||count>FWSC_MAX_MEMBERS||64u+80u*count>out->logical_size)return FWSC_DIRECTORY;
    out->count=count;out->flash_index=FWSC_MAX_MEMBERS;
    uint16_t listcrc=0;
    /* Bounds and name validation before reading any member. */
    for(uint32_t i=0;i<count;i++){
        if(logical(&v,64u+80u*i,record,80))return FWSC_IO;
        listcrc=crc16(listcrc,record,80);
        enc(record,80);
        fwsc_member *m=&out->members[i];
        m->type=le16(record);m->crc=le16(record+4);
        m->offset=le32(record+8);m->size=le32(record+12);
        if(!m->size||m->offset<64u+80u*count||m->offset>out->logical_size||
           m->size>out->logical_size-m->offset)return FWSC_MEMBER;
        for(unsigned j=0;j<16&&record[64+j];j++){
            uint8_t ch=record[64+j];
            if(ch<32||ch>126||ch=='/'||ch=='\\')return FWSC_MEMBER;
            m->name[j]=(char)ch;
        }
        if(!m->name[0])return FWSC_MEMBER;
        for(uint32_t j=0;j<i;j++){
            fwsc_member *a=&out->members[j];
            if(same_name(a->name,m->name)||
               (m->offset<a->offset+a->size&&a->offset<m->offset+m->size))return FWSC_MEMBER;
        }
        if(m->type==0||name_is(m->name,"flash.bin",9)){
            if(m->type!=0||!name_is(m->name,"flash.bin",9)||out->flash_index!=FWSC_MAX_MEMBERS)return FWSC_MEMBER;
            out->flash_index=i;
        }
    }
    if(listcrc!=le16(head+2))return FWSC_DIRECTORY;
    if(out->flash_index==FWSC_MAX_MEMBERS)return FWSC_NO_FLASH;
    /* Visit members in ascending physical order for the embedded sequential
     * reader. For non-flash members raw CRC is diagnostic only (unknown encoding
     * conventions); never interpret mismatch as proof of corruption or accept it
     * as installation compatibility. */
    uint32_t visited=0,last_end=0;
    for(uint32_t k=0;k<count;k++){
        uint32_t pick=count;
        for(uint32_t i=0;i<count;i++)if(!(visited&(1u<<i))&&
            (pick==count||out->members[i].offset<out->members[pick].offset))pick=i;
        if(pick==count)return FWSC_MEMBER;
        visited|=1u<<pick;
        fwsc_member *m=&out->members[pick];
        uint16_t sum=0;int fh_ok=0;
        for(uint32_t pos=0;pos<m->size;){
            uint32_t n=m->size-pos;if(n>sizeof w->block)n=sizeof w->block;
            if(logical(&v,m->offset+pos,w->block,n))return FWSC_IO;
            sum=crc16(sum,w->block,n);
            if(pick==out->flash_index&&!pos&&n>=32){
                uint8_t fh[32];memcpy(fh,w->block,32);enc(fh,32);
                fh_ok=crc16(0,fh+2,30)==le16(fh);
            }
            pos+=n;
        }
        last_end=m->offset+m->size;
        m->raw_crc=sum;
        if(pick==out->flash_index){
            if(sum!=m->crc)return FWSC_FLASH_CRC;
            if(!fh_ok)return FWSC_FLASH_HEADER;
        }else if(sum!=m->crc)out->raw_crc_mismatches++;
    }
    /* Force the underlying forward file reader to reach the final byte,
     * including any padding. Caller can then check final FAT end-of-chain. */
    uint8_t tail;
    if(last_end<out->logical_size&&logical(&v,out->logical_size-1,&tail,1))return FWSC_IO;
    return FWSC_OK;
}
const char *fwsc_error(fwsc_rc rc){
    switch(rc){
    case FWSC_OK:return "OUTER PACKAGE OK";
    case FWSC_IO:return "USB READ ERROR";
    case FWSC_SIZE:return "PACKAGE SIZE UNSUPPORTED";
    case FWSC_PREFIX:return "BAD IDENTITY PREFIX";
    case FWSC_MODEL:return "NOT AN FM-1 PACKAGE";
    case FWSC_HEADER:return "BAD UFW HEADER";
    case FWSC_DIRECTORY:return "BAD UFW DIRECTORY";
    case FWSC_MEMBER:return "BAD MEMBER RANGE OR NAME";
    case FWSC_NO_FLASH:return "NO FLASH.BIN";
    case FWSC_FLASH_CRC:return "FLASH.BIN CRC FAILED";
    case FWSC_FLASH_HEADER:return "BAD INNER FLASH HEADER";
    default:return "UNKNOWN READ ERROR";
    }
}
