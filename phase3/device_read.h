/* SPDX-License-Identifier: GPL-3.0-only */
#ifndef ML_DEVICE_READ_H
#define ML_DEVICE_READ_H
#include <stdint.h>
typedef struct {uint32_t jedec,capacity;uint16_t efuse_key;} ml_device_hw;
/* Run only from RAM, with interrupts off and core 1 stopped; no XIP restore.
 * Leaves flash CS high and SPI disabled on close. No writes to NOR or eFuse. */
int ml_device_open(ml_device_hw *out);
int ml_device_read(void *ctx,uint32_t at,uint8_t *out,uint32_t n);
void ml_device_close(void);
#endif
