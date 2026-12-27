/* SPDX-License-Identifier: GPL-3.0-only */
/* SHA-256, FIPS 180-4; small one-shot implementation for RAM sector sealing. */
#include "sha256.h"
#include <stddef.h>
void *memcpy(void *,const void *,size_t);
void *memset(void *,int,size_t);
static const uint32_t k[64]={
0x428a2f98,0x71374491,0xb5c0fbcf,0xe9b5dba5,0x3956c25b,0x59f111f1,0x923f82a4,0xab1c5ed5,
0xd807aa98,0x12835b01,0x243185be,0x550c7dc3,0x72be5d74,0x80deb1fe,0x9bdc06a7,0xc19bf174,
0xe49b69c1,0xefbe4786,0x0fc19dc6,0x240ca1cc,0x2de92c6f,0x4a7484aa,0x5cb0a9dc,0x76f988da,
0x983e5152,0xa831c66d,0xb00327c8,0xbf597fc7,0xc6e00bf3,0xd5a79147,0x06ca6351,0x14292967,
0x27b70a85,0x2e1b2138,0x4d2c6dfc,0x53380d13,0x650a7354,0x766a0abb,0x81c2c92e,0x92722c85,
0xa2bfe8a1,0xa81a664b,0xc24b8b70,0xc76c51a3,0xd192e819,0xd6990624,0xf40e3585,0x106aa070,
0x19a4c116,0x1e376c08,0x2748774c,0x34b0bcb5,0x391c0cb3,0x4ed8aa4a,0x5b9cca4f,0x682e6ff3,
0x748f82ee,0x78a5636f,0x84c87814,0x8cc70208,0x90befffa,0xa4506ceb,0xbef9a3f7,0xc67178f2};
static uint32_t rr(uint32_t v,unsigned n){return (v>>n)|(v<<(32-n));}
static void compress(uint32_t h[8],const uint8_t b[64]){
    uint32_t w[64];
    for(unsigned i=0;i<16;i++)w[i]=(uint32_t)b[4*i]<<24|(uint32_t)b[4*i+1]<<16|(uint32_t)b[4*i+2]<<8|b[4*i+3];
    for(unsigned i=16;i<64;i++){
        uint32_t x=w[i-15],y=w[i-2];
        w[i]=w[i-16]+(rr(x,7)^rr(x,18)^(x>>3))+w[i-7]+(rr(y,17)^rr(y,19)^(y>>10));
    }
    uint32_t a=h[0],c=h[2],d=h[3],e=h[4],f=h[5],g=h[6],q=h[7],z=h[1];
    for(unsigned i=0;i<64;i++){
        uint32_t t=q+(rr(e,6)^rr(e,11)^rr(e,25))+((e&f)^(~e&g))+k[i]+w[i];
        uint32_t u=(rr(a,2)^rr(a,13)^rr(a,22))+((a&z)^(a&c)^(z&c));
        q=g;g=f;f=e;e=d+t;d=c;c=z;z=a;a=t+u;
    }
    h[0]+=a;h[1]+=z;h[2]+=c;h[3]+=d;h[4]+=e;h[5]+=f;h[6]+=g;h[7]+=q;
}
static void init_hash(uint32_t h[8]){
    static const uint32_t iv[8]={0x6a09e667,0xbb67ae85,0x3c6ef372,0xa54ff53a,0x510e527f,0x9b05688c,0x1f83d9ab,0x5be0cd19};
    memcpy(h,iv,sizeof iv);
}
static void finish_hash(uint32_t h[8],const uint8_t *data,uint32_t n,uint32_t size,uint8_t out[32]){
    uint8_t tail[64]={0};if(n)memcpy(tail,data,n);tail[n]=0x80;
    if(n>=56){compress(h,tail);memset(tail,0,sizeof tail);}
    uint32_t hi=size>>29,lo=size<<3;
    for(unsigned i=0;i<4;i++){tail[56+i]=(uint8_t)(hi>>(24-8*i));tail[60+i]=(uint8_t)(lo>>(24-8*i));}
    compress(h,tail);
    for(unsigned i=0;i<8;i++)for(unsigned j=0;j<4;j++)out[4*i+j]=(uint8_t)(h[i]>>(24-8*j));
}
void ml_sha256(const uint8_t *data,uint32_t size,uint8_t out[32]){
    uint32_t h[8];init_hash(h);
    uint32_t n=size;
    while(n>=64){compress(h,data);data+=64;n-=64;}
    finish_hash(h,data,n,size,out);
}
int ml_sha256_read(ml_sha256_read_at read,void *ctx,uint32_t size,uint8_t out[32]){
    uint32_t h[8];init_hash(h);
    uint8_t buf[512];
    uint32_t at=0;
    while(size-at>=sizeof buf){
        if(read(ctx,at,buf,sizeof buf))return -1;
        for(unsigned i=0;i<sizeof buf;i+=64)compress(h,buf+i);
        at+=sizeof buf;
    }
    uint32_t n=size-at;
    if(n&&read(ctx,at,buf,n))return -1;
    uint32_t i=0;
    while(n-i>=64){compress(h,buf+i);i+=64;}
    finish_hash(h,buf+i,n-i,size,out);
    return 0;
}
