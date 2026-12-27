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
static void enc_key(uint8_t *p,uint32_t n,uint16_t key){
    while(n--){
        *p++^=(uint8_t)key;
        key=(uint16_t)((key<<1)^((key&0x8000)?0x1021:0));
    }
}
static void enc(uint8_t *p,uint32_t n){enc_key(p,n,0xffff);}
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
#ifdef ML_STANDARD_INSTALL
    /* Header size gives the exact marker count, even when the first raw
     * byte after the prefix happens to equal 0x7D. No heuristic lookahead. */
    uint8_t first_head[64];memcpy(first_head,w->prefix,47);
    memcpy(first_head+47,w->prefix+48,17);enc(first_head,64);
    if(crc16(0,first_head+2,62)!=le16(first_head))return FWSC_HEADER;
    uint32_t logical_size=le32(first_head+4);
    if(logical_size>size)return FWSC_SIZE;
    uint32_t prefix=size-logical_size;
    if(prefix<20||prefix>64||prefix*48u>size)return FWSC_PREFIX;
#else
    uint32_t prefix=20;
    while(prefix<64&&w->prefix[prefix*48u+47]==0x7d)prefix++;
    if(prefix==64&&w->prefix[prefix*48u+47]==0x7d)return FWSC_PREFIX;
#endif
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
    unsigned model_len=5;
#ifdef ML_STANDARD_INSTALL
    if(idlen>7&&!memcmp(out->identity,"MiniFM_",7))model_len=7;
    else
#endif
    if(idlen<6||memcmp(out->identity,"FM-1_",5))return FWSC_MODEL;
    for(unsigned i=model_len;i<idlen;i++)if(out->identity[i]<'0'||out->identity[i]>'9')return FWSC_MODEL;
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
        m->offset=le32(record+8);m->size=le32(record+12);m->target=le32(record+0x14);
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
/* Deep inspection of the initial known single-bank FM1 format.
 * The source is the package, not the device's SPI flash. The data CRCs
 * below cover the decrypted files; CRCs are not authenticity checks.
 */
