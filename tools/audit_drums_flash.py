#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Size probes, NOT production code. Never package or flash these builds.
Every change is local to a fresh CI checkout; compare against same baseline."""
import sys, os, re, json, zlib
from pathlib import Path
import build as b
import lz4blk
variant=sys.argv[1]
assert variant in ("baseline","ui-only","mutate-only","legacy-flags","no-test-audio","combined")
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
if variant in ("mutate-only","combined"):
    patch("main.c","        mutate_poll();","        /* audit: legacy melodic mutation scheduler omitted */")
if variant in ("legacy-flags","combined"):
    # Size-only experiment: current guard coupling must be refactored before
    # removal; do not infer that a linked image has safe storage semantics.
    for flag in ("FELUCCA_LIB96","FELUCCA_LIB32","FELUCCA_LIB32_WRITE",
                 "FELUCCA_PROJECT_REFS","FELUCCA_PROJECT_REFS_WRITE",
                 "FELUCCA_PROJECT_REFS_FORMAT","FELUCCA_CLEAN_INSTALL_LAYOUT",
                 "FELUCCA_PUBLIC_LAYOUT"):
        os.environ[flag]="0"
if variant=="no-test-audio":
    patch("unified_store.c",'#include "drum_smp_test_defaults.h"',"/* audit: no embedded audition fallback */")
    patch("unified_store.c","    uint32_t sectors=sizeof ud_smp_test_defaults/SMP_SECTOR;\n    for(unsigned i=0;i<8;i++)ptr[i]=ud_smp_test_defaults+(i<sectors?i:0u)*SMP_SECTOR;\n    smp_play_bind(&ud_smp_bank,ud_smp_test_defaults,ptr);","    memset(&ud_smp_bank,0,sizeof ud_smp_bank);")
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
