/* SPDX-License-Identifier: GPL-3.0-only */
#include <assert.h>
#include <stdint.h>
#include <string.h>
#include <stdio.h>
#define SMP_EXPANDED_HOST_TEST 1
#include "../firmware/src/drum_smp_bank.h"
#include "../firmware/src/drum_smp_play.h"
static uint8_t raw[SMP_BANK_BYTES];
int main(void){
    uint8_t *h=raw;const uint8_t *p[SMP_BANK_SECTORS];
    const uint32_t n=SMP_DATA_BYTES;
    _Static_assert(SMP_BANK_SECTORS==19u,"expanded host map");
    smp_put32(h+12,n);uint8_t *d=h+SMP_DESC+15u*SMP_DESC_BYTES;
    smp_put32(d+4,n);smp_put32(d+8,16000);memcpy(d+12,"LONG SLOT 16",12);
    memset(raw+SMP_HEADER,100,n);
    for(unsigned i=0;i<SMP_BANK_SECTORS;i++)p[i]=raw+i*SMP_SECTOR;
    smp_play_bank_t bank;smp_play_bind(&bank,h,p);
    assert(bank.slot[15].len==n);
    smp_voice_t v;assert(sizeof(v)==16);assert(!smp_voice_start(&bank,&v,0,4096,16000));
    assert(smp_voice_start(&bank,&v,15,4096,16000));
    for(unsigned i=0;i<n;i++){int32_t out;int active=smp_voice_render(&bank,&v,&out,1);assert(out==25600);assert(active==(i+1<n));}
    assert(smp_voice_start(&bank,&v,15,8192,16000));
    for(unsigned i=0;i<n/2;i++){int32_t out;int active=smp_voice_render(&bank,&v,&out,1);assert(out==25600);assert(active==(i+1<n/2));}
    printf("PASS: slot 16 full %u-byte sample, >65535 frames, exact normal/double speed duration\n",n);
}
