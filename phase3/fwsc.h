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
    uint32_t offset,size;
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
    FWSC_DIRECTORY,FWSC_MEMBER,FWSC_NO_FLASH,FWSC_FLASH_CRC,FWSC_FLASH_HEADER
} fwsc_rc;
fwsc_rc fwsc_inspect(fwsc_read_at read,void *ctx,uint32_t size,fwsc_work *work,fwsc_info *info);
const char *fwsc_error(fwsc_rc rc);
#endif
