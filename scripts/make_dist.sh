#!/usr/bin/env bash
# Assemble the Linux and Windows release folders + archives from build/ and build-win/.
# usage: scripts/make_dist.sh <out-dir>
set -euo pipefail
V=$(cat VERSION); OUT=${1:?out dir}; mkdir -p "$OUT"
mk() { # dir exe builddir
  local d="$OUT/SoulBlazer-v$V-$1"; rm -rf "$d"; mkdir -p "$d"
  cp "$3/$2" "$d/"; cp -r "$3/assets" "$d/"; mkdir -p "$d/mods/preloaded/packages"
  cp -r build/mods/preloaded/state.toml "$d/mods/preloaded/" 2>/dev/null || true
  touch "$d/mods/preloaded/packages/.gitkeep"
  cp CHANGELOG.md "$d/CHANGELOG.txt"; cp packaging/README.txt "$d/README.txt"
  cp LICENSE "$d/LICENSE.txt"
  cp snesrecomp/LICENSE "$d/LICENSE-snesrecomp.txt"; cp recomp-ui/LICENSE "$d/LICENSE-recomp-ui.txt"
  cp snesrecomp/THIRD_PARTY_ATTRIBUTION.md "$d/THIRD_PARTY_ATTRIBUTION.txt"
}
mk linux-x86_64 SoulBlazerSNESRecomp build
mk win64 SoulBlazerSNESRecomp.exe build-win
( cd "$OUT" && tar czf SoulBlazer-v$V-linux-x86_64.tar.gz SoulBlazer-v$V-linux-x86_64 && rm -f SoulBlazer-v$V-win64.zip && zip -qr SoulBlazer-v$V-win64.zip SoulBlazer-v$V-win64 )
