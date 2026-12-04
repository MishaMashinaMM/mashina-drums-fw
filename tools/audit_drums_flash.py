#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Size probes, NOT production code. Never package or flash these builds.
Every change is local to a fresh CI checkout; compare against same baseline."""
import sys, os, re, json, zlib
from pathlib import Path
import build as b
import lz4blk
variant=sys.argv[1]
assert variant in ("baseline","ui-only","mutate-only","legacy-flags","no-test-audio","combined","lean","packed","lean-packed","half-packed","half-lean-packed")
def patch(file,old,new):
    p=b.FW/"src"/file
    s=p.read_text()
    assert s.count(old)==1,(file,old)
    p.write_text(s.replace(old,new))
if variant in ("ui-only","combined"):
    # Unified UI's active flag is initialized to 1 and never written to 0.
    # Explicit compile-time bypass reveals inherited fallback's linked cost.
    patch("ui_input.c","        if(ud_ui_input(pressed))return;","        (void)ud_ui_input(pressed);return;")
    patch("ui_draw.c","    if(ud_ui_active){ud_ui_draw();scr_shown();return;}","    ud_ui_draw();scr_shown();return;")
if variant in ("mutate-only","combined","lean","lean-packed","half-packed","half-lean-packed"):
    patch("main.c","        mutate_poll();","        /* audit: legacy melodic mutation scheduler omitted */")
if variant in ("legacy-flags","combined"):
    # Size-only experiment: current guard coupling must be refactored before
    # removal; do not infer that a linked image has safe storage semantics.
    for flag in ("FELUCCA_LIB96","FELUCCA_LIB32","FELUCCA_LIB32_WRITE",
                 "FELUCCA_PROJECT_REFS","FELUCCA_PROJECT_REFS_WRITE",
                 "FELUCCA_PROJECT_REFS_FORMAT","FELUCCA_CLEAN_INSTALL_LAYOUT",
                 "FELUCCA_PUBLIC_LAYOUT"):
        os.environ[flag]="0"
if variant in ("no-test-audio","lean","lean-packed","half-lean-packed"):
    patch("unified_store.c",'#include "drum_smp_test_defaults.h"',"/* audit: no embedded audition fallback */")
    patch("unified_store.c","    uint32_t sectors=sizeof ud_smp_test_defaults/SMP_SECTOR;\n    for(unsigned i=0;i<8;i++)ptr[i]=ud_smp_test_defaults+(i<sectors?i:0u)*SMP_SECTOR;\n    smp_play_bind(&ud_smp_bank,ud_smp_test_defaults,ptr);","    memset(&ud_smp_bank,0,sizeof ud_smp_bank);")

half=variant in ("half-packed","half-lean-packed")
if half:
    patch("unified_library.c","#define UDL_BANKS 22u","#define UDL_BANKS 11u")
    patch("unified_library.c","#define UDL_USER 32u","#define UDL_USER 16u")
    patch("unified_library.c","#define UDL_LIBRARY 32u","#define UDL_LIBRARY 16u")
    patch("unified_library.c",'==0xCC000u,"kit reservation"','==0xB6000u,"kit reservation"')
    patch("unified_library.c","ud_ui_meta_scan>=26","ud_ui_meta_scan>=15")
    patch("unified_library.c","bank=i<22?i:UDL_PROJECT_BANK_ID+i-22","bank=i<11?i:UDL_PROJECT_BANK_ID+i-11")
    patch("unified_library.c","if(i<22)for(uint32_t j=0;j<3&&i*3+j<64;++j)","if(i<11)for(uint32_t j=0;j<3&&i*3+j<32;++j)")
    patch("unified_library.c","(i-22)*UDL_PROJ_HALF","(i-11)*UDL_PROJ_HALF")
    patch("unified_layout.c","#define UDLM_COMPAT 6u","#define UDLM_COMPAT 7u")
    patch("unified_drums.c","ud_range(off,n,0xA0000u,0xCC000u)","ud_range(off,n,0xA0000u,0xB6000u)")
    p=b.FW/"src"/"unified_ui.c"
    u=p.read_text()
    replacements={
        "ud_ui_kit_used[64]":"ud_ui_kit_used[32]",
        "ud_ui_kit_names[64]":"ud_ui_kit_names[32]",
        "ref>64":"ref>32",
        "ref<=64":"ref<=32",
        'ref<=32?"USER ':'ref<=16?"USER ',
        "UDSV_USER?31:ud_ui_save_mode==UDSV_PRESETS?63":"UDSV_USER?15:ud_ui_save_mode==UDSV_PRESETS?31",
        "ud_ui_slot+d,0,31":"ud_ui_slot+d,0,15",
        "ud_ui_browse+d,0,63":"ud_ui_browse+d,0,31",
        "ud_ui_browse+d*(k?32:1),0,63":"ud_ui_browse+d*(k?16:1),0,31",
        "for(uint32_t k=0;k<32;++k){\n            uint32_t x=3+(k%4)*60":"for(uint32_t k=0;k<16;++k){\n            uint32_t x=3+(k%4)*60",
        'ud_ui_browse<32?"USER"':'ud_ui_browse<16?"USER"',
        "if(first>54)first=54":"if(first>22)first=22",
        'i<32?"USER":"LIBRARY"':'i<16?"USER":"LIBRARY"',
        "ud_ui_meta_scan<26":"ud_ui_meta_scan<15",
    }
    for old,new in replacements.items():
        assert old in u,old
        u=u.replace(old,new)
    p.write_text(u)
    print("AUDIT_KIT_STORAGE",11*2*4096,"RECOVERED",11*2*4096,"START",hex(0xB6000),"END",hex(0xCC000))

if variant in ("packed","lean-packed","half-packed","half-lean-packed"):
    import subprocess, tempfile
    p=b.FW/"src"/"unified_factory.h"
    src=p.read_text()
    head=src[:src.index("_Static_assert")]+"\n#endif\n"
    with tempfile.TemporaryDirectory() as tmp:
        c=Path(tmp)/"dump.c"; exe=Path(tmp)/"dump"
        c.write_text("#include <stdint.h>\n#include <stdio.h>\n#define UD_CLASSIC 1\n"+head+
            "\nint main(void){return fwrite(udf_kits,1,sizeof udf_kits,stdout)!=sizeof udf_kits;}\n")
        subprocess.run(["cc","-O2",str(c),"-o",str(exe)],check=True)
        raw=subprocess.check_output([str(exe)])
    assert len(raw)==32*608
    count=16 if half else 32
    raw=raw[:count*608]
    if half:
        # Keep the first sixteen original recipes for this measurement only.
        a=src.index("static const char udf_names[32][17]")
        z=src.index("};",a)+2
        lines=src[a:z].splitlines()
        assert len(lines)==34
        src=src[:a]+"\n".join([lines[0].replace("[32]","[16]")]+lines[1:17]+["};"])+src[z:]
    blocks=[lz4blk.compress(raw[i:i+608]) for i in range(0,len(raw),608)]
    for i,x in enumerate(blocks): assert lz4blk.decompress(x)==raw[i*608:(i+1)*608]
    packed=b"".join(blocks)
    offsets=[0]
    for x in blocks: offsets.append(offsets[-1]+len(x))
    assert offsets[-1]<65536
    decoder=r"""
