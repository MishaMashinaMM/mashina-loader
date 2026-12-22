/* SPDX-License-Identifier: GPL-3.0-only
 * Read-only FWSC outer package inspector; format reference:
 * jvitkauskas/m-bootloader 6e6aeaa62cda3bcb8dc6487d684b00c6f480379f docs/SPEC.md §5.6.
 * No flash routines, decompression, or execution of any package member.
 */
#ifndef MASHINA_FWSC_H
#define MASHINA_FWSC_H
#include <stdint.h>
#define FWSC_MAX_MEMBERS 32u
#define FWSC_MAX_BYTES (16u*1024u*1024u)
#define FWSC_PREFIX_CACHE (65u*48u)
typedef int (*fwsc_read_at)(void *,uint32_t,uint8_t *,uint32_t);
typedef struct {
    uint32_t offset,size,target; /* UFW resource destination (type 101, word 0x14) */
    uint16_t type,crc,raw_crc;
    char name[17];
} fwsc_member;
typedef struct {
    char identity[33];
    uint32_t prefix,logical_size,count,flash_index,raw_crc_mismatches;
    fwsc_member members[FWSC_MAX_MEMBERS];
} fwsc_info;
typedef struct {
    uint8_t prefix[FWSC_PREFIX_CACHE],block[512];
} fwsc_work;
typedef enum {
    FWSC_OK,FWSC_IO,FWSC_SIZE,FWSC_PREFIX,FWSC_MODEL,FWSC_HEADER,
    FWSC_DIRECTORY,FWSC_MEMBER,FWSC_NO_FLASH,FWSC_FLASH_CRC,FWSC_FLASH_HEADER,
    FWSC_APP_LAYOUT,FWSC_KEY,FWSC_APP_DIRECTORY,FWSC_APP_CRC,
    FWSC_DEVICE_IO,FWSC_DEVICE_GEOMETRY,FWSC_DEVICE_LAYOUT,FWSC_DEVICE_KEY,
    FWSC_PLAN_PROFILE,FWSC_PLAN_NOT_PREPARED,FWSC_PLAN_STALE_OWNER,
    FWSC_STANDARD_MEMBER,FWSC_STANDARD_RESOURCE,FWSC_STANDARD_RESOURCE_CRC
} fwsc_rc;
fwsc_rc fwsc_inspect(fwsc_read_at read,void *ctx,uint32_t size,fwsc_work *work,fwsc_info *info);
/* Strict initial single-bank FM1 profile, not device compatibility. */
typedef struct {
    uint32_t base,entry,area_size,app_size,cfg_size,prct_end;
    uint16_t package_key;
    uint8_t file_count,region_count,area_crc_match;
    char layout_tag[33];
    /* Validated region descriptors; standard installer uses them to bound resources. */
    struct {uint32_t offset,size;char name[17];} regions[8];
} fwsc_app_info;
/* Must follow successful fwsc_inspect with the SAME unchanged source/work/info.
 * Reads the FAT/package only, never the device flash; key is a package hint. */
fwsc_rc fwsc_inspect_app(fwsc_read_at read,void *ctx,uint32_t size,fwsc_work *work,
                         const fwsc_info *info,fwsc_app_info *app);
/* Target-side read-only comparison. read() addresses physical SPI flash.
 * Physical eFuse key is supplied by the platform's read-only selector logic. */
typedef struct {
    uint32_t capacity,app_base;
    uint16_t efuse_key,effective_key,config_key;
    uint8_t used_fallback;
} fwsc_device_info;
fwsc_rc fwsc_check_device(fwsc_read_at read,void *ctx,uint32_t capacity,uint16_t efuse_key,
                          const fwsc_app_info *package,uint32_t package_flash_size,
                          fwsc_device_info *out);
/* Phase 4a diagnostic only. CRC32 comparisons are not write authorization.
 * First known profile: same-family HYBRID, 143 package sectors, four reset
 * sectors. All other bytes remain outside the proposed write set. */
