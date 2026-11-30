/* SPDX-License-Identifier: GPL-3.0-only
 * X0X/9W9/ER-99 voice kernels; see upstream notices. Five original variant
 * voicings added here, not claims of additional original TR-909 instruments.
 */
#include <stddef.h>
/* Target libc already provides these; no SDK C-library headers required. */
void *memset(void *, int, size_t);
int strcmp(const char *, const char *);
#define X0X_DRUM_TABLES_DEFINE
#include "classic_hit.h"
#include "drum909.c"
static const uint8_t c9_base[C9_COUNT]={DR_BD,DR_SD,DR_LT,DR_MT,DR_HT,DR_RS,DR_CP,DR_CH,DR_OH,DR_CR,DR_RD,DR_BD,DR_SD,DR_CH,DR_RD,DR_CR};
static void c9_pot(drum909_t *d,int voice,const char *name,int value)
{
    for(int i=0;i<drum909_nparams(voice);++i)if(!strcmp(drum909_param(voice,i)->name,name))drum909_set(d,voice,i,value);
}
void classic9_start(classic9_hit_t *h,classic_setup_t *scratch,unsigned kind,unsigned vel,uint32_t seed,const int8_t *pots,unsigned n)
{
    memset(h,0,sizeof *h);if(kind>=C9_COUNT||!vel)return;
    drum909_t *d=&scratch->nine;drum909_init(d);
    unsigned v=c9_base[kind];
    switch(kind){
    case C9_KICK2:c9_pot(d,v,"Decay",112);c9_pot(d,v,"Attack",4);c9_pot(d,v,"Pitch",32);break;
    case C9_SNARE2:c9_pot(d,v,"Tune",83);c9_pot(d,v,"Snappy",102);c9_pot(d,v,"Tone",102);c9_pot(d,v,"Decay",27);break;
    case C9_PEDAL:c9_pot(d,v,"Decay",28);c9_pot(d,v,"Tune",73);break;
    case C9_RIDE_BELL:c9_pot(d,v,"Tune",92);c9_pot(d,v,"Decay",44);break;
    case C9_SPLASH:c9_pot(d,v,"Tune",88);c9_pot(d,v,"Decay",44);break;
    default:break;
    }
    for(unsigned i=0;pots&&i<n&&i<(unsigned)drum909_nparams(v);++i){
        const x0x_param_t *p=drum909_param(v,i);
        if(pots[i]>=0&&strcmp(p->name,"Pan")&&strcmp(p->name,"Rev")&&strcmp(p->name,"Dly"))drum909_set(d,v,i,pots[i]);
    }
    drum909_trigger(d,v,(float)(vel>127?127:vel)/127.0f);
    h->kind=kind;h->base=v;h->active=1;h->noise=seed?seed:d->noise;
    switch(v){
    case DR_BD:case DR_SD:h->v.bt=d->bt[v];break;
    case DR_LT:case DR_MT:case DR_HT:h->v.tom.voice=d->tom[v-DR_LT];h->v.tom.shape=d->bt[v].shape;break;
    case DR_RS:h->v.rim=d->rim;break;case DR_CP:h->v.clap=d->clap;break;
    default:h->v.smp=d->smp[v-DR_CH];break;
    }
}
int classic9_render(classic9_hit_t *h,float *out,unsigned n)
{
    if(n>CLASSIC_BLOCK)n=CLASSIC_BLOCK;
    for(unsigned i=0;i<n;i++)out[i]=0;
    if(!h->active)return 0;
    d9_bus_t bus={0};bus.dry=out;
    if(h->base>=DR_CH){d9_render_smp(&h->v.smp,&bus,n);h->active=h->v.smp.mute>0&&h->v.smp.playing;return h->active;}
    /* A fresh one-shot is never retriggered; upstream's filter warm-up is
     * only needed for retriggered reused lanes. End-of-hit warm-up reads
     * the prefix but its result is discarded when this voice ends. */
    float nz[DR_NZ_HIST+CLASSIC_BLOCK]={0};
    for(unsigned i=0;i<n;++i)nz[DR_NZ_HIST+i]=d9_noise(&h->noise);
    const float *p=nz+DR_NZ_HIST;
    switch(h->base){
    case DR_BD:d9_render_bd(&h->v.bt,p,&bus,n);h->active=h->v.bt.mute>0;break;
    case DR_SD:d9_render_sd(&h->v.bt,p,&bus,n);h->active=h->v.bt.mute>0;break;
    case DR_LT:case DR_MT:case DR_HT:{
        d9_bt_t panel={0};panel.shape=h->v.tom.shape;
        d9_render_tom(&h->v.tom.voice,&panel,p,&bus,n);h->active=h->v.tom.voice.mute>0;break;}
    case DR_RS:d9_render_rim(&h->v.rim,p,&bus,n);h->active=h->v.rim.mute>0;break;
    default:d9_render_clap(&h->v.clap,p,&bus,n);h->active=h->v.clap.mute>0;break;
    }
    return h->active;
}
