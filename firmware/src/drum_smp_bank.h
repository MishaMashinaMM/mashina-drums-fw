/* SPDX-License-Identifier: GPL-3.0-only
 * DRUM-SMP isolated storage proof of concept. NOT wired to the device.
 * All offsets are physical flash offsets, except logical bank positions.
 * Four variable-length signed 8-bit PCM samples in two 32 KiB banks.
 * No changes to existing kit/project/performance records or layout marker.
 */
#ifndef DRUM_SMP_BANK_H
#define DRUM_SMP_BANK_H
#include <stdint.h>
#ifndef SMP_FREESTANDING
#include <string.h>
#endif
#define SMP_SECTOR 4096u
#define SMP_PAGE 256u
#define SMP_BANK_BYTES (8u*SMP_SECTOR)
#define SMP_DATA_BYTES (SMP_BANK_BYTES-SMP_PAGE)
#define SMP_SLOTS 4u
/* A is contiguous; B uses only retired, loader-protected DRUMS sectors.
 * Keep the legacy companion sector at the end of B, not in A.
 * These ranges require separate, explicit ownership approval before use. */
static const uint32_t smp_sectors[2][8]={
    {0x97000u,0x98000u,0x99000u,0x9A000u,0x9B000u,0x9C000u,0x9D000u,0x9E000u},
    {0xDC000u,0xDD000u,0xDE000u,0xDF000u,0xE5000u,0xE6000u,0xE7000u,0x9F000u}
};
static inline uint32_t smp_address(unsigned bank,uint32_t logical)
{
    return bank<2u&&logical<SMP_BANK_BYTES?
        smp_sectors[bank][logical/SMP_SECTOR]+logical%SMP_SECTOR:UINT32_MAX;
}
typedef struct {
    int (*read)(void *,uint32_t,void *,uint32_t);
    int (*erase)(void *,uint32_t);
    int (*program)(void *,uint32_t,const void *,uint32_t);
    void *ctx;
} smp_io_t;
typedef int (*smp_source_t)(void *,uint32_t,uint8_t *,uint32_t);
enum {SMP_OK,SMP_INVALID,SMP_IO,SMP_EMPTY,SMP_OWNERSHIP};
static inline uint32_t smp_get32(const uint8_t *p)
{
    return (uint32_t)p[0]|(uint32_t)p[1]<<8|(uint32_t)p[2]<<16|(uint32_t)p[3]<<24;
}
static inline void smp_put32(uint8_t *p,uint32_t v)
{
    for(unsigned i=0;i<4;i++)p[i]=(uint8_t)(v>>(i*8u));
}
static inline uint32_t smp_crc_add(uint32_t c,const uint8_t *p,uint32_t n)
{
    while(n--){c^=*p++;for(unsigned k=0;k<8;k++)c=(c>>1)^((0u-(c&1u))&0xEDB88320u);}
    return c;
}
/* Header: magic, version, sequence, total bytes, payload CRC; 4 x
 * (offset, length, rate, name[16], reserved[4]); zero padding; CRC at 252.
 * Offsets relative to packed payload, with no holes or unused audio bytes.
 * Empty slots retain an all-zero descriptor. */