typedef struct {
    uint32_t offset,size;
    uint16_t crc,index;
    uint8_t attr;
    char name[17];
} jl_record;
static int jl_decode(const uint8_t p[32],jl_record *r){
    if(crc16(0,p+2,30)!=le16(p))return -1;
    memset(r,0,sizeof *r);
    r->crc=le16(p+2);r->offset=le32(p+4);r->size=le32(p+8);
    r->attr=p[12];r->index=le16(p+14);
    for(unsigned i=0;i<16&&p[16+i];i++){
        if(p[16+i]<32||p[16+i]>126)return -1;
        r->name[i]=(char)p[16+i];
    }
    return !r->name[0];
}
#define FM_BOOT_END 0x4000u
#define FM_RESERVE 0xff000u
#define FM_CAPACITY 0x100000u
#define XIP_BASE 0x02000000u
static int within(uint32_t off,uint32_t n,uint32_t end){
    return off<=end&&n<=end-off;
}
static int intersects(const jl_record *a,const jl_record *b){
    return a->offset<b->offset+b->size&&b->offset<a->offset+a->size;
}
static int rname(const jl_record *r,const char *s,unsigned n){return name_is(r->name,s,n);}
static int flash_read(image *v,const fwsc_member *m,uint32_t at,uint8_t *dst,uint32_t n){
    return !within(at,n,m->size)||logical(v,m->offset+at,dst,n);
}
/* Caller reads aligned blocks or aligned-start final partial block. */
fwsc_rc fwsc_read_member(fwsc_read_at read,void *ctx,uint32_t size,fwsc_work *w,
                          const fwsc_info *info,uint32_t member,uint32_t offset,uint8_t *out,uint32_t n){
    if(size<4096u||size>FWSC_MAX_BYTES||info->prefix<20u||info->prefix>64u||
       info->logical_size!=size-info->prefix||info->count>FWSC_MAX_MEMBERS||member>=info->count)
        return FWSC_MEMBER;
    const fwsc_member *m=&info->members[member];
    if(!within(m->offset,m->size,info->logical_size)||!within(offset,n,m->size))return FWSC_MEMBER;
    image v={read,ctx,w,info->prefix,size};
    return logical(&v,m->offset+offset,out,n)?FWSC_IO:FWSC_OK;
}
static int plain_read(image *v,const fwsc_member *m,uint16_t key,uint32_t off,uint8_t *dst,uint32_t n){
    if((off&31)||m->size<FM_BOOT_END||
       !within(off,n,m->size-FM_BOOT_END)||flash_read(v,m,FM_BOOT_END+off,dst,n))return -1;
    for(uint32_t p=0;p<n;p+=32){
        uint32_t z=n-p;if(z>32)z=32;
        enc_key(dst+p,z,(uint16_t)(key^((off+p)>>2)));
    }
    return 0;
}
static uint16_t decode_key(const uint8_t b[32]){
    uint8_t sum=0;for(unsigned i=0;i<16;i++)sum=(uint8_t)(sum+b[i]);
    if(sum>=0xe0)sum=0xaa;else if(sum<=0x10)sum=0x55;
    uint16_t k=0;for(unsigned i=0;i<16;i++)if((uint8_t)(b[16+i]^b[15-i])<sum)k|=(uint16_t)(1u<<i);
    return k;
}
fwsc_rc fwsc_inspect_app(fwsc_read_at read,void *ctx,uint32_t size,fwsc_work *w,
                         const fwsc_info *info,fwsc_app_info *out){
    memset(out,0,sizeof *out);
    if(size<4096||size>FWSC_MAX_BYTES||info->prefix<20||info->prefix>64||
       info->logical_size!=size-info->prefix||info->count>FWSC_MAX_MEMBERS||
       info->flash_index>=info->count)return FWSC_APP_LAYOUT;
    const fwsc_member *m=&info->members[info->flash_index];
    if(!within(m->offset,m->size,info->logical_size)||
       m->size<=FM_BOOT_END||m->size>FM_RESERVE||(m->size&4095))return FWSC_APP_LAYOUT;
    image v={read,ctx,w,info->prefix,size};
    uint8_t h[32],key_blob[34];
    if(flash_read(&v,m,0,h,32))return FWSC_IO;
    enc(h,32);
    if(crc16(0,h+2,30)!=le16(h))return FWSC_FLASH_HEADER;
    // Initial profile: 1 MiB flash, 4 KiB sectors, final unit-specific reserve.
    if(le32(h+8)!=FM_RESERVE||h[12]!=0x10||h[13]!=16)return FWSC_APP_LAYOUT;
    jl_record boot={0},isd={0},dir={0},reserve={0};
    uint8_t seen=0;
    // Known FM1 top-level table occupies four records before boot data.
    for(unsigned i=0;i<4;i++){
        jl_record r;
        if(flash_read(&v,m,32u+32u*i,h,32))return FWSC_IO;
        enc(h,32);if(jl_decode(h,&r))return FWSC_APP_DIRECTORY;
        uint8_t bit=0;
        if(rname(&r,"uboot.boot",10)){bit=1;boot=r;}
        else if(rname(&r,"isd_config.ini",14)){bit=2;isd=r;}
        else if(rname(&r,"app_dir_head",12)){bit=4;dir=r;}
        else if(rname(&r,"key_mac",7)){bit=8;reserve=r;}
        else return FWSC_APP_LAYOUT;
        if(seen&bit)return FWSC_APP_DIRECTORY;
        seen|=bit;
    }
    if(seen!=15||boot.attr!=0||boot.offset!=0xa0||!boot.size||
       !within(boot.offset,boot.size,FM_BOOT_END)||
       isd.attr!=2||isd.offset<0xa0||isd.size<34||isd.size>4096||
       !within(isd.offset,isd.size,FM_BOOT_END)||intersects(&boot,&isd)||
       dir.attr!=0x81||dir.offset!=FM_BOOT_END||(dir.size!=0&&dir.size!=0xffffffffu)||
       reserve.attr!=0x12||reserve.offset!=FM_RESERVE||reserve.size!=4096)
        return FWSC_APP_LAYOUT;
    if(flash_read(&v,m,isd.offset,key_blob,sizeof key_blob))return FWSC_IO;
    if(crc16(0,key_blob,32)!=le16(key_blob+32))return FWSC_KEY;
    uint16_t key=decode_key(key_blob),isd_crc=0;
    // Read the complete plain configuration blob, not just its key prefix.
    for(uint32_t off=0;off<isd.size;){
        uint32_t n=isd.size-off;if(n>sizeof w->block)n=sizeof w->block;
        if(flash_read(&v,m,isd.offset+off,w->block,n))return FWSC_IO;
        isd_crc=crc16(isd_crc,w->block,n);off+=n;
    }
    if(isd_crc!=isd.crc)return FWSC_KEY;
    out->package_key=key;out->base=FM_BOOT_END;
    if(plain_read(&v,m,key,0,h,32))return FWSC_IO;
    jl_record area;
    if(jl_decode(h,&area)||area.attr!=0x83||!rname(&area,"app_area_head",13))return FWSC_APP_DIRECTORY;
    if(area.size<0x120||!within(FM_BOOT_END,area.size,m->size)||area.offset<XIP_BASE)
        return FWSC_APP_LAYOUT;
    out->entry=area.offset;out->area_size=area.size;
    jl_record files[8],regions[8];
    unsigned nf=0,nr=0,children=0,app_idx=8,cfg_idx=8;
    int end_seen=0,prct=-1,vm=-1,btif=-1,usr=-1;
    for(unsigned i=1;i<=8;i++){
        jl_record r;
        if(plain_read(&v,m,key,i*32u,h,32))return FWSC_IO;
        if(jl_decode(h,&r))return FWSC_APP_DIRECTORY;
        children=i;
        if(r.attr==0x82){
            if(!r.size||!within(r.offset,r.size,area.size))return FWSC_APP_LAYOUT;
            for(unsigned j=0;j<nf;j++)if(same_name(files[j].name,r.name)||intersects(&files[j],&r))return FWSC_APP_LAYOUT;
            if(rname(&r,"app.bin",7))app_idx=nf;
            if(rname(&r,"cfg_tool.bin",12))cfg_idx=nf;
            files[nf++]=r;
        }else if(r.attr==0x12||r.attr==0x92){
            if(!r.size||!within(r.offset,r.size,FM_RESERVE)||(r.offset&4095)||(r.size&4095))return FWSC_APP_LAYOUT;
            for(unsigned j=0;j<nr;j++)if(same_name(regions[j].name,r.name)||intersects(&regions[j],&r))return FWSC_APP_LAYOUT;
            if(rname(&r,"PRCT",4)){prct=(int)nr;if(r.offset||r.size!=m->size)return FWSC_APP_LAYOUT;}
            else{
                if(r.offset<m->size)return FWSC_APP_LAYOUT;
                if(rname(&r,"VM",2))vm=(int)nr;
                else if(rname(&r,"BTIF",4))btif=(int)nr;
                else if(rname(&r,"USR",3))usr=(int)nr;
            }
            regions[nr++]=r;
        }else return FWSC_APP_LAYOUT;
        if(r.index){end_seen=1;break;}
    }
#ifdef ML_STANDARD_INSTALL
    /* FM-1 016, for example, declares SEQ64 instead of USR. No firmware
     * family or region naming convention beyond the protected PRCT range. */
    (void)vm;(void)btif;(void)usr;
    if(!end_seen||app_idx>=nf||cfg_idx>=nf||prct<0)return FWSC_APP_LAYOUT;
#else
    if(!end_seen||app_idx>=nf||cfg_idx>=nf||prct<0||vm<0||btif<0||usr<0)return FWSC_APP_LAYOUT;
#endif
    uint32_t directory_end=(children+1u)*32u;
    for(unsigned i=0;i<nf;i++)if(files[i].offset<directory_end)return FWSC_APP_LAYOUT;
    uint32_t pc=area.offset-XIP_BASE,ap=files[app_idx].offset;
    if(pc<ap||pc-ap>=files[app_idx].size)return FWSC_APP_LAYOUT;
    out->app_size=files[app_idx].size;out->cfg_size=files[cfg_idx].size;
    out->file_count=(uint8_t)nf;out->region_count=(uint8_t)nr;out->prct_end=regions[prct].size;
    for(unsigned i=0;i<nr;i++){
        out->regions[i].offset=regions[i].offset;out->regions[i].size=regions[i].size;
        memcpy(out->regions[i].name,regions[i].name,sizeof out->regions[i].name);
    }
    // Optional informational MASHINA layout tag in padding (not authentication).
    if(directory_end<=0xe0&&area.size>=0x100){
        int free_tag=1;for(unsigned i=0;i<nf;i++)if(files[i].offset<0x100&&files[i].offset+files[i].size>0xe0)free_tag=0;
        if(free_tag){
            if(plain_read(&v,m,key,0xe0,h,32))return FWSC_IO;
            if(!memcmp(h,"MASHINA-",8)){
                for(unsigned i=0;i<32&&h[i]>=32&&h[i]<=126;i++)out->layout_tag[i]=(char)h[i];
            }
        }
    }
    // One sequential decrypted pass over all area bytes. File CRC continuations
    // use only each file's intersection with the current block, including
    // unaligned files and final partial blocks. The area CRC is diagnostic only.
    uint16_t sums[8]={0},area_sum=0;
    for(uint32_t off=32;off<area.size;){
        uint32_t n=area.size-off;if(n>sizeof w->block)n=sizeof w->block;
        if(plain_read(&v,m,key,off,w->block,n))return FWSC_IO;
        area_sum=crc16(area_sum,w->block,n);
        for(unsigned i=0;i<nf;i++){
            uint32_t first=off>files[i].offset?off:files[i].offset;
            uint32_t fend=files[i].offset+files[i].size,last=off+n<fend?off+n:fend;
            if(first<last)sums[i]=crc16(sums[i],w->block+(first-off),last-first);
        }
        off+=n;
    }
    for(unsigned i=0;i<nf;i++)if(sums[i]!=files[i].crc)return FWSC_APP_CRC;
    out->area_crc_match=(uint8_t)(area_sum==area.crc);
    // Restore the forward FAT reader to EOF for the caller's chain check.
    uint8_t tail;
    if(logical(&v,info->logical_size-1,&tail,1))return FWSC_IO;
    return FWSC_OK;
}

