/* SPDX-License-Identifier: GPL-3.0-only
 * Pad-centric panel preview. GLO retains the existing global settings / BT UI.
 * All kit edits are short, IRQ-protected updates; storage is deferred.
 */
#if FELUCCA_UNIFIED_DRUMS
static uint32_t irq_save(void);
static void irq_restore(uint32_t f);
static void ud_store_request(uint32_t op);
static uint8_t ud_store_status;
enum { UDUI_MAP,UDUI_MIX,UDUI_VEL,UDUI_FX,UDUI_EDIT,UDUI_SAVE };
static uint8_t ud_ui_active=1,ud_ui_page,ud_ui_pad,ud_ui_layer,ud_ui_sub,ud_ui_dirty=1;
static const uint8_t ud_ui_models[]={ENGI_DRUM,ENGI_DRUMLAB,ENGI_DRUMAC,ENGI_DRUMIND};
static const char *const ud_ui_model_names[]={"DRUM-X","DRUM-LAB","DRUM-AC","DRUM-IND"};
static const char *const ud_ui_sounds[4][12]={
    {"KICK","SNARE","CLAP","C-HAT","O-HAT","TOM","RIM","BELL","KICK 2","SNARE 2","O-HAT 2","TOM 2"},
    {"KICK","SNARE","HEAVY SNARE","CLAP","C-HAT","O-HAT","TOM","METAL","CRASH","NOISE TOM"},
    {"KICK","SNARE","CRASH","C-HAT","O-HAT","FLOOR TOM","LOW TOM","MID TOM","HIGH TOM","CLAP","RIDE BELL","RIDE SPLASH"},
    {"CLANG","ANVIL","METAL","SCRAPE","WHISTLE","SCREECH","BUZZ","LIGHTNING","ENGINE","WHOOSH","MOTOR","EXPLOSION"}
};
static uint32_t ud_ui_model(void){
    uint32_t e=ud_device.kit.pad[ud_ui_pad].layer[ud_ui_layer].model;
    for(uint32_t i=0;i<4;++i)if(ud_ui_models[i]==e)return i;
    return 0;
}
typedef struct{const char *name;uint8_t field;} ud_ui_control_t;
static const ud_ui_control_t ud_ui_map[]={{"MIDI NOTE",0},{"PAD ON",11},{"ENGINE",2},{"SOUND",3}};
static const ud_ui_control_t ud_ui_mix[]={{"LEVEL",4},{"PAN",5},{"PITCH",6},{"OFFSET",7}};
static const ud_ui_control_t ud_ui_vel[]={{"VEL MIN",9},{"VEL MAX",10},{"CURVE",8},{"LAYER ON",1}};
static const ud_ui_control_t ud_ui_fx[]={{"CHORUS",12},{"DELAY",13},{"REVERB",14},{"DIST",15}};
static const ud_ui_control_t ud_ui_x[]={
 {"MORPH",16},{"TUNE",17},{"TONE",18},{"DECAY",19},{"NOISE",20},{"FM ENV",21},{"FOLD",22},{"HANDS",25},
 {"OSC LAYER",41},{"OSC FB",42},{"METAL BP",43},{"KIT FB",44},{"WAVE",26},{"FILTER",27},{"SNAP",28},{"P MOD",29},
 {"DRIVE",30},{"A PITCH",31},{"A P MOD",32},{"A DECAY",33},{"A NOISE",34},{"A COLOR",35},{"B PITCH",36},{"B P MOD",37},
 {"B DECAY",38},{"B NOISE",39},{"B COLOR",40}
};
static const ud_ui_control_t ud_ui_lab[]={{"PITCH",16},{"SWEEP",17},{"BODY",18},{"SNAP",19},{"NOISE",20},{"TONE",21},{"DRIVE",22},{"WIRES",23},{"WEIGHT",24},{"METAL",25}};
static const ud_ui_control_t ud_ui_ac[]={{"TUNE",16},{"DAMP",17},{"BODY",18},{"HIT",19},{"WIRES",20},{"BRIGHT",21},{"METAL",22},{"RING",23}};
static const ud_ui_control_t ud_ui_ind[]={{"GRAIN",16},{"DECAY",17},{"WEIGHT",18},{"STRIKE",19},{"MOTION",20},{"AIR",21},{"CRUNCH",22},{"TAIL",23}};
static const ud_ui_control_t *ud_ui_fields(uint32_t *count)
{
    *count=4;
    switch(ud_ui_page){
    case UDUI_MAP:return ud_ui_map;case UDUI_MIX:return ud_ui_mix;case UDUI_VEL:return ud_ui_vel;case UDUI_FX:return ud_ui_fx;
    case UDUI_EDIT:switch(ud_ui_model()){
        case 0:*count=sizeof ud_ui_x/sizeof *ud_ui_x;return ud_ui_x;
        case 1:*count=sizeof ud_ui_lab/sizeof *ud_ui_lab;return ud_ui_lab;
        case 2:return *count=8,ud_ui_ac;default:return *count=8,ud_ui_ind;
    }
    default:*count=0;return ud_ui_map;
    }
}
static void ud_ui_change(uint32_t f,int32_t delta)
{
    int32_t old=ud_get(&ud_device,ud_ui_pad,ud_ui_layer,f),v=old+delta;
    if(f==2)v=ud_ui_models[clamp((int32_t)ud_ui_model()+delta,0,3)];
    if(f==1||f==11)v=clamp(v,0,1);
    if(f==3)v=clamp(v,0,ud_ui_model()==1?9:11);
    uint32_t lock=irq_save();ud_set(&ud_device,ud_ui_pad,ud_ui_layer,f,v);irq_restore(lock);
    if(f==2)ud_ui_sub=0;
    ud_ui_dirty=1;
}
static int ud_ui_input(uint32_t pressed)
{
#define UDP(b) (pressed&(1u<<panel.btn[b]))
    if((fm1_in.buttons&(1u<<panel.btn[B_GLO]))&&UDP(B_OCTDN)){panic_all_req=1;ud_ui_dirty=1;return 1;}
    if(UDP(B_GLO)&&ud_ui_active){ud_ui_active=0;ui.force=1;return 0;}
    if(!ud_ui_active&&!UDP(B_HOME))return 0;
    if(UDP(B_HOME)||UDP(B_EDIT)||UDP(B_FX)||UDP(B_ENV)||UDP(B_LFO)||UDP(B_SAVE)){
        uint32_t was=ud_ui_active;ud_ui_active=1;
        if(UDP(B_HOME))ud_ui_page=UDUI_MAP;
        else if(UDP(B_ENV))ud_ui_page=UDUI_MIX;
        else if(UDP(B_LFO))ud_ui_page=UDUI_VEL;
        else if(UDP(B_FX))ud_ui_page=UDUI_FX;
        else if(UDP(B_SAVE))ud_ui_page=UDUI_SAVE;
        else{
            uint32_t count;
            if(was&&ud_ui_page==UDUI_EDIT){ud_ui_fields(&count);ud_ui_sub=(uint8_t)((ud_ui_sub+1)%((count+3)/4));}
            else{ud_ui_page=UDUI_EDIT;ud_ui_sub=0;}
        }
        ud_ui_dirty=1;
    }
    if(!ud_ui_active)return 0;
    kb_mask=perf_mask=fx_lock_on=0;song.grid=0;
    int32_t d=panel_enc(EN_SELECT);
    if(d){ud_ui_pad=clamp((int32_t)ud_ui_pad+d,0,15);ud_ui_sub=0;ud_ui_dirty=1;}
    d=panel_enc(EN_ALGO);
    if(d){ud_ui_layer=clamp((int32_t)ud_ui_layer+d,0,1);ud_ui_sub=0;ud_ui_dirty=1;}
    uint32_t count;const ud_ui_control_t *fields=ud_ui_fields(&count);
    d=panel_enc(EN_PRESET);
    if(d&&ud_ui_page==UDUI_EDIT){ud_ui_sub=clamp((int32_t)ud_ui_sub+d,0,(int32_t)((count+3)/4)-1);ud_ui_dirty=1;}
    if(ud_ui_page==UDUI_SAVE){
        if(UDP(B_PLAY))ud_store_request(1);
        if(UDP(B_REC))ud_store_request(2);
    }
    for(uint32_t k=0;k<4;++k){
        d=panel_enc(EN_K1+k);
        uint32_t i=k+(ud_ui_page==UDUI_EDIT?4u*ud_ui_sub:0);
        if(d&&i<count)ud_ui_change(fields[i].field,d);
    }
    if(pressed)ud_ui_dirty=1;
    return 1;
#undef UDP
}
static const char *ud_ui_value(char *b,uint32_t field,int32_t v)
{
    if(field==1||field==11)return v?"ON":"OFF";
    if(field==2)return ud_ui_model_names[ud_ui_model()];
    if(field==3)return ud_ui_sounds[ud_ui_model()][clamp(v,0,11)];
    if(field==8){static const char *const s[]={"LINEAR","SOFT","HARD","FIXED"};return s[clamp(v,0,3)];}
    fmt_int(b,v);if(field>=12&&field<=15)str_cpy(b+str_len(b),"%",2);
    return b;
}
static void ud_ui_draw(void)
{
    static uint8_t status=255;
    if(status!=ud_store_status){status=ud_store_status;ud_ui_dirty=1;}
    if(!ud_ui_dirty&&!ui.force)return;
    ud_ui_dirty=0;ui.force=0;
    const uint16_t orange=0xFCC0,white=0xFFFF,black=0;
    char b[32],v[24];uint32_t count,model=ud_ui_model();
    const ud_layer_t *l=&ud_device.kit.pad[ud_ui_pad].layer[ud_ui_layer];
    static const char *const pages[]={"PAD MAP","LAYER MIX","VELOCITY","LAYER FX","SYNTH EDIT","KIT STORAGE"};
    lcd_fill(0,0,240,240,black);
    str_cpy(b,"PAD ",sizeof b);fmt_int(b+4,ud_ui_pad+1);str_cpy(b+str_len(b),ud_ui_layer?" / B":" / A",5);
    draw_text_line(0,5,240,&AF_L,b,orange,black,1);
    draw_text_line(0,30,240,&AF_M,ud_ui_model_names[model],white,black,1);
    draw_text_line(0,51,240,&AF_M,ud_ui_sounds[model][l->kind],white,black,1);
    const ud_ui_control_t *fields=ud_ui_fields(&count);
    if(ud_ui_page==UDUI_SAVE){
        static const char *const states[]={"READY","WAITING FOR SILENCE","SAVED","LOADED","NO SAVED KIT","STORAGE ERROR","FOREIGN DATA - BLOCKED"};
        draw_text_line(0,91,240,&AF_M,"PLAY: SAVE KIT",white,black,1);
        draw_text_line(0,126,240,&AF_M,"REC: LOAD KIT",white,black,1);
        draw_text_line(0,174,240,&AF_S,states[status<7?status:0],orange,black,1);
    }else for(uint32_t k=0;k<4;++k){
        uint32_t i=k+(ud_ui_page==UDUI_EDIT?4u*ud_ui_sub:0),x=(k%2)*120,y=78+(k/2)*64;
        if(i>=count)continue;
        draw_text_line(x,y,120,&AF_S,fields[i].name,orange,black,1);
        const char *s=ud_ui_value(v,fields[i].field,ud_get(&ud_device,ud_ui_pad,ud_ui_layer,fields[i].field));
        draw_text_line(x,y+20,120,&AF_M,s,white,black,1);
    }
    str_cpy(b,pages[ud_ui_page],sizeof b);
    if(ud_ui_page==UDUI_EDIT){str_cpy(b+str_len(b)," ",2);fmt_int(b+str_len(b),ud_ui_sub+1);str_cpy(b+str_len(b),"/",2);fmt_int(b+str_len(b),(count+3)/4);}
    draw_text_line(0,214,240,&AF_M,b,orange,black,1);
}
#endif
