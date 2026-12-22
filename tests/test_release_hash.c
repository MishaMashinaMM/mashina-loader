/* SPDX-License-Identifier: GPL-3.0-only */
#include "sum1_release.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
static uint8_t data[ML_SUM1_RELEASE_SIZE];
static uint32_t at,limit,fail;
static int read_at(void *ctx,uint32_t off,uint8_t *out,uint32_t n){
    (void)ctx;assert(off==at&&off<=limit&&n<=limit-off);
    if(fail>=off&&fail-off<n)return -1;
    memcpy(out,data+off,n);at+=n;return 0;
}
int main(void){
    for(uint32_t i=0;i<sizeof data;i++)data[i]=(uint8_t)(i^(i>>7));
    const uint32_t sizes[]={0,1,55,56,63,64,65,511,512,513,4096,ML_SUM1_RELEASE_SIZE};
    uint8_t actual[32],expected[32];
    for(unsigned i=0;i<sizeof sizes/sizeof sizes[0];i++){
        at=0;limit=sizes[i];fail=0xffffffffu;
        ml_sha256(data,limit,expected);
        assert(!ml_sha256_read(read_at,0,limit,actual)&&at==limit&&!memcmp(actual,expected,32));
    }
    at=0;limit=3;memcpy(data,"abc",3);
    assert(!ml_sha256_read(read_at,0,3,actual));
    const uint8_t abc[32]={0xba,0x78,0x16,0xbf,0x8f,0x01,0xcf,0xea,0x41,0x41,0x40,0xde,0x5d,0xae,0x22,0x23,0xb0,0x03,0x61,0xa3,0x96,0x17,0x7a,0x9c,0xb4,0x10,0xff,0x61,0xf2,0x00,0x15,0xad};
    assert(!memcmp(actual,abc,32));
    at=0;limit=sizeof data;fail=999;
    assert(ml_sum1_release_check(read_at,0,limit)!=0&&at==512);
    at=0;limit=sizeof data;fail=0xffffffffu;
    assert(ml_sum1_release_check(read_at,0,limit-1)!=0&&at==0);
    assert(ml_sum1_release_check(read_at,0,limit)!=0&&at==limit);
    puts("Streaming SHA-256 matches one-shot; known vector, size, IO and wrong release hash verified");
    return 0;
}