static int udf_expand(uint32_t i,udf_layer_t dst[16][2]){
    const uint8_t *s=udf_packed+udf_offsets[i],*end=udf_packed+udf_offsets[i+1];
    uint8_t *start=(uint8_t *)dst,*d=start,*lim=start+608;
    while(s<end){
        uint32_t tok=*s++,n=tok>>4,b;
        if(n==15){do{if(s>=end)return 0;b=*s++;n+=b;}while(b==255);}
        if(n>(uint32_t)(end-s)||n>(uint32_t)(lim-d))return 0;
        while(n--)*d++=*s++;
        if(s==end)return d==lim;
        if(end-s<2)return 0;
        uint32_t off=s[0]|((uint32_t)s[1]<<8);s+=2;
        if(!off||off>(uint32_t)(d-start))return 0;
        n=tok&15;
        if(n==15){do{if(s>=end)return 0;b=*s++;n+=b;}while(b==255);}
        n+=4;
        if(n>(uint32_t)(lim-d))return 0;
        while(n--){*d=*(d-off);d++;}
    }
    return 0;
}
"""
    decl="static const uint8_t udf_packed[]={\n"+",\n".join(",".join(map(str,packed[i:i+24])) for i in range(0,len(packed),24))+"\n};\n"
    decl+="static const uint16_t udf_offsets[]={"+",".join(map(str,offsets))+"};\n"+decoder
    start=src.index("static const udf_layer_t udf_kits")
    end=src.index("_Static_assert",start)
    src=src[:start]+decl+src[end:]
    src=src.replace("    uint32_t i=slot-UDL_USER;","    uint32_t i=slot-UDL_USER;\n    udf_layer_t recipe[16][2];if(!udf_expand(i,recipe)){memset(out,0,UDL_REC);return;}")
    src=src.replace("&udf_kits[i][p][j]","&recipe[p][j]")
    p.write_text(src)
    # Run the exact C decoder and compare all 32 recipes byte for byte.
    with tempfile.TemporaryDirectory() as tmp:
        c=Path(tmp)/"check.c";exe=Path(tmp)/"check"
        c.write_text("#include <stdint.h>\n#include <stdio.h>\n#define UD_CLASSIC 1\n"+
            src[:src.index("_Static_assert")]+"\n#endif\n"+
            "int main(void){udf_layer_t r[16][2];for(unsigned i=0;i<"+str(count)+";i++){if(!udf_expand(i,r)||fwrite(r,1,sizeof r,stdout)!=sizeof r)return 1;}return 0;}\n")
        subprocess.run(["cc","-O2",str(c),"-o",str(exe)],check=True)
        assert subprocess.check_output([str(exe)])==raw
    print("AUDIT_FACTORY_PARITY",len(raw),"PACKED",len(packed),"INDEX",2*len(offsets),"ALL_EXACT",count)

b.PRODUCT="FM-1_918"
b.VERSION="v1.0"
b.generate()
img,syms,dis,rt=b.build_app()
errors,notes=b.check(img,syms,dis,rt)
errors+=b.mmio_check()
for n in notes: print("OK",n)
for e in errors: print("FAIL",e)
print("AUDIT_RESULT",variant,"IMAGE",len(img),"FREE",b.APP_SLOT-len(img),"CHECK_ERRORS",len(errors))
Path("audit/symbols.txt").write_text(syms)
sections=b.tc("common/bin/objdump","-h",b.OUT/"felucca.elf")
Path("audit/sections.txt").write_text(sections)
print("AUDIT_SECTIONS\n"+sections)
entries=[]
for line in syms.splitlines():
    m=re.match(r"^([0-9a-fA-F]+)\s+.*?\s+(\.[\w.]+)\s+([0-9a-fA-F]+)\s+(\S+)$",line)
    if m and int(m[3],16) and m[2] in (".text",".data",".ram_text",".c1_text",".hot_text"):
        entries.append((int(m[1],16),int(m[3],16),m[2],m[4]))
# Sum unique linked ranges by category (aliases may overlap).
unique={}
for addr,n,sec,name in entries:
    unique.setdefault((addr,n,sec),name)
print("AUDIT_TOP_SYMBOLS")
for (addr,n,sec),name in sorted(unique.items(),key=lambda x:-x[0][1])[:100]:
    print(f"{n:7} {sec:10} {name}")
# Exact generated asset bytes extracted from the binary by linked symbol.
# LZ4/zlib are offline estimates, NOT proposed per-sample realtime decoders.
if variant=="baseline":
    for addr,n,sec,name in entries:
        if name not in ("udf_kits","x0x_smp_hh","x0x_smp_ride","x0x_smp_crash","x0x_pot_exp","x0x_tanh_tab"):continue
        off=addr-b.APP_XIP
        assert off>=0 and off+n<=len(img)
        raw=img[off:off+n]
        if name=="udf_kits":
            blocks=[raw[i:i+608] for i in range(0,n,608)]
        else:
            blocks=[raw[i:i+256] for i in range(0,n,256)]
        lz=sum(min(len(x),len(lz4blk.compress(x))) for x in blocks)+2*len(blocks)
        zz=len(zlib.compress(raw,9))
        print("AUDIT_COMPRESSION",name,"RAW",n,"BLOCKS_LZ4_PLUS_INDEX",lz,"WHOLE_ZLIB",zz)
# Store only audit evidence, never a firmware image.
Path("audit/summary.json").write_text(json.dumps(dict(variant=variant,image=len(img),free=b.APP_SLOT-len(img),errors=errors,notes=notes),indent=2))
