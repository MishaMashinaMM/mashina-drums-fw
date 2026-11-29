/* SPDX-License-Identifier: GPL-3.0-only */
#define main hostsim_main
#include "hostsim.c"
#undef main
#include "../firmware/src/unified_drums.c"

static ud_machine_t d;
static uint64_t energy(const int32_t *x){uint64_t e=0;for(uint32_t i=0;i<CTL;++i)e+=x[i]<0?-(int64_t)x[i]:x[i];return e;}
static int check(int ok,const char *s){printf("%s: %s\n",ok?"PASS":"FAIL",s);return !ok;}
int main(void){
    const uint8_t models[]={ENGI_DRUM,ENGI_DRUMLAB,ENGI_DRUMAC,ENGI_DRUMIND};
    int32_t l[CTL],r[CTL];int bad=0;
    for(uint32_t a=0;a<4;++a)for(uint32_t b=0;b<4;++b){
        ud_init(&d);
        ud_pad_t *p=&d.kit.pad[0];
        ud_layer_init(&p->layer[0],models[a],0);
        ud_layer_init(&p->layer[1],models[b],0);
        p->layer[0].pan=-64;p->layer[1].pan=64;p->layer[1].delay=10;
        if(ud_hit(&d,36,110)!=2)return 2;
        uint64_t el=0,er=0;
        uint32_t delay=(FS*10u/1000u+CTL-1)/CTL;
        for(uint32_t i=0;i<delay;++i){ud_render(&d,l,r);el+=energy(l);er+=energy(r);}
        bad+=check(el>0&&!er,"A sounds left before independent B delay");
        er=0;for(uint32_t i=0;i<40;++i){ud_render(&d,l,r);er+=energy(r);}
        bad+=check(er>0,"B sounds right after delay");
        ud_panic(&d);bad+=check(!ud_render(&d,l,r)&&!energy(l)&&!energy(r),"panic clears both");
    }
    ud_init(&d);ud_layer_t *a=&d.kit.pad[0].layer[0],*b=&d.kit.pad[0].layer[1];
    ud_layer_init(a,ENGI_DRUMLAB,DLAB_KICK);ud_layer_init(b,ENGI_DRUMLAB,DLAB_KICK);
    a->patch.lab.pitch=12;b->patch.lab.pitch=85;a->vmax=63;b->vmin=64;
    bad+=check(ud_hit(&d,36,40)==1&&d.voice[0].cfg.patch.lab.pitch==12,"low-velocity A with independent patch");
    bad+=check(ud_hit(&d,36,100)==1&&d.voice[1].cfg.patch.lab.pitch==85,"high-velocity B with independent patch");
    a->patch.lab.pitch=50;bad+=check(d.voice[0].cfg.patch.lab.pitch==12,"edit cannot modify active voice snapshot");
    b->enabled=0;bad+=check(!ud_hit(&d,36,100),"disabled B");
    ud_init(&d);for(uint32_t p=0;p<UD_PADS;++p)ud_hit(&d,d.kit.pad[p].note,100);
    bad+=check(d.stolen==UD_PADS-UD_VOICES,"bounded voice pool");
    ud_init(&d);for(uint32_t p=0;p<UD_VOICES;++p)ud_hit(&d,d.kit.pad[p].note,100);
    ud_render(&d,l,r);
    ud_hit(&d,d.kit.pad[12].note,100);
    bad+=check(d.tail[0].active&&d.tail[0].fade==UD_FADE_BLOCKS,"stolen hit retains bounded fade tail");
    for(uint32_t n=0;n<UD_FADE_BLOCKS;++n)ud_render(&d,l,r);
    bad+=check(!d.tail[0].active,"fade tail expires in six blocks");
    ud_panic(&d);bad+=check(!ud_render(&d,l,r),"panic also clears fade tails");
    ud_init(&d);
    ud_set(&d,0,1,2,ENGI_DRUMIND);ud_set(&d,0,1,5,32);ud_set(&d,0,1,16,91);
    ud_set(&d,15,0,2,ENGI_DRUMLAB);ud_set(&d,15,0,3,DLAB_CRASH);
    static uint8_t wire[UD_KIT_WIRE],original[UD_KIT_WIRE];
    ud_kit_save(&d,wire);memcpy(original,wire,sizeof wire);
    ud_init(&d);
    bad+=check(!ud_kit_load(&d,wire,sizeof wire),"portable kit imports");
    ud_kit_save(&d,wire);
    bad+=check(!memcmp(original,wire,sizeof wire),"kit roundtrip byte exact");
    wire[20]^=1;
    bad+=check(ud_kit_load(&d,wire,sizeof wire)==1,"corrupt checksum rejected");
    ud_kit_save(&d,wire);
    bad+=check(!memcmp(original,wire,sizeof wire),"failed import leaves kit intact");
    wire[12]=255;ud_put32(wire+8,ud_crc(wire+12,UD_KIT_PAYLOAD));
    bad+=check(ud_kit_load(&d,wire,sizeof wire)==2,"valid CRC but invalid MIDI note rejected");
    printf("Prototype: %u pads, %u layer configurations, %u bytes kit, %u bytes machine\n",UD_PADS,UD_PADS*2,(unsigned)sizeof(ud_kit_t),(unsigned)sizeof(ud_machine_t));
    return !!bad;
}
