"""Writes native/shaders_inc.h: the Windows shaders of Blood's ui package with the Yuukii effects added.
Run after a change of fx.hlsl or an update of Blood."""
import os
import pathlib

here = pathlib.Path(__file__).parent
cache = pathlib.Path(os.environ["LOCALAPPDATA"], "blood", "cache", "v1", "pkgs")
found = sorted(cache.glob("*/win/shaders.hlsl"), key=lambda p: p.stat().st_mtime)
assert found, "no Blood shaders in the cache: build once first"
base = found[-1].read_text(encoding="utf-8")
entry = "float4 quad_fs(QuadVOut inp) : SV_Target0 {"
stop = "    // Discard unknown/custom quad kinds"
assert base.count(entry) == 1 and base.count(stop) == 1, "Blood changed its shader file"
branch = ("    if (q.kind > 64u) {\n"
          "        return yk_material(q.kind - 64u, fill, unpack_f16x4(q.second_ink), inp.pt, q.rect) * clip_cov;\n"
          "    }\n")
text = base.replace(stop, branch + stop).replace(entry, (here / "fx.hlsl").read_text(encoding="utf-8") + "\n" + entry)
data = text.encode()
rows = ",\n".join(",".join(str(b) for b in data[i:i + 32]) for i in range(0, len(data), 32))
note = "// Made by make.py. The base shaders are from github.com/anomalyco/blood (MIT license).\n"
(here / "shaders_inc.h").write_text(note + "static const unsigned char yk_hlsl[] = {\n" + rows + "\n};\n", encoding="ascii")
print(len(data), "bytes of shader source")
