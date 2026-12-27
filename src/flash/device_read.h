/* SPDX-License-Identifier: GPL-3.0-only */
#ifndef ML_DEVICE_READ_H
#define ML_DEVICE_READ_H
#include <stdint.h>
typedef struct {uint32_t jedec,capacity;uint16_t efuse_key;} ml_device_hw;
/* Known FM1 parts listed by M-Flasher v0.13.0. Both 1 MiB parts use the upstream standard NOR protocol.
 * New-chip writing is experimental until verified on physical FM1. Legacy
 * firmware-specific test binaries remain restricted to the original chip. */
static inline int ml_device_supported_read(uint32_t id,uint32_t bytes){
    return bytes==1048576u&&(id==0x856014u
#ifdef ML_STANDARD_INSTALL
        ||id==0xb36014u
#endif
    );
}
static inline int ml_device_supported_write(uint32_t id,uint32_t bytes){
    return ml_device_supported_read(id,bytes);
}
/* Run only from RAM, with interrupts off and core 1 stopped; no XIP restore.
 * Leaves flash CS high and SPI disabled on close. Read functions never write NOR or eFuse. */
int ml_device_open(ml_device_hw *out);
int ml_device_read(void *ctx,uint32_t at,uint8_t *out,uint32_t n);
void ml_device_close(void);
#if defined(ML_DEVICE_STATUS) || defined(ML_DEVICE_WRITE)
int ml_device_check_write_ready(void);
#endif
#ifdef ML_DEVICE_WRITE
/* Experimental, separately-linked write gate. No unprotect/status writes.
 * Known FM1 parts only; ranges are sealed by the installer. No new-chip-specific
 * override or status-register writes. */
int ml_device_arm(void);
#ifdef ML_STANDARD_INSTALL
int ml_device_arm_standard(const uint8_t *mask);
#endif
void ml_device_disarm(void);
int ml_device_erase(void *ctx,uint32_t addr);
int ml_device_program(void *ctx,uint32_t addr,const uint8_t *page);
#endif
#endif

