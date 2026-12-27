#!/usr/bin/env bash
# Compiles every shader for each API it promises. Needs glslangValidator and spirv-val.
set -euo pipefail
cd "$(dirname "$0")"
out="$(mktemp -d)"; trap 'rm -rf "$out"' EXIT
for f in vulkan/*.vert vulkan/*.frag; do
  glslangValidator -V --target-env vulkan1.0 "$f" -o "$out/s.spv" >/dev/null || { glslangValidator -V --target-env vulkan1.0 "$f"; exit 1; }
  spirv-val --target-env vulkan1.0 "$out/s.spv"
done
python3 ../../tools/gen_shaders.py --gl "$out/gl"
for f in "$out"/gl/*; do glslangValidator "$f" >/dev/null || { glslangValidator "$f"; exit 1; }; done
echo "shaders: $(ls vulkan | wc -l) Vulkan and $(ls "$out/gl" | wc -l) OpenGL variants compile"