/* Device compatibility check, factored from the package parser. No MMIO or
 * flash write operation is exposed to this function. */
fwsc_rc fwsc_check_device(fwsc_read_at read,void *ctx,uint32_t cap,uint16_t efuse,
                          const fwsc_app_info *pkg,uint32_t flash_size,fwsc_device_info *out){
    memset(out,0,sizeof *out);out->capacity=cap;out->efuse_key=efuse;
    if(cap!=FM_CAPACITY||pkg->base!=FM_BOOT_END||flash_size<=FM_BOOT_END||
       flash_size>FM_RESERVE||(flash_size&4095)||pkg->prct_end!=flash_size)
        return FWSC_DEVICE_GEOMETRY;
    uint8_t b[512];uint16_t key=efuse;
    if(efuse==0xffff){
        if(read(ctx,cap-256u,b,10))return FWSC_DEVICE_IO;
        uint16_t sum=crc16(0,b,8);
        int nonzero=0;for(unsigned i=0;i<8;i++)if(b[i])nonzero=1;
        if(!nonzero||sum!=le16(b+8))return FWSC_DEVICE_KEY;
        key=le16(b+5);out->used_fallback=1;
        if(key==0xffff)return FWSC_DEVICE_KEY;
    }
    out->effective_key=key;
    if(key!=pkg->package_key)return FWSC_DEVICE_KEY;
    if(read(ctx,0,b,32))return FWSC_DEVICE_IO;
    enc(b,32);
    if(crc16(0,b+2,30)!=le16(b)||le32(b+8)!=FM_RESERVE||b[12]!=0x10||b[13]!=16)
        return FWSC_DEVICE_LAYOUT;
    jl_record boot={0},isd={0},dir={0},reserve={0};uint8_t seen=0;
    for(unsigned i=0;i<4;i++){
        jl_record r;uint8_t bit=0;
        if(read(ctx,32u+32u*i,b,32))return FWSC_DEVICE_IO;
        enc(b,32);if(jl_decode(b,&r))return FWSC_DEVICE_LAYOUT;
        if(rname(&r,"uboot.boot",10)){boot=r;bit=1;}
        else if(rname(&r,"isd_config.ini",14)){isd=r;bit=2;}
        else if(rname(&r,"app_dir_head",12)){dir=r;bit=4;}
        else if(rname(&r,"key_mac",7)){reserve=r;bit=8;}
        else return FWSC_DEVICE_LAYOUT;
        if(seen&bit)return FWSC_DEVICE_LAYOUT;
        seen|=bit;
    }
    if(seen!=15||boot.attr!=0||boot.offset!=0xa0||!boot.size||
       !within(boot.offset,boot.size,FM_BOOT_END)||
       isd.attr!=2||isd.offset<0xa0||isd.size<34||isd.size>4096||
       !within(isd.offset,isd.size,FM_BOOT_END)||intersects(&boot,&isd)||
       dir.attr!=0x81||dir.offset!=pkg->base||(dir.size!=0&&dir.size!=0xffffffffu)||
       reserve.attr!=0x12||reserve.offset!=FM_RESERVE||reserve.size!=4096)
        return FWSC_DEVICE_LAYOUT;
    if(read(ctx,isd.offset,b,34))return FWSC_DEVICE_IO;
    if(crc16(0,b,32)!=le16(b+32))return FWSC_DEVICE_KEY;
    out->config_key=decode_key(b);
    if(out->config_key!=key)return FWSC_DEVICE_KEY;
    uint16_t sum=0;
    for(uint32_t p=0;p<isd.size;){
        uint32_t n=isd.size-p;if(n>sizeof b)n=sizeof b;
        if(read(ctx,isd.offset+p,b,n))return FWSC_DEVICE_IO;
        sum=crc16(sum,b,n);p+=n;
    }
    if(sum!=isd.crc)return FWSC_DEVICE_KEY;
#ifndef ML_STANDARD_INSTALL
    // Independently corroborate the effective key against the CURRENT app's
    // first two encrypted records. This is not a full current-app CRC pass.
    if(read(ctx,dir.offset,b,64))return FWSC_DEVICE_IO;
    enc_key(b,32,key);enc_key(b+32,32,(uint16_t)(key^8u));
    jl_record area,app;
    if(jl_decode(b,&area)||area.attr!=0x83||!rname(&area,"app_area_head",13)||
       area.size<0x120||!within(dir.offset,area.size,FM_RESERVE)||
       jl_decode(b+32,&app)||app.attr!=0x82||!rname(&app,"app.bin",7)||
       app.offset<0x120||!app.size||!within(app.offset,app.size,area.size)||
       area.offset<XIP_BASE||area.offset-XIP_BASE<app.offset||
       area.offset-XIP_BASE-app.offset>=app.size)
        return FWSC_DEVICE_LAYOUT;
#endif
    /* Standard install must also work with an empty or corrupt application.
     * The immutable boot/key record and incoming decrypted file CRCs were
     * already checked independently. JEDEC/geometry gate remains in driver. */
    out->app_base=dir.offset;
    return FWSC_OK;
}

