#!/usr/bin/env python3
"""Compile the two original V20 shaders to a header; no DLL content."""
import pathlib,struct,subprocess,sys,tempfile
here=pathlib.Path(__file__).resolve().parent
out=["#pragma once","#include <stdint.h>"]
with tempfile.TemporaryDirectory() as tmp:
    for name in ("mask","apply"):
        spv=pathlib.Path(tmp)/(name+".spv")
        subprocess.run([sys.argv[1],"-O","--target-env=vulkan1.1",str(here/("lsfg_occ_"+name+".comp")),"-o",str(spv)],check=True)
        raw=spv.read_bytes()
        if len(raw)<20 or len(raw)%4 or raw[:4]!=b"\x03\x02\x23\x07":
            raise RuntimeError("invalid SPIR-V")
        words=struct.unpack("<%dI"%(len(raw)//4),raw)
        out.append("static const uint32_t lsfg_occ_"+name+"_spv[] = {")
        for i in range(0,len(words),8):out.append("    "+", ".join("0x%08x"%w for w in words[i:i+8])+",")
        out.append("};")
        print("FG-V20",name,len(words),"SPIR-V words")
(here/"lsfg_occlusion_v20_spv.h").write_text("\n".join(out)+"\n")
