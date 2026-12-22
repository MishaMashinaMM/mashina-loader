/* SPDX-License-Identifier: GPL-3.0-only */
#ifndef ML_STANDARD_H
#define ML_STANDARD_H
#include "fwsc.h"
#define ML_STD_SECTORS 256u
#define ML_STD_SECTOR 4096u
#define ML_STD_FIRST 0x4000u
#define ML_STD_LIMIT 0xff000u
#define ML_STD_MASK_BYTES (ML_STD_SECTORS/8u)
#define ML_STD_NONE 255u
typedef struct {
    uint32_t crc[ML_STD_SECTORS],offset[ML_STD_SECTORS];
    uint8_t member[ML_STD_SECTORS],mask[ML_STD_MASK_BYTES];
    uint32_t app_end,app_sectors,resource_sectors,changed,matching,reset_nonblank;
    uint16_t key;
    uint8_t prepared,compared;
} ml_standard_plan;
static inline int ml_standard_mask_has(const uint8_t mask[ML_STD_MASK_BYTES],uint32_t a){
    if(a<ML_STD_FIRST||a>=ML_STD_LIMIT||(a&(ML_STD_SECTOR-1u)))return 0;
    unsigned i=a/ML_STD_SECTOR;
    return !!(mask[i>>3]&(1u<<(i&7u)));
}
static inline int ml_standard_mask_valid(const uint8_t mask[ML_STD_MASK_BYTES]){
    return !(mask[0]&0x0fu)&&!(mask[ML_STD_MASK_BYTES-1]&0x80u)&&ml_standard_mask_has(mask,ML_STD_FIRST);
}
fwsc_rc ml_standard_prepare(fwsc_read_at read,void *ctx,uint32_t size,fwsc_work *w,
                            const fwsc_info *info,const fwsc_app_info *app,ml_standard_plan *p);
fwsc_rc ml_standard_compare(fwsc_read_at read,void *ctx,fwsc_work *w,
                            const fwsc_device_info *dev,ml_standard_plan *p);
fwsc_rc ml_standard_sector(fwsc_read_at read,void *ctx,uint32_t size,fwsc_work *w,
                           const fwsc_info *info,const ml_standard_plan *p,uint32_t addr,uint8_t *out);
int ml_standard_plan_valid(const ml_standard_plan *p);
#endif
