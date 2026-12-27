/* SPDX-License-Identifier: GPL-3.0-only
 * Full raw flash backup to a new FAT32 file. Never authorizes NOR writes.
 */
#ifndef ML_USB_FULL_BACKUP_H
#define ML_USB_FULL_BACKUP_H
#include "reader.h"
#include "usb_storage_write.h"
#define ML_RAW_BACKUP_BYTES 1048576u
typedef int (*ml_backup_read)(void *,uint32_t,uint8_t *,uint32_t);
typedef void (*ml_backup_progress)(unsigned,uint32_t);
typedef enum {
    ML_BAK_OK, ML_BAK_SPACE, ML_BAK_SOURCE, ML_BAK_WRITE,
    ML_BAK_VERIFY, ML_BAK_PUBLISH, ML_BAK_REOPEN
} ml_backup_rc;
static void ml_backup_name(char name[9],unsigned id){
    memcpy(name,"BACK0000",9);
    for(unsigned i=8;i>4;i--){name[i-1]=(char)('0'+id%10u);id/=10u;}
}
static ml_backup_rc ml_backup_create(sqfat_t *fat,uint32_t folder,
                    ml_backup_read source,void *ctx,ml_backup_progress progress,
                    char name[9]){
    sf_save_t save;
    uint8_t src[512],dst[512];
    int found=0;
    /* Never reuse or overwrite any backup, including a manually saved BEFORE.BIN. */
    for(unsigned id=1;id<=9999;id++){
        ml_backup_name(name,id);
        int r=sf_save_begin(&save,fat,folder,ML_RAW_BACKUP_BYTES,name);
        if(!r){found=1;break;}
        if(r!=1)return ML_BAK_SPACE;
    }
    if(!found)return ML_BAK_SPACE;
    for(uint32_t at=0;at<ML_RAW_BACKUP_BYTES;at+=512){
        if(progress)progress(0,at);
        if(source(ctx,at,src,512))return ML_BAK_SOURCE;
        if(sf_save_stream(&save,src,512))return ML_BAK_WRITE;
    }
    if(sf_sync(fat))return ML_BAK_WRITE;
    for(uint32_t at=0;at<ML_RAW_BACKUP_BYTES;at+=512){
        if(progress)progress(1,at);
        if(source(ctx,at,src,512))return ML_BAK_SOURCE;
        if(sf_save_read(&save,at,dst,512)||memcmp(src,dst,512))return ML_BAK_VERIFY;
    }
    if(progress)progress(2,0);
    if(sf_save_publish(&save))return ML_BAK_PUBLISH;
    /* Reopen the actual directory file, not the writer's direct LBA stream. */
    uint8_t alias[11];memcpy(alias,name,8);memcpy(alias+8,"BIN",3);
    uint32_t first=0,size=0;
    if(probe_find(fat,folder,(const char *)alias,0,&first,&size)||
       first!=save.first||size!=ML_RAW_BACKUP_BYTES)return ML_BAK_REOPEN;
    sqfat_file_t file={fat,first,first,0,size};
    for(uint32_t at=0;at<size;at+=512){
        if(progress)progress(3,at);
        if(source(ctx,at,src,512))return ML_BAK_SOURCE;
        if(sf_file(&file,at,dst,512)||memcmp(src,dst,512))return ML_BAK_REOPEN;
    }
    if(file.pos!=size||sf_next(fat,file.cluster)<0x0ffffff8u)return ML_BAK_REOPEN;
    if(progress)progress(3,size);
    return ML_BAK_OK;
}
#endif
