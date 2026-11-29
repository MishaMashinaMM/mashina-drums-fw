/* SPDX-License-Identifier: GPL-3.0-only
 * Current kit: previously unassigned DA000/DB000 A/B sectors.
 * Existing hardware write gate and header-last transaction remain in force.
 * Never automatically erase foreign or unknown data.
 */
#if FELUCCA_UNIFIED_DRUMS
static uint8_t ud_store_req,ud_store_status;
enum { UDS_IDLE,UDS_WAIT,UDS_SAVED,UDS_LOADED,UDS_EMPTY,UDS_ERROR,UDS_FOREIGN };
static void ud_store_request(uint32_t op){ud_store_req=(uint8_t)op;ud_store_status=UDS_WAIT;}
#if FELUCCA_FLASH
static uint8_t ud_store_wire[UD_KIT_WIRE];
static ud_kit_t ud_store_stage;
static int ud_store_erased(uint32_t copy)
{
    uint8_t b[128];
    for(uint32_t off=0;off<ST_SECTOR;off+=sizeof b){
        if(st_read(st_sector(OBJ_UD_KIT,copy)+off,b,sizeof b))return 0;
        for(uint32_t i=0;i<sizeof b;++i)if(b[i]!=255)return 0;
    }
    return 1;
}
static int ud_store_owned(uint32_t copy)
{
    st_hdr_t h;uint8_t magic[4];
    if(!st_head(OBJ_UD_KIT,copy,&h))return 1;
    if(st_read(st_sector(OBJ_UD_KIT,copy)+ST_PAYLOAD_OFF,magic,4))return 0;
    return !memcmp(magic,"UDK1",4)||!memcmp(magic,"UDK2",4);
}
static void ud_store_load(void)
{
    int n=flash_ok?st_load(OBJ_UD_KIT,ud_store_wire,sizeof ud_store_wire):-1;
    if(n<0){ud_store_status=UDS_EMPTY;return;}
    if(ud_kit_decode(&ud_store_stage,ud_store_wire,(uint32_t)n)){ud_store_status=UDS_ERROR;return;}
    uint32_t f=irq_save();ud_panic(&ud_device);ud_device.kit=ud_store_stage;irq_restore(f);
    ud_store_status=UDS_LOADED;
}
static void ud_store_save(void)
{
    if(!flash_ok){ud_store_status=UDS_ERROR;return;}
    st_hdr_t h;
    int cur=st_current(OBJ_UD_KIT,&h),to=cur==0?1:0;
    for(uint32_t copy=0;copy<2;++copy){
        if((int)copy!=cur&&!ud_store_erased(copy)&&!ud_store_owned(copy)){
            ud_store_status=UDS_FOREIGN;return;
        }
    }
    if(cur<0&&!ud_store_erased(0)&&ud_store_erased(1))to=1;
    uint32_t f=irq_save();memcpy(ud_store_wire+12,&ud_device.kit,UD_KIT_PAYLOAD);irq_restore(f);
    memcpy(ud_store_wire,"UDK2",4);ud_put32(ud_store_wire+4,UD_KIT_PAYLOAD);
    ud_put32(ud_store_wire+8,ud_crc(ud_store_wire+12,UD_KIT_PAYLOAD));
    if(cur>=0&&h.len==UD_KIT_WIRE&&!memcmp(st_buf,ud_store_wire,UD_KIT_WIRE)){
        ud_store_status=UDS_SAVED;return;
    }
    ud_store_status=st_save_to(OBJ_UD_KIT,ud_store_wire,UD_KIT_WIRE,to)?UDS_ERROR:UDS_SAVED;
}
static void ud_store_boot(void){ud_store_load();}
static void ud_store_poll(void)
{
    if(!ud_store_req||fm1_in.buttons||fm1_in.notes||ud_awake(&ud_device)||mi_r!=mi_w)return;
    uint32_t op=ud_store_req;ud_store_req=0;
    if(op==1)ud_store_save();else if(op==2)ud_store_load();
}
#else
static void ud_store_boot(void){}
static void ud_store_poll(void){if(ud_store_req){ud_store_req=0;ud_store_status=UDS_ERROR;}}
#endif
#endif
