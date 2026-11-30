/* SPDX-License-Identifier: GPL-3.0-only */
#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <string.h>
#include "classic_hit.h"
static classic_setup_t scratch;
static double test(int model,int kind)
{
    classic_hit_t a,b,c;float x[32],y[32],z[32];double energy=0,other=0;
    if(model==8){classic8_start(&a.eight,&scratch,kind,100,123,0,0);classic8_start(&b.eight,&scratch,kind,100,123,0,0);classic8_start(&c.eight,&scratch,kind,70,456,0,0);}
    else{classic9_start(&a.nine,&scratch,kind,100,123,0,0);classic9_start(&b.nine,&scratch,kind,100,123,0,0);classic9_start(&c.nine,&scratch,kind,70,456,0,0);}
    for(int i=0;i<1400;i++){
        if(model==8){classic8_render(&a.eight,x,32);classic8_render(&c.eight,z,32);classic8_render(&b.eight,y,32);}
        else{classic9_render(&a.nine,x,32);classic9_render(&c.nine,z,32);classic9_render(&b.nine,y,32);}
        assert(!memcmp(x,y,sizeof x));
        for(int j=0;j<32;++j){assert(isfinite(x[j])&&isfinite(z[j]));energy+=(double)x[j]*x[j];other+=(double)z[j]*z[j];}
    }
    assert(energy>1e-8&&other>1e-8);
    printf("%d sound %02d energy %.7g independent %.7g\n",model,kind,energy,other);return energy;
}
int main(void){
    printf("COMPACT_STATE_BYTES 808=%zu 909=%zu union=%zu setup=%zu\n",sizeof(classic8_hit_t),sizeof(classic9_hit_t),sizeof(classic_hit_t),sizeof(classic_setup_t));
    for(int i=0;i<C8_COUNT;i++)test(8,i);
    double e[C9_COUNT];for(int i=0;i<C9_COUNT;i++)e[i]=test(9,i);
    const int base[]={C9_KICK,C9_SNARE,C9_CH,C9_RIDE,C9_CRASH};
    for(int i=0;i<5;i++)assert(fabs(e[C9_KICK2+i]-e[base[i]])>1e-5);
    // Sounding state is copied by the existing fade-tail retirement operation.
    classic_hit_t a,b;float x[32],y[32];classic9_start(&a.nine,&scratch,C9_RIDE,120,42,0,0);
    for(int i=0;i<12;i++)classic9_render(&a.nine,x,32);
    b=a;
    for(int i=0;i<100;i++){classic9_render(&a.nine,x,32);classic9_render(&b.nine,y,32);assert(!memcmp(x,y,sizeof x));}
    classic8_start(&a.eight,&scratch,C8_CYM,120,42,0,0);
    for(int i=0;i<12;i++)classic8_render(&a.eight,x,32);
    b=a;
    for(int i=0;i<100;i++){classic8_render(&a.eight,x,32);classic8_render(&b.eight,y,32);assert(!memcmp(x,y,sizeof x));}
    puts("PASS: 32 independent hit voicings, deterministic interleaving, distinct 909 variants and copyable fade tails");
}
