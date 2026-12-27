/* SPDX-License-Identifier: GPL-3.0-only
 * Small FAT32 reader for MASHINA and named .MFB backups.
 * One cached sector. The separate append-only writer uses the same geometry.
 */
#ifndef MASHINA_USB_STORAGE_FAT_H
#define MASHINA_USB_STORAGE_FAT_H
#include <stdint.h>
#if defined(MASHINA_HOST_TEST)
#include <string.h>
#endif
typedef struct {uint32_t blocks,fat,data,spc,root,max,fatsz;uint8_t *sec;int (*read)(void *,uint32_t);void *ctx;
#if defined(ML_USB_BACKUP_TEST) || defined(ML_USB_AUTO_BACKUP)
    int (*write)(void *,uint32_t);int (*flush)(void *);
    uint32_t part,end,fatbase,nf,fsinfo,backupboot,reserved;
#endif
} sqfat_t;
/* Display names are bounded; cluster and length always identify the exact file. */
typedef struct {uint32_t cluster,size;char name[23];} sqfat_named_t;
static uint32_t sf_le(const uint8_t *p,uint32_t n){uint32_t v=0;while(n)v=(v<<8)|p[--n];return v;}
static int sf_read(sqfat_t *f,uint32_t lba){return lba>=f->blocks||f->read(f->ctx,lba);}
static int sf_cluster(sqfat_t *f,uint32_t c){return c>=2&&c<=f->max;}
static int sf_boot(sqfat_t *f,uint32_t part){
    if(sf_read(f,part))return -1;
    uint8_t *b=f->sec;
    if(b[510]!=0x55||b[511]!=0xaa||sf_le(b+11,2)!=512||sf_le(b+17,2)||sf_le(b+22,2))return -1;
    uint32_t spc=b[13],reserved=sf_le(b+14,2),nf=b[16],fat=sf_le(b+36,4),total=sf_le(b+32,4);
    if(!spc||spc>128||(spc&(spc-1))||!reserved||!nf||nf>2||!fat||!total||total>f->blocks-part||reserved>=total||fat>(total-reserved)/nf)return -1;
    uint32_t rel=reserved+nf*fat,clusters=(total-rel)/spc;
    if(clusters<65525||clusters>0x0fffffed||fat<=((clusters+1)/128))return -1;
    uint32_t flags=sf_le(b+40,2),active=(flags&128)?flags&15:0;if(active>=nf)return -1;
    f->spc=spc;f->fat=part+reserved+active*fat;f->data=part+rel;f->fatsz=fat;f->max=clusters+1;f->root=sf_le(b+44,4)&0x0fffffff;
#if defined(ML_USB_BACKUP_TEST) || defined(ML_USB_AUTO_BACKUP)
    f->reserved=reserved;f->part=part;f->end=part+total;f->fatbase=part+reserved;f->nf=(flags&128)?1:nf;
    if(flags&128)f->fatbase=f->fat;
    f->fsinfo=sf_le(b+48,2);f->backupboot=sf_le(b+50,2);
#endif
    return sf_cluster(f,f->root)?0:-1;
}
static int sf_mount(sqfat_t *f){
    if(!sf_boot(f,0))return 0;
    if(sf_read(f,0))return -1;
    uint8_t *b=f->sec;if(b[510]!=0x55||b[511]!=0xaa||(b[450]!=0x0b&&b[450]!=0x0c))return -1;
    uint32_t p=sf_le(b+454,4),n=sf_le(b+458,4);
    if(!p||!n||p>=f->blocks||n>f->blocks-p)return -1;
    uint32_t all=f->blocks;f->blocks=p+n;int rc=sf_boot(f,p);if(rc)f->blocks=all;return rc;
}
static uint32_t sf_next(sqfat_t *f,uint32_t c){
    if(!sf_cluster(f,c)||c/128>=f->fatsz||sf_read(f,f->fat+c/128))return 0;
    return sf_le(f->sec+(c%128)*4,4)&0x0fffffff;
}
static uint32_t sf_lba(sqfat_t *f,uint32_t c){return f->data+(c-2)*f->spc;}
static uint32_t sf_checksum(const uint8_t *e){uint8_t s=0;for(unsigned i=0;i<11;i++)s=(uint8_t)(((s&1)?128:0)+(s>>1)+e[i]);return s;}
/* Scan one directory for the named folder or for its .MFB files. */
static int sf_scan(sqfat_t *f,uint32_t c,sqfat_named_t *named,uint32_t cap,uint32_t *count,uint32_t *folder){
    static const uint8_t at[13]={1,3,5,7,9,14,16,18,20,22,24,28,30};
    char name[261];uint32_t ord=0,sum=256,steps=0;memset(name,0,sizeof name);
    *count=0;if(folder)*folder=0;
    while(sf_cluster(f,c)&&steps++<65536u){
        for(uint32_t s=0;s<f->spc;s++){
            if(sf_read(f,sf_lba(f,c)+s))return -1;
            for(const uint8_t *e=f->sec;e<f->sec+512;e+=32){
                if(!e[0])return 0;
                if(e[0]==0xe5){ord=0;sum=256;continue;}
                if(e[11]==15){
                    uint32_t k=e[0]&31;
                    if(e[0]&64){memset(name,0,sizeof name);ord=k<=20?k:0;sum=e[13];}
                    if(!ord||ord!=k||sum!=e[13]||e[12]||sf_le(e+26,2)){ord=0;sum=256;continue;}
                    for(unsigned j=0;j<13;j++){uint32_t x=sf_le(e+at[j],2),i=(k-1)*13+j;
                        name[i]=x==0xffff?0:x>127?'?':x>='a'&&x<='z'?(char)(x-32):(char)x;}
                    ord--;continue;
                }
                uint32_t clu=((sf_le(e+20,2)<<16)|sf_le(e+26,2))&0x0fffffff;
                if(!(e[11]&0x0e)&&sf_cluster(f,clu)){
                    int lfn=!ord&&sum==sf_checksum(e);
                    if(folder&&(e[11]&16)&&((lfn&&!memcmp(name,"MASHINA",sizeof("MASHINA")))||(!lfn&&!memcmp(e,"MASHINA    ",11)))){
                        if(*folder)return -2;
                        *folder=clu;
                    }else if(named&&!(e[11]&16)){
                        if(!lfn){
                            memset(name,0,sizeof name);
                            unsigned j=0;for(unsigned i=0;i<8&&e[i]!=' ';i++)name[j++]=(char)e[i];
                            if(e[8]!=' '){name[j++]='.';for(unsigned i=8;i<11&&e[i]!=' ';i++)name[j++]=(char)e[i];}
                        }
                        unsigned n=0;while(n<260&&name[n])n++;
                        if(n>4&&!memcmp(name+n-4,".MFB",4)){
                            if(*count==cap)return -3;
                            sqfat_named_t item={clu,sf_le(e+28,4),{0}};
                            unsigned z=n-4;if(z>=sizeof item.name)z=sizeof item.name-1;
                            memcpy(item.name,name,z);
                            /* Stable name ordering, preserving distinct file locations. */
                            uint32_t k=0;while(k<*count&&memcmp(named[k].name,item.name,sizeof item.name)<=0)k++;
                            for(uint32_t j=(*count)++;j>k;j--)named[j]=named[j-1];
                            named[k]=item;
                        }
                    }
                }
                ord=0;sum=256;
            }
        }
        c=sf_next(f,c);if(c>=0x0ffffff8u)return 0;
    }return -1;
}
static int sf_named_folder(sqfat_t *f,uint32_t *folder){
    uint32_t count;return sf_scan(f,f->root,0,0,&count,folder);
}
static int sf_named_dir(sqfat_t *f,uint32_t c,sqfat_named_t *entries,uint32_t cap,uint32_t *count){
    return sf_scan(f,c,entries,cap,count,0);
}
typedef struct {sqfat_t *fat;uint32_t first,cluster,pos,size;} sqfat_file_t;
/* Replayable bounded forward reader. A call at offset 0 rewinds. */
static int sf_file(sqfat_file_t *v,uint32_t off,uint8_t *out,uint32_t n){
    if(!off){v->pos=0;v->cluster=v->first;}
    if(off!=v->pos||off>v->size||n>v->size-off)return -1;
    sqfat_t *f=v->fat;uint32_t cs=f->spc*512u;
    while(n){
        if(v->pos&&!(v->pos%cs))v->cluster=sf_next(f,v->cluster);
        if(!sf_cluster(f,v->cluster)||sf_read(f,sf_lba(f,v->cluster)+(v->pos%cs)/512u))return -1;
        uint32_t at=v->pos%512u,z=512u-at;if(z>n)z=n;
        memcpy(out,f->sec+at,z);out+=z;v->pos+=z;n-=z;
    }return 0;
}
#endif