#define FWSC_PLAN_FIRST 0x4000u
#define FWSC_PLAN_END 0x93000u
#define FWSC_PLAN_SECTOR 4096u
#define FWSC_PLAN_COUNT ((FWSC_PLAN_END-FWSC_PLAN_FIRST)/FWSC_PLAN_SECTOR)
/* Separate compile-time write policies. P5a accepts ONLY a HYBRID source
 * and a normal MASHINA LIB96/MPS2 target. No union of reset addresses. */
#if defined(ML_SUM1_TRANSITION) && defined(ML_MASHINA_TRANSITION)
#error "Select exactly one cross-family write policy"
#endif
#if defined(ML_MASHINA_CLEAN_POOL) && !defined(ML_MASHINA_TRANSITION)
#error "Clean project-pool policy requires the exact cross-family transition"
#endif
#if defined(ML_SUM1_TRANSITION)
/* SUM-1 v0.8.11 src/store/s1_store.h: scenes, settings slots.
 * No project, sample, Wi-Fi, VM, OTA staging, boot or reserve erases. */
#define FWSC_PLAN_RESET_COUNT 3u
static inline uint32_t fwsc_reset_addr(unsigned i){return 0xfc000u+i*4096u;}
#elif defined(ML_MASHINA_CLEAN_POOL)
/* MASHINA v1.1 owns 32 flat-project sectors plus two ownership witnesses.
 * Its first-boot formatter rejects suspected torn FPS1/FPO1 headers even
 * when they are foreign sample bytes. For an explicit destructive HYBRID
 * transition only, blank these destination-owned sectors before reboot. */
#define FWSC_PLAN_RESET_COUNT 34u
static inline uint32_t fwsc_reset_addr(unsigned i){return i<32u?0xa0000u+i*4096u:0xd8000u+(i-32u)*4096u;}
#elif defined(ML_MASHINA_TRANSITION)
#define FWSC_PLAN_RESET_COUNT 2u
static inline uint32_t fwsc_reset_addr(unsigned i){return i==0?0xa0000u:0xa1000u;}
#else
#define FWSC_PLAN_RESET_COUNT 4u
static inline uint32_t fwsc_reset_addr(unsigned i){return i<2?0xd6000u+i*4096u:0xfc000u+(i-2)*4096u;}
#endif
static inline int fwsc_reset_sector(uint32_t a){
    for(unsigned i=0;i<FWSC_PLAN_RESET_COUNT;i++)if(a==fwsc_reset_addr(i))return 1;
    return 0;
}
typedef struct {
    uint32_t expected[FWSC_PLAN_COUNT];
    uint32_t changed,matching,reset_nonblank;
    uint16_t key;
    uint8_t prepared,compared;
} fwsc_plan;
fwsc_rc fwsc_prepare_plan(fwsc_read_at read,void *ctx,uint32_t size,fwsc_work *work,
                          const fwsc_info *info,const fwsc_app_info *app,fwsc_plan *plan);
fwsc_rc fwsc_compare_plan(fwsc_read_at read,void *ctx,fwsc_work *work,
                          const fwsc_device_info *dev,fwsc_plan *plan);
/* For an already validated, sealed plan only. Read one exact application
 * sector and check its raw CRC32 against the initial package scan. */
fwsc_rc fwsc_plan_sector(fwsc_read_at read,void *ctx,uint32_t size,fwsc_work *work,
                         const fwsc_info *info,const fwsc_plan *plan,uint32_t addr,uint8_t *out);
/* Access raw bytes of a previously validated package member, with the
 * original prefix-cache/work/info and the same source. */
fwsc_rc fwsc_read_member(fwsc_read_at read,void *ctx,uint32_t size,fwsc_work *work,
                          const fwsc_info *info,uint32_t member,uint32_t offset,uint8_t *out,uint32_t n);
const char *fwsc_error(fwsc_rc rc);
#endif
