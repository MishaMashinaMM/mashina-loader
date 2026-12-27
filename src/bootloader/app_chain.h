/* SPDX-License-Identifier: GPL-3.0-only */
/* FM1 non-returning RAM app launch contract, independent of the firmware
 * package format. The resident bootloader uses the same APP1 trailer. */
#ifndef ML_APP_CHAIN_H
#define ML_APP_CHAIN_H
#include <stdint.h>
#define ML_APP_ADDRESS 0x01c30000u
#define ML_APP_LIMIT 0x8000u
#define ML_APP_TRAILER 8u
static uint16_t ml_app_crc16(const uint8_t *p,uint32_t n){
    uint16_t crc=0;
    while(n--){
        crc^=(uint16_t)*p++<<8;
        for(unsigned b=0;b<8;b++)crc=(uint16_t)((crc<<1)^((crc&0x8000u)?0x1021u:0u));
    }
    return crc;
}
static int ml_app_valid(const uint8_t *p,uint32_t size){
    if(!p||size<16u||size>ML_APP_LIMIT)return 0;
    const uint8_t *t=p+size-ML_APP_TRAILER;
    if(t[0]!='A'||t[1]!='P'||t[2]!='P'||t[3]!='1'||t[6]!=1u||t[7]!=1u)return 0;
    return ml_app_crc16(p,size-ML_APP_TRAILER)==(uint16_t)(t[4]|(uint16_t)t[5]<<8);
}
#endif
