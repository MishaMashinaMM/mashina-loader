/* SPDX-License-Identifier: GPL-3.0-only */
/* Official grownseed/sum-1 v0.8.11 release, verified against published
 * GitHub asset digest. Do not accept other versions under the same model ID. */
#include "sum1_release.h"
#include <stddef.h>
int memcmp(const void *,const void *,size_t);
int ml_sum1_release_check(ml_sha256_read_at read,void *ctx,uint32_t size){
    static const uint8_t expected[32]={0x96,0x5e,0xa2,0xe6,0xd5,0x53,0x6e,0x8f,0xc7,0xe6,0x08,0x6e,0x21,0xa6,0xc4,0xe8,0x06,0x83,0x2a,0x01,0xc3,0x4c,0xac,0x4b,0xf9,0x05,0x78,0x8f,0x1e,0x64,0xb0,0x6a};
    uint8_t actual[32];
    if(size!=ML_SUM1_RELEASE_SIZE||ml_sha256_read(read,ctx,size,actual))return -1;
    return memcmp(actual,expected,32)?-1:0;
}
