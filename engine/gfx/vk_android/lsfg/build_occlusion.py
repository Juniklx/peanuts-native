#!/usr/bin/env python3
"""Generate only our original FG-V19 shader; no DLL shaders are distributed."""
import pathlib, struct, subprocess, sys, tempfile
here = pathlib.Path(__file__).resolve().parent
with tempfile.TemporaryDirectory() as tmp:
    spv = pathlib.Path(tmp) / "occlusion.spv"
    subprocess.run([sys.argv[1], "-O", "--target-env=vulkan1.1", str(here/"lsfg_occlusion.comp"), "-o", str(spv)], check=True)
    raw = spv.read_bytes()
    if len(raw) < 20 or len(raw) % 4 or raw[:4] != b"\x03\x02\x23\x07":
        raise RuntimeError("invalid SPIR-V")
    words = struct.unpack("<%dI" % (len(raw)//4), raw)
    out = ["#pragma once", "#include <stdint.h>", "static const uint32_t lsfg_occlusion_spv[] = {"]
    for i in range(0, len(words), 8):
        out.append("    " + ", ".join("0x%08x" % w for w in words[i:i+8]) + ",")
    out.append("};")
    (here/"lsfg_occlusion_spv.h").write_text("\n".join(out)+"\n")
    print("FG-V19 shader:", len(words), "SPIR-V words")
