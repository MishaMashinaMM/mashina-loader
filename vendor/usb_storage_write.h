/* SPDX-License-Identifier: GPL-3.0-only
 * Restricted FAT32 short-name writer adapted from MASHINA (730eace).
 * MASHINA LOADER creates new .BIN files only; never replaces an existing entry.
 * No directory expansion or fragmented new allocation.
 */
#ifndef MASHINA_USB_STORAGE_WRITE_H
#define MASHINA_USB_STORAGE_WRITE_H
typedef struct {
    sqfat_t *f;
    uint32_t dir,off,marker,first,count,size,pos,folder;
    uint8_t name[11],old[32],replace;
} sf_save_t;
static void sf_put(uint8_t *p,uint32_t n,uint32_t x){while(n--){*p++=(uint8_t)x;x>>=8;}}
static int sf_wr(sqfat_t *f,uint32_t lba){
    return !f->write||lba<=f->part||lba>=f->end||f->write(f->ctx,lba);
}
static int sf_sync(sqfat_t *f){return !f->flush||f->flush(f->ctx);}
/* Restrict names to portable 8.3 uppercase ASCII. */
static int sf_short_name(const char *s,uint8_t *out){
    memset(out,' ',8);memcpy(out+8,"BIN",3);
    if(!s[0])return -1;
    for(uint32_t i=0;s[i];i++){
        unsigned c=(uint8_t)s[i];
        if(i>=8||!((c>='A'&&c<='Z')||(c>='0'&&c<='9')||c=='-'||c=='_'))return -1;
        out[i]=(uint8_t)c;
    }return 0;
}
static unsigned sf_upper(unsigned c){return c>='a'&&c<='z'?c-32:c;}
static int sf_short_match(const uint8_t *e,const uint8_t *name){
    for(uint32_t i=0;i<11;i++)if(sf_upper(e[i])!=name[i])return 0;
    return 1;
}
/* A portable 8.3 name fits in one LFN entry, including its terminator.
 * Keep an existing valid LFN + alias together when the visible name matches;
 * never mistake another long filename's alias for a replacement target. */
