/* SPDX-License-Identifier: GPL-3.0-only
 * Clean transition from legacy instrument storage. Only the kit/project
 * owner ranges and two marker sectors are retired. Settings (including
 * BLE pairing extension), current kit, OTA, loader and reserve untouched.
 * A/B marker committed last. Same-layout updates never format.
 */
#if FELUCCA_UNIFIED_DRUMS && FELUCCA_FLASH
#define UDLM_BASE 0xD6000u
#define UDLM_MAGIC 0x314D4455u /* UDM1 */
typedef struct {uint32_t magic,version,kits,record,banks,project_base,crc;} udlm_t;
static int udlm_valid(uint32_t copy)
{
    udlm_t h;
    return !st_read(UDLM_BASE+copy*ST_SECTOR,&h,sizeof h)&&
        h.magic==UDLM_MAGIC&&h.version==1&&h.kits==UDL_SLOTS&&h.record==UDL_REC&&
        h.banks==UDL_BANKS&&h.project_base==UDL_PROJ_BASE&&h.crc==st_crc32(&h,sizeof h-4u);
}
/* 1 blank, 0 occupied, -1 read error. Read all pages even if occupied. */
static int udlm_blank(uint32_t address)
{
    uint8_t page[256];int blank=1;
    for(uint32_t off=0;off<ST_SECTOR;off+=sizeof page){
        if(st_read(address+off,page,sizeof page))return -1;
        for(uint32_t i=0;i<sizeof page;++i)if(page[i]!=255)blank=0;
    }
    return blank;
}
static int udlm_clear(uint32_t address)
{
    int b=udlm_blank(address);
    if(b<0)return 1;
    if(!b&&(st_erase(address)||udlm_blank(address)!=1))return 1;
    fm1_wdt_feed();return 0;
}
static int udlm_commit(uint32_t copy)
{
    uint32_t address=UDLM_BASE+copy*ST_SECTOR;
    udlm_t h={UDLM_MAGIC,1,UDL_SLOTS,UDL_REC,UDL_BANKS,UDL_PROJ_BASE,0};
    h.crc=st_crc32(&h,sizeof h-4u);
    return udlm_clear(address)||st_prog(address,&h,sizeof h)||!udlm_valid(copy);
}
static uint32_t udlm_bank_id(uint32_t i){return i==UDL_BANKS?UDL_PROJECT_BANK_ID:i;}
static int ud_layout_boot(void)
{
    ud_layout_ready=0;udl_io=0;
    if(udlm_valid(0)||udlm_valid(1)){ud_layout_ready=1;return 0;}
    /* Read the entire owned region before the first erase. Adopt compatible
     * prototype banks; mixed foreign/new data is never auto-overwritten. */
    uint32_t new_data=0;
    for(uint32_t i=0;i<=UDL_BANKS;++i){
        uint32_t bank=udlm_bank_id(i);
        for(uint32_t c=0;c<2;++c){
            uint32_t address=udl_address(bank,c),magic;
            if(st_read(address,&magic,sizeof magic)||udlm_blank(address)<0)return 1;
            new_data|=magic==UDL_MAGIC||magic==UDP_MAGIC;
            fm1_wdt_feed();
        }
    }
    for(uint32_t c=0;c<2;++c){
        uint32_t magic;if(st_read(UDLM_BASE+c*ST_SECTOR,&magic,4)||udlm_blank(UDLM_BASE+c*ST_SECTOR)<0)return 1;
        new_data|=magic==UDLM_MAGIC;
    }
    if(new_data){
        for(uint32_t i=0;i<=UDL_BANKS;++i){
            uint32_t bank=udlm_bank_id(i),seq;int copy;
            if(udl_read_bank(bank,&copy,&seq))return 1;
            fm1_wdt_feed();
        }
    }
    udl_io=2;
    int rc=0;
    if(!new_data)for(uint32_t i=0;i<=UDL_BANKS&&!rc;++i){
        uint32_t bank=udlm_bank_id(i);
        for(uint32_t c=0;c<2&&!rc;++c)rc=udlm_clear(udl_address(bank,c));
    }
    if(!rc)rc=udlm_commit(0);
    if(!rc)rc=udlm_commit(1);
    udl_io=0;
    if(rc)return 1;
    ud_layout_ready=1;return 0;
}
#endif
