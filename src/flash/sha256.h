/* SPDX-License-Identifier: GPL-3.0-only */
#ifndef ML_SHA256_H
#define ML_SHA256_H
#include <stdint.h>
void ml_sha256(const uint8_t *data,uint32_t size,uint8_t out[32]);
/* Sequential bounded reader; return -1 on a read error. */
typedef int (*ml_sha256_read_at)(void *,uint32_t,uint8_t *,uint32_t);
int ml_sha256_read(ml_sha256_read_at read,void *ctx,uint32_t size,uint8_t out[32]);
#endif
