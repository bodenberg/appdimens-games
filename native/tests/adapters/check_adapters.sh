#!/usr/bin/env bash
# Compiles appdimens/adapters.h against the vendors' own headers, at pinned commits, and runs the value checks.
# Only headers are downloaded, into a directory outside the repository; nothing of theirs is stored here.
set -euo pipefail
here="$(cd "$(dirname "$0")" && pwd)"
sdk="${1:-$(mktemp -d)}"
fetch() { # folder, repository, commit, files…
  local dir="$sdk/$1" repo="$2" commit="$3"; shift 3
  [ -d "$dir/.git" ] || { git init -q "$dir"; git -C "$dir" remote add origin "https://github.com/$repo"; }
  git -C "$dir" cat-file -e "$commit^{commit}" 2>/dev/null || git -C "$dir" fetch -q --depth 1 --filter=blob:none origin "$commit"
  git -C "$dir" checkout -q "$commit" -- "$@"
}
fetch ffx GPUOpen-LibrariesAndSDKs/FidelityFX-SDK 7539ae8b6568ad29ed78a753404351daf3b5cca7 Kits/FidelityFX/api/include Kits/FidelityFX/upscalers/include Kits/FidelityFX/framegeneration/include
fetch xess intel/xess de0fb9c1c510661c571164e1418ceca8101dab69 inc
fetch dlss NVIDIA/DLSS 9981c6350dc58c0ce21f024fd65e31e851c31689 include
fetch sl NVIDIA-RTX/Streamline 625db07d4bca5abc67d781c42af7e7fb0761f1b6 include
fetch asr arm/accuracy-super-resolution-generic-library 0501f490bd9946a2e1806b5363d7ab8a9a6a5e0a include
fetch nss arm/neural-graphics-sdk-for-game-engines d62379b26d0396146cff4425e7459f87a22e5528 ffx-api/include
fetch anf SnapdragonGameStudios/adreno-neural-fusion 2f29921da1453acd2fa428cfa05db15e9ef39a85 public
failed=0
for unit in fsr nss asr xess dlss streamline anf; do
  "${CXX:-c++}" -std=c++17 -Wall -Wextra -Werror -I"$here/../../include" \
    -isystem "$sdk/ffx/Kits/FidelityFX/api/include" -isystem "$sdk/ffx/Kits/FidelityFX/upscalers/include" -isystem "$sdk/ffx/Kits/FidelityFX/framegeneration/include" \
    -isystem "$sdk/xess/inc" -isystem "$sdk/dlss/include" -isystem "$sdk/sl/include" -isystem "$sdk/asr/include" \
    -isystem "$sdk/nss/ffx-api/include" -isystem "$sdk/anf/public" \
    "-D__declspec(x)=" "-DADG_CHECK_$unit" "$here/check_adapters.cpp" -o "$sdk/check_$unit"
  printf "%-11s" "$unit"; "$sdk/check_$unit" || failed=1
done
exit $failed
