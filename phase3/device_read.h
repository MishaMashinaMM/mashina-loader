/* SPDX-License-Identifier: GPL-3.0-only */
#ifndef ML_DEVICE_READ_H
#define ML_DEVICE_READ_H
#include <stdint.h>
typedef struct {uint32_t jedec,capacity;uint16_t efuse_key;} ml_device_hw;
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
 * Only the known 0x856014 chip and explicit HYBRID ranges are supported. */
int ml_device_arm(void);
#ifdef ML_STANDARD_INSTALL
int ml_device_arm_standard(const uint8_t *mask);
#endif
void ml_device_disarm(void);
int ml_device_erase(void *ctx,uint32_t addr);
int ml_device_program(void *ctx,uint32_t addr,const uint8_t *page);
#endif
#endif