static int sf_lfn_match(const uint8_t *e,const uint8_t *name){
    static const uint8_t at[13]={1,3,5,7,9,14,16,18,20,22,24,28,30};
    if(e[0]!=0x41||e[12]||sf_le(e+26,2))return 0;
    uint32_t n=0;while(n<8&&name[n]!=' ')n++;
    for(uint32_t i=0;i<n+4;i++){
        unsigned want=i<n?name[i]:i==n?'.':name[8+i-n-1];
        if(sf_upper(sf_le(e+at[i],2))!=want)return 0;
    }
    return sf_le(e+at[n+4],2)==0;
}
static int sf_save_dir(sf_save_t *v,uint32_t c){
    sqfat_t *f=v->f;uint32_t steps=0,lfn=0,sum=0;
    while(sf_cluster(f,c)&&steps++<65536u){
        uint32_t next=sf_next(f,c);
        if((!sf_cluster(f,next)&&next<0x0ffffff8u)||next==c)return -1;
        for(uint32_t s=0;s<f->spc;s++){
            uint32_t lba=sf_lba(f,c)+s;
            if(sf_read(f,lba))return -1;
            for(uint32_t off=0;off<512;off+=32){
                const uint8_t *e=f->sec+off;
                if(!e[0]){
                    if(!v->replace){
                        v->dir=lba;v->off=off;
                        v->marker=off<480?lba:s+1<f->spc?lba+1:sf_cluster(f,next)?sf_lba(f,next):0;
                    }
                    return 0;
                }
                if(e[0]==0xe5){lfn=0;continue;}
                if(e[11]==15){lfn=sf_lfn_match(e,v->name)?2:1;sum=e[13];continue;}
                int alias=sf_short_match(e,v->name),match=lfn==2&&sum==sf_checksum(e);
                if(alias||match){
                    if((lfn&&!match)||v->replace||(e[11]&0x1f))return -1;
                    v->replace=1;v->dir=lba;v->off=off;v->marker=0;memcpy(v->old,e,32);
                }
                lfn=0;
            }
        }
        if(next>=0x0ffffff8u)return v->replace?0:-1;
        c=next;
    }
    return -1;
}
/* Check or set consecutive FAT entries, sector at a time. */
static int sf_save_fat(sf_save_t *v,int allocate){
    sqfat_t *f=v->f;
    for(uint32_t copy=0;copy<f->nf;copy++){
        for(uint32_t k=0;k<v->count;){
            uint32_t c=v->first+k,lba=f->fatbase+copy*f->fatsz+c/128;
            if(sf_read(f,lba))return -1;
            uint32_t end=k+128-c%128;if(end>v->count)end=v->count;
            for(uint32_t j=k;j<end;j++){
                uint8_t *e=f->sec+((v->first+j)%128)*4;uint32_t old=sf_le(e,4);
                if(old&0x0fffffff)return -1;
                if(allocate)sf_put(e,4,(old&0xf0000000)|(j+1==v->count?0x0fffffff:v->first+j+1));
            }
            if(allocate){
                if(sf_wr(f,lba)||sf_read(f,lba))return -1;
                for(uint32_t j=k;j<end;j++)
                    if((sf_le(f->sec+((v->first+j)%128)*4,4)&0x0fffffff)!=(j+1==v->count?0x0fffffff:v->first+j+1))return -1;
            }
            k=end;
        }
    }return 0;
}
static int sf_save_begin(sf_save_t *v,sqfat_t *f,uint32_t folder,uint32_t size,const char *name){
    memset(v,0,sizeof *v);v->f=f;v->size=size;v->folder=folder;
    if(!size||!f->write||sf_short_name(name,v->name)||sf_save_dir(v,folder))return -1;
    if(v->replace)return 1; /* occupied: caller chooses another name */
    if(sf_sync(f))return -1;
    v->count=(size-1)/(512u*f->spc)+1;
    uint32_t run=0;
    for(uint32_t c=2;c<=f->max;c++){
        if((c==2||!(c%128))&&sf_read(f,f->fat+c/128))return -1;
        if(sf_le(f->sec+(c%128)*4,4)&0x0fffffff)run=0;
        else if(++run==v->count){v->first=c+1-run;return sf_save_fat(v,0);}
    }
    return -1;
}
static int sf_save_stream(void *ctx,const uint8_t *p,uint32_t n){
    sf_save_t *v=ctx;sqfat_t *f=v->f;
    if(n>v->size-v->pos)return -1;
    while(n){
        uint32_t at=v->pos%512,z=512-at;if(z>n)z=n;
        memcpy(f->sec+at,p,z);p+=z;n-=z;v->pos+=z;
        if(!(v->pos%512)||v->pos==v->size){
            if(at+z<512)memset(f->sec+at+z,0,512-at-z);
            if(sf_wr(f,sf_lba(f,v->first)+(v->pos-1)/512))return -1;
        }
    }return 0;
}
static int sf_save_read(void *ctx,uint32_t off,uint8_t *out,uint32_t n){
    sf_save_t *v=ctx;sqfat_t *f=v->f;
    if(off>v->size||n>v->size-off)return -1;
    while(n){
        if(sf_read(f,sf_lba(f,v->first)+off/512))return -1;
        uint32_t at=off%512,z=512-at;if(z>n)z=n;
        memcpy(out,f->sec+at,z);out+=z;off+=z;n-=z;
    }return 0;
}
/* FAT32 FSInfo is advisory: invalidate free count and next-free hint. */
static int sf_save_info(sqfat_t *f,uint32_t rel){
    if(!rel||rel>=f->reserved)return 0;
    uint32_t lba=f->part+rel;
    if(sf_read(f,lba))return -1;
    if(sf_le(f->sec,4)!=0x41615252||sf_le(f->sec+484,4)!=0x61417272||sf_le(f->sec+508,4)!=0xaa550000)return 0;
    memset(f->sec+488,255,8);return sf_wr(f,lba);
}
static int sf_save_publish(sf_save_t *v){
    sqfat_t *f=v->f;
    if(v->replace||v->pos!=v->size||sf_save_fat(v,0))return -1;
    /* After this point a failure can leave orphan clusters. Never retry in place. */
    if(sf_save_fat(v,1)||sf_save_info(f,f->fsinfo)||
        (f->fsinfo&&f->fsinfo<f->reserved&&f->backupboot&&f->backupboot!=0xffff&&sf_save_info(f,f->backupboot+f->fsinfo))||sf_sync(f))return -1;
    if(v->marker&&v->marker!=v->dir){
        if(sf_read(f,v->marker))return -1;
        f->sec[0]=0;if(sf_wr(f,v->marker))return -1;
    }
    if(sf_read(f,v->dir)||f->sec[v->off])return -1;
    uint8_t entry[32]={0};
    memcpy(entry,v->name,11);
    entry[11]=32;
    sf_put(entry+16,2,33);sf_put(entry+18,2,33);sf_put(entry+24,2,33);
    sf_put(entry+20,2,v->first>>16);sf_put(entry+26,2,v->first);sf_put(entry+28,4,v->size);
    memcpy(f->sec+v->off,entry,32);
    if(v->marker==v->dir)f->sec[v->off+32]=0;
    if(sf_wr(f,v->dir)||sf_sync(f)||sf_read(f,v->dir))return -1;
    if(memcmp(f->sec+v->off,entry,32))return -1;
    return 0;
}
#endif
