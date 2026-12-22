/* SPDX-License-Identifier: GPL-3.0-only */
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "app_chain.h"
static uint8_t data[ML_APP_LIMIT+1u];
static void trailer(uint32_t n){
    uint8_t *t=data+n-8u;
    uint16_t c=ml_app_crc16(data,n-8u);
    memcpy(t,"APP1",4);t[4]=(uint8_t)c;t[5]=(uint8_t)(c>>8);t[6]=1;t[7]=1;
}
int main(void){
    assert(ml_app_crc16((const uint8_t *)"123456789",9)==0x31c3u);
    assert(!ml_app_valid(0,64)&&!ml_app_valid(data,0)&&!ml_app_valid(data,15));
    for(uint32_t n=16;n<=ML_APP_LIMIT;n+=(n==16?ML_APP_LIMIT-16:1u)){
        memset(data,0x5a,n);trailer(n);assert(ml_app_valid(data,n));
        data[0]^=1;assert(!ml_app_valid(data,n));data[0]^=1;
        data[n-8]='S';assert(!ml_app_valid(data,n));data[n-8]='A';
        data[n-2]=2;assert(!ml_app_valid(data,n));data[n-2]=1;
        data[n-1]=2;assert(!ml_app_valid(data,n));data[n-1]=1;
        data[n-4]^=1;assert(!ml_app_valid(data,n));data[n-4]^=1;
        assert(ml_app_valid(data,n));
    }
    assert(!ml_app_valid(data,ML_APP_LIMIT+1u));
    puts("APP1 entry bounds, CRC, board and ABI checks passed");
    return 0;
}