/* Independent of any SPI writer. Raw-sector CRC32 fingerprints provide
 * diagnostics only (collisions possible); future installs must validate the
 * actual input bytes and read back programmed bytes, not trust this plan.
 * Profile derived from mashina-hybrid firmware/loader/ldr_core.c
 * at 298ed5f6ebe5749d0d563409851d89b84bd987e1. */
#ifndef ML_SUM1_TRANSITION
static const uint8_t hybrid_tag[32]="MASHINA-HYBRID-CLEAN-0001";
#define source_tag hybrid_tag
#else
static const uint8_t source_tag[32]="MASHINA-FM1-LIB96-MPS2-ABI-0001";
/* The audited BSP packer leaves the directory padding as erased plaintext. */
static const uint8_t target_tag[32]={0};
#endif
/* P5a target tag and reset policy from mashina-fm1-fw v1.1
 * firmware/loader/ldr_core.c, ldr_layout_transition(). */
#ifdef ML_MASHINA_TRANSITION
static const uint8_t target_tag[32]="MASHINA-FM1-LIB96-MPS2-ABI-0001";
#elif !defined(ML_SUM1_TRANSITION)
#define target_tag hybrid_tag
#endif
static uint32_t plan_crc32(uint32_t crc,const uint8_t *b,uint32_t n){
    while(n--){
        crc^=*b++;
        for(unsigned k=0;k<8;k++)crc=(crc>>1)^((crc&1u)?0xedb88320u:0u);
    }
    return crc;
}
fwsc_rc fwsc_prepare_plan(fwsc_read_at read,void *ctx,uint32_t size,fwsc_work *w,
                          const fwsc_info *info,const fwsc_app_info *app,fwsc_plan *p){
    memset(p,0,sizeof *p);
    if(size<4096u||size>FWSC_MAX_BYTES||info->prefix<20u||info->prefix>64u||
       info->logical_size!=size-info->prefix||info->count>FWSC_MAX_MEMBERS||
       info->flash_index>=info->count||app->base!=FWSC_PLAN_FIRST||
       app->prct_end!=FWSC_PLAN_END||memcmp(app->layout_tag,target_tag,32))
        return FWSC_PLAN_PROFILE;
#ifdef ML_SUM1_TRANSITION
    if(memcmp(info->identity,"FM-1_8915",10)||info->count!=2)return FWSC_PLAN_PROFILE;
#elif defined(ML_MASHINA_TRANSITION)
    /* This first physical cross-family test is specifically for v1.1. */
    if(memcmp(info->identity,"FM-1_924",9))return FWSC_PLAN_PROFILE;
#endif
    const fwsc_member *m=&info->members[info->flash_index];
    if(m->size!=FWSC_PLAN_END||!within(m->offset,m->size,info->logical_size))
        return FWSC_PLAN_PROFILE;
    image v={read,ctx,w,info->prefix,size};
    uint16_t full=0;
    for(uint32_t sector=0;sector<m->size;sector+=FWSC_PLAN_SECTOR){
        uint32_t sum=0xffffffffu;
        for(uint32_t off=0;off<FWSC_PLAN_SECTOR;off+=sizeof w->block){
            if(flash_read(&v,m,sector+off,w->block,sizeof w->block))return FWSC_IO;
            full=crc16(full,w->block,sizeof w->block);
            sum=plan_crc32(sum,w->block,sizeof w->block);
            if(sector==FWSC_PLAN_FIRST&&!off){
                uint8_t tag[32];memcpy(tag,w->block+0xe0,32);
                enc_key(tag,32,(uint16_t)(app->package_key^(0xe0u>>2)));
#ifdef ML_SUM1_TRANSITION
                for(unsigned i=0;i<sizeof tag;i++)if(tag[i]!=0xff)return FWSC_PLAN_PROFILE;
#else
                if(memcmp(tag,target_tag,32))return FWSC_PLAN_PROFILE;
#endif
            }
        }
        if(sector>=FWSC_PLAN_FIRST)p->expected[(sector-FWSC_PLAN_FIRST)/FWSC_PLAN_SECTOR]=~sum;
    }
    if(full!=m->crc)return FWSC_FLASH_CRC;
    uint8_t tail;
    if(logical(&v,info->logical_size-1,&tail,1))return FWSC_IO;
    p->key=app->package_key;p->prepared=1;
    return FWSC_OK;
}
fwsc_rc fwsc_compare_plan(fwsc_read_at read,void *ctx,fwsc_work *w,
                          const fwsc_device_info *dev,fwsc_plan *p){
    p->compared=0;p->changed=0;p->matching=0;p->reset_nonblank=0;
    if(!p->prepared)return FWSC_PLAN_NOT_PREPARED;
    if(dev->capacity!=FM_CAPACITY||dev->app_base!=FWSC_PLAN_FIRST||
       dev->effective_key!=p->key||dev->config_key!=p->key)return FWSC_PLAN_PROFILE;
    uint8_t tag[32];
    if(read(ctx,FWSC_PLAN_FIRST+0xe0u,tag,32))return FWSC_DEVICE_IO;
    enc_key(tag,32,(uint16_t)(p->key^(0xe0u>>2)));
    if(memcmp(tag,source_tag,32))return FWSC_PLAN_PROFILE;
#if defined(ML_MASHINA_TRANSITION) && !defined(ML_MASHINA_CLEAN_POOL)
    /* P5a only: v1.1's flat-project boot formatter refuses to overwrite suspected
     * existing FPS1/FPO1 ownership. The official loader invalidates only
     * A0000/A1000; refuse if other stale ownership would block startup.
     * Do not invent additional destructive reset ranges in this test.
     * Mirror conservative torn-magic recognition in project_refs_init.c. */
    for(uint32_t a=0xa2000u;a<0xc0000u;a+=FWSC_PLAN_SECTOR){
        if(read(ctx,a,w->block,4))return FWSC_DEVICE_IO;
        uint32_t magic=le32(w->block);
        if(magic!=0xffffffffu&&(magic&0x31535046u)==0x31535046u)
            return FWSC_PLAN_STALE_OWNER;
    }
    for(uint32_t a=0xd8000u;a<0xda000u;a+=FWSC_PLAN_SECTOR){
        if(read(ctx,a,w->block,32))return FWSC_DEVICE_IO;
        uint32_t magic=le32(w->block),inverse=le32(w->block+4);
        if((magic!=0xffffffffu&&(magic&0x314f5046u)==0x314f5046u)||
           (inverse!=0xffffffffu&&(inverse&~0x314f5046u)==~0x314f5046u)||
           (le32(w->block+8)==0xa0000u&&le32(w->block+12)==0xc0000u&&
            le32(w->block+16)==27u&&le32(w->block+20)==1u))
            return FWSC_PLAN_STALE_OWNER;
    }
#endif
    /* P5b does not depend on guessing whether foreign bytes are torn
     * ownership records. All project/witness sectors are in its sealed,
     * destination-owned erase set, and all are verified blank. */
    uint32_t changed=0,nonblank=0;
    for(uint32_t i=0;i<FWSC_PLAN_COUNT;i++){
        uint32_t sum=0xffffffffu;
        for(uint32_t off=0;off<FWSC_PLAN_SECTOR;off+=sizeof w->block){
            if(read(ctx,FWSC_PLAN_FIRST+i*FWSC_PLAN_SECTOR+off,w->block,sizeof w->block))return FWSC_DEVICE_IO;
            sum=plan_crc32(sum,w->block,sizeof w->block);
        }
        if(~sum!=p->expected[i])changed++;
    }
    for(unsigned i=0;i<FWSC_PLAN_RESET_COUNT;i++){
        int dirty=0;
        for(uint32_t off=0;off<FWSC_PLAN_SECTOR;off+=sizeof w->block){
            if(read(ctx,fwsc_reset_addr(i)+off,w->block,sizeof w->block))return FWSC_DEVICE_IO;
            for(unsigned j=0;j<sizeof w->block;j++)if(w->block[j]!=0xff)dirty=1;
        }
        if(dirty)nonblank++;
    }
    p->changed=changed;p->matching=FWSC_PLAN_COUNT-changed;p->reset_nonblank=nonblank;p->compared=1;
    return FWSC_OK;
}

