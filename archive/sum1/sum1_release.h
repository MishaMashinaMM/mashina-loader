/* SPDX-License-Identifier: GPL-3.0-only */
#ifndef ML_SUM1_RELEASE_H
#define ML_SUM1_RELEASE_H
#include "sha256.h"
#define ML_SUM1_RELEASE_SIZE 616708u
/* Experimental version pin, not the future generic policy. */
int ml_sum1_release_check(ml_sha256_read_at read,void *ctx,uint32_t size);
#endif
