/* SPDX-License-Identifier: GPL-3.0-only */
#ifndef ML_SHA256_H
#define ML_SHA256_H
#include <stdint.h>
void ml_sha256(const uint8_t *data,uint32_t size,uint8_t out[32]);
#endif