fwsc_rc fwsc_plan_sector(fwsc_read_at read,void *ctx,uint32_t size,fwsc_work *w,
                         const fwsc_info *info,const fwsc_plan *p,uint32_t addr,uint8_t *out){
    if(!p->prepared||addr<FWSC_PLAN_FIRST||addr>=FWSC_PLAN_END||(addr&(FWSC_PLAN_SECTOR-1))||
       size<4096||size>FWSC_MAX_BYTES||info->prefix<20||info->prefix>64||
       info->logical_size!=size-info->prefix||info->count>FWSC_MAX_MEMBERS||
       info->flash_index>=info->count)return FWSC_PLAN_PROFILE;
    const fwsc_member *m=&info->members[info->flash_index];
    if(m->size!=FWSC_PLAN_END||!within(m->offset,m->size,info->logical_size))return FWSC_PLAN_PROFILE;
    image v={read,ctx,w,info->prefix,size};
    if(flash_read(&v,m,addr,out,FWSC_PLAN_SECTOR))return FWSC_IO;
    if(~plan_crc32(0xffffffffu,out,FWSC_PLAN_SECTOR)!=p->expected[(addr-FWSC_PLAN_FIRST)/FWSC_PLAN_SECTOR])
        return FWSC_FLASH_CRC;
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
    case FWSC_APP_LAYOUT:return "LAYOUT NOT SUPPORTED";
    case FWSC_KEY:return "BAD PACKAGE KEY RECORD";
    case FWSC_APP_DIRECTORY:return "BAD JLFS DIRECTORY";
    case FWSC_APP_CRC:return "DECRYPTED FILE CRC FAILED";
    case FWSC_DEVICE_IO:return "DEVICE FLASH READ FAILED";
    case FWSC_DEVICE_GEOMETRY:return "DEVICE GEOMETRY MISMATCH";
    case FWSC_DEVICE_LAYOUT:return "DEVICE BOOT LAYOUT UNSUPPORTED";
    case FWSC_DEVICE_KEY:return "DEVICE KEY MISMATCH OR INVALID";
    case FWSC_PLAN_PROFILE:
#ifdef ML_SUM1_TRANSITION
        return "MASHINA TO SUM1 MISMATCH";
#elif defined(ML_MASHINA_TRANSITION)
        return "HYBRID TO MASHINA MISMATCH";
#else
        return "HYBRID PROFILE MISMATCH";
#endif
    case FWSC_PLAN_NOT_PREPARED:return "PLAN NOT PREPARED";
    case FWSC_PLAN_STALE_OWNER:return "STALE MASHINA PROJECT MARKER";
    case FWSC_STANDARD_MEMBER:return "UNSUPPORTED PACKAGE MEMBER";
    case FWSC_STANDARD_RESOURCE:return "RESOURCE ADDRESS UNSUPPORTED";
    case FWSC_STANDARD_RESOURCE_CRC:return "RESOURCE CRC FAILED";
    default:return "UNKNOWN READ ERROR";
    }
}
