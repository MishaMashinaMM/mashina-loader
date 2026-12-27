/* SPDX-License-Identifier: GPL-3.0-only
 * A newly published, same-unit, same-session recovery image. No pre-existing
 * file or stale BEFORE.BIN may serve as the automatically created backup.
 */
#ifndef ML_USB_BACKUP_SESSION_H
#define ML_USB_BACKUP_SESSION_H
#include "backup.h"
typedef struct {
    uint32_t folder,first;
    char name[9];
} ml_backup_session;
static int ml_backup_session_open(sqfat_t *fat,uint32_t folder,const ml_backup_session *s,sqfat_file_t *file){
    if(!s->first||folder!=s->folder)return -1;
    char alias[11];memcpy(alias,s->name,8);memcpy(alias+8,"BIN",3);
    uint32_t first,size;
    if(probe_find(fat,folder,alias,0,&first,&size)||first!=s->first||size!=ML_RAW_BACKUP_BYTES)return -1;
    *file=(sqfat_file_t){fat,first,first,0,size};
    return 0;
}
/* Create at most once in an uninterrupted session; later selections must
 * reopen the exact same entry. The installer compares all of it again. */
static ml_backup_rc ml_backup_session_get(sqfat_t *fat,uint32_t folder,ml_backup_session *s,
                         ml_backup_read source,void *ctx,ml_backup_progress progress,
                         sqfat_file_t *file,int *created){
    *created=0;
    if(s->first)return ml_backup_session_open(fat,folder,s,file)?ML_BAK_REOPEN:ML_BAK_OK;
    char name[9];
    ml_backup_rc rc=ml_backup_create(fat,folder,source,ctx,progress,name);
    if(rc!=ML_BAK_OK)return rc;
    char alias[11];memcpy(alias,name,8);memcpy(alias+8,"BIN",3);
    uint32_t first,size;
    if(probe_find(fat,folder,alias,0,&first,&size)||size!=ML_RAW_BACKUP_BYTES)return ML_BAK_REOPEN;
    s->folder=folder;s->first=first;memcpy(s->name,name,9);
    *file=(sqfat_file_t){fat,first,first,0,size};
    *created=1;
    return ML_BAK_OK;
}
/* Repeat the full comparison immediately after the separate PLAY confirmation
 * and before arming NOR. A successful flush invalidates the transport cache. */
static ml_backup_rc ml_backup_session_match(sqfat_t *fat,uint32_t folder,const ml_backup_session *s,
                           ml_backup_read source,void *ctx,ml_backup_progress progress,
                           sqfat_file_t *file){
    if(sf_sync(fat)||ml_backup_session_open(fat,folder,s,file))return ML_BAK_REOPEN;
    uint8_t src[512],dst[512];
    for(uint32_t at=0;at<file->size;at+=512){
        if(progress)progress(3,at);
        if(source(ctx,at,src,sizeof src))return ML_BAK_SOURCE;
        if(sf_file(file,at,dst,sizeof dst)||memcmp(src,dst,sizeof src))return ML_BAK_VERIFY;
    }
    if(file->pos!=file->size||sf_next(fat,file->cluster)<0x0ffffff8u)return ML_BAK_REOPEN;
    if(progress)progress(3,file->size);
    return ML_BAK_OK;
}
#endif
