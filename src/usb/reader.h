/* SPDX-License-Identifier: GPL-3.0-only */
/* Fixed-path, read-only FAT32 loader. The underlying sector reader and mount
 * validation are shared with MASHINA. No LFN parsing is needed for this phase. */
#pragma once
#include <stdint.h>
#include "usb_storage_fat.h"
#define PROBE_SIZE 2048u
#define PROBE_RESULT 0x4d4c4f4bu /* MLOK */
enum probe_rc { PROBE_OK, PROBE_FAT, PROBE_FOLDER, PROBE_FILE, PROBE_LENGTH, PROBE_CHAIN, PROBE_BYTES };
/* 8.3 aliases only, reject duplicate names, cap directory traversal. */
static int probe_find(sqfat_t *f, uint32_t c, const char name[11], int dir, uint32_t *first, uint32_t *size) {
    unsigned sectors=0, found=0;
    *first=0; *size=0;
    while(sf_cluster(f,c)) {
        for(uint32_t s=0;s<f->spc;s++) {
            if(++sectors>1024 || sf_read(f,sf_lba(f,c)+s)) return -1;
            for(const uint8_t *e=f->sec;e<f->sec+512;e+=32) {
                if(!e[0]) return found?0:1;
                if(e[0]==0xe5 || e[11]==0x0f || (e[11]&8) || memcmp(e,name,11)) continue;
                if(!!(e[11]&16)!=!!dir || found++) return -1;
                *first=((sf_le(e+20,2)<<16)|sf_le(e+26,2))&0x0fffffff;
                *size=sf_le(e+28,4);
                if(!sf_cluster(f,*first)) return -1;
            }
        }
        c=sf_next(f,c);
        if(c>=0x0ffffff8u) return found?0:1;
    }
    return -1;
}
static enum probe_rc probe_load(sqfat_t *fat,uint8_t out[PROBE_SIZE],const uint8_t expected[PROBE_SIZE]) {
    uint32_t folder, size, first;
    if(sf_mount(fat)) return PROBE_FAT;
    if(probe_find(fat,fat->root,"LOADER     ",1,&folder,&size)) return PROBE_FOLDER;
    if(probe_find(fat,folder,"PROBE   BIN",0,&first,&size)) return PROBE_FILE;
    if(size!=PROBE_SIZE) return PROBE_LENGTH;
    sqfat_file_t file={fat,first,first,0,size};
    /* Verify the final cluster is EOC too, rejecting cycles, surplus clusters,
     * read failures and truncated chains before any executable entry is called. */
    if(sf_file(&file,0,out,size) || sf_next(fat,file.cluster)<0x0ffffff8u) return PROBE_CHAIN;
    if(memcmp(out,expected,PROBE_SIZE)) return PROBE_BYTES;
    return PROBE_OK;
}
