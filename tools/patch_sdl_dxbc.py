"""Experimental SDL 3.4.20 DXBC renderer patch, applied to fetched source only."""
import pathlib
import re
import subprocess
import sys

build = pathlib.Path(sys.argv[1])
cache = (build / "CMakeCache.txt").read_text(encoding="utf-8")
fxc = re.search(r"^D2K_FXC:FILEPATH=(.+)$", cache, re.M).group(1).strip()
root = build / "_deps/sdl3-src/src/render/gpu"
shaders = root / "shaders"
header = ["/* Experimental DXBC shaders, generated from SDL's own HLSL sources. */"]
for source in sorted(shaders.glob("*.hlsl")):
    stage = "vs" if source.name.endswith(".vert.hlsl") else "ps"
    name = source.name.removesuffix(".hlsl").replace(".", "_") + "_dxbc"
    blob = build / (name + ".bin")
    # FXC does not understand Vulkan-only attributes. Strip them.
    tmp = shaders / (source.stem + ".fxc.tmp")
    hlsl = re.sub(r"\[\[vk::[^\]]+\]\]", "", source.read_text(encoding="utf-8"))
    # SDL D3D12 binds vertex attributes as TEXCOORDn. Match the original renderer input order.
    if stage == "vs":
        m = re.search(r"struct\s+VSInput\s*\{(.*?)\};", hlsl, re.S)
        if m:
            index = iter(range(32))
            body = re.sub(r":\s*[A-Za-z_][A-Za-z_0-9]*(?=\s*;)", lambda _: ": TEXCOORD" + str(next(index)), m.group(1))
            hlsl = hlsl[:m.start(1)] + body + hlsl[m.end(1):]
    tmp.write_text(hlsl, encoding="utf-8")
    try:
        subprocess.run([fxc, "/nologo", "/T", stage + "_5_1", "/E", "main", "/O3", "/Fo", str(blob.resolve()), str(tmp.resolve())], check=True)
    finally:
        tmp.unlink(missing_ok=True)
    header.append("static const unsigned char " + name + "[] = {" + ",".join(str(b) for b in blob.read_bytes()) + "};")
(shaders / "dxbc_experimental.h").write_text("\n".join(header) + "\n", encoding="utf-8")
path = root / "SDL_shaders_gpu.c"
s = path.read_text(encoding="utf-8")
if "dxbc_experimental.h" in s:
    sys.exit(0)
def replace(old, new):
    global s
    if old not in s:
        raise RuntimeError("SDL patch anchor missing: " + old)
    s = s.replace(old, new, 1)
replace('#include "shaders/dxil.h"', '#include "shaders/dxil.h"\n#include "shaders/dxbc_experimental.h"')
replace('IF_D3D12(GPU_ShaderModuleSource dxil60;)', 'IF_D3D12(GPU_ShaderModuleSource dxil60;)\n    IF_D3D12(GPU_ShaderModuleSource dxbc;)')
s = re.sub(r"(SHADER_DXIL60\((\w+)_dxil\))", r"\1\n        IF_D3D12(.dxbc = { \2_dxbc, sizeof(\2_dxbc), SDL_GPU_SHADERFORMAT_DXBC }, )", s)
replace('sms = &sources->dxil60;', 'sms = &sources->dxil60;\n    } else if (formats & SDL_GPU_SHADERFORMAT_DXBC) {\n        sms = &sources->dxbc;')
path.write_text(s, encoding="utf-8")
print("SDL experimental DXBC renderer patch applied")