#define SMP_DESC 20u
#define SMP_DESC_BYTES 32u
static inline int smp_metadata_valid(const uint8_t *h)
{
    uint32_t used=smp_get32(h+12),next=0;
    if(used>SMP_DATA_BYTES)return 0;
    for(unsigned i=0;i<SMP_SLOTS;i++){
        const uint8_t *d=h+SMP_DESC+i*SMP_DESC_BYTES;
        uint32_t off=smp_get32(d),len=smp_get32(d+4),rate=smp_get32(d+8);
        if(!len){for(unsigned j=0;j<SMP_DESC_BYTES;j++)if(d[j])return 0;continue;}
        if(off!=next||len>used-next||(rate!=16000u&&rate!=22050u&&rate!=32000u))return 0;
        int named=0,ended=0;
        for(unsigned j=12;j<28;j++){
            unsigned c=d[j];if(!c){ended=1;continue;}
            if(ended||c<32u||c>126u)return 0;
            if(c!=' ')named=1;
        }
        if(!named||smp_get32(d+28))return 0;
        next+=len;
    }
    for(unsigned j=SMP_DESC+SMP_SLOTS*SMP_DESC_BYTES;j<252;j++)if(h[j])return 0;
    return next==used;
}
/* Never read across a physical sector boundary; bank B is segmented. */
static inline int smp_read(const smp_io_t *io,unsigned bank,uint32_t pos,void *dest,uint32_t n)
{
    uint8_t *p=dest;
    if(bank>=2u||pos>SMP_BANK_BYTES||n>SMP_BANK_BYTES-pos)return SMP_INVALID;
    while(n){
        uint32_t count=SMP_SECTOR-pos%SMP_SECTOR;if(count>n)count=n;
        if(io->read(io->ctx,smp_address(bank,pos),p,count))return SMP_IO;
        pos+=count;p+=count;n-=count;
    }
    return SMP_OK;
}
static inline int smp_valid(const smp_io_t *io,unsigned bank,uint8_t *h)
{
    uint8_t page[SMP_PAGE];
    if(smp_read(io,bank,0,h,SMP_PAGE)||memcmp(h,"SMP1",4)||smp_get32(h+4)!=1u||
       smp_get32(h+252)!=~smp_crc_add(~0u,h,252)||!smp_metadata_valid(h))return 0;
    uint32_t used=smp_get32(h+12),crc=~0u;
    for(uint32_t off=0;off<used;){
        uint32_t n=used-off;if(n>SMP_PAGE)n=SMP_PAGE;
        if(smp_read(io,bank,SMP_PAGE+off,page,n))return 0;
        crc=smp_crc_add(crc,page,n);off+=n;
    }
    return ~crc==smp_get32(h+16);
}
/* Read-only selection; no automatic formatting or erasing on boot. */
static inline int smp_current(const smp_io_t *io,uint8_t *h)
{
    uint8_t b[SMP_PAGE];
    int aok=smp_valid(io,0,h),bok=smp_valid(io,1,b);
    if(!aok&&!bok)return -1;
    uint32_t a=aok?smp_get32(h+8):0,bs=bok?smp_get32(b+8):0;
    if(bok&&(!aok||(bs!=a&&bs-a<0x80000000u))){memcpy(h,b,SMP_PAGE);return 1;}
    return 0;
}
/* Prototype streaming commit. Metadata must be checked before erase.
 * Caller must hold the device's storage lock and silence audio for I/O.
 * For the first initialization ONLY, require separate approval to reclaim
 * obsolete sectors. A failed first initialization can be explicitly retried.
 * A valid old generation remains intact on every subsequent update.
 * Source provides bytes sequentially and can read unchanged samples from
 * the active bank. It MUST NOT reference the bank being erased.
 * expected_crc is independently supplied by the sender.
 * Full-size buffering in RAM is deliberately not required. */
static inline int smp_commit(const smp_io_t *io,const uint8_t *metadata,
                             smp_source_t source,void *source_ctx,
                             uint32_t expected_crc,int approve_first)
{
    uint8_t h[SMP_PAGE],previous[SMP_PAGE],page[SMP_PAGE];
    memcpy(h,metadata,SMP_PAGE);
    if(!smp_metadata_valid(h))return SMP_INVALID;
    int cur=smp_current(io,previous);
    if(cur<0&&!approve_first)return SMP_OWNERSHIP;
    unsigned to=cur==0?1u:0u;
    uint32_t used=smp_get32(h+12),crc=~0u;
    if(used&&!source)return SMP_INVALID;
    /* Preflight complete incoming payload before destructive operations.
     * This also verifies the source is replayable and checks its checksum. */
    for(uint32_t off=0;off<used;){
        uint32_t n=used-off;if(n>SMP_PAGE)n=SMP_PAGE;
        if(source(source_ctx,off,page,n))return SMP_IO;
        crc=smp_crc_add(crc,page,n);off+=n;
    }
    if(~crc!=expected_crc)return SMP_INVALID;
    memcpy(h,"SMP1",4);smp_put32(h+4,1u);
    smp_put32(h+8,cur<0?1u:smp_get32(previous+8)+1u);
    smp_put32(h+16,expected_crc);smp_put32(h+252,~smp_crc_add(~0u,h,252));
    for(unsigned s=0;s<8;s++)if(io->erase(io->ctx,smp_sectors[to][s]))return SMP_IO;
    crc=~0u;
    for(uint32_t off=0;off<used;){
        uint32_t n=used-off;if(n>SMP_PAGE)n=SMP_PAGE;
        if(source(source_ctx,off,page,n))return SMP_IO;
        crc=smp_crc_add(crc,page,n);
        if(io->program(io->ctx,smp_address(to,SMP_PAGE+off),page,n))return SMP_IO;
        off+=n;
    }
    if(~crc!=expected_crc)return SMP_INVALID;
    /* Verify all audio bytes before making the new generation visible. */
    crc=~0u;
    for(uint32_t off=0;off<used;){
        uint32_t n=used-off;if(n>SMP_PAGE)n=SMP_PAGE;
        if(smp_read(io,to,SMP_PAGE+off,page,n))return SMP_IO;
        crc=smp_crc_add(crc,page,n);off+=n;
    }
    if(~crc!=expected_crc)return SMP_IO;
    if(io->program(io->ctx,smp_address(to,0),h,SMP_PAGE))return SMP_IO;
    if(!smp_valid(io,to,previous)||memcmp(previous,h,SMP_PAGE))return SMP_IO;
    return SMP_OK;
}
#endif
