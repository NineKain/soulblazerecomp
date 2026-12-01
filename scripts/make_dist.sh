#!/usr/bin/env bash
# Assemble the Linux and Windows release folders + archives from build/ and build-win/.
# usage: scripts/make_dist.sh <out-dir>
set -euo pipefail
V=$(cat VERSION); OUT=${1:?out dir}; mkdir -p "$OUT"
G=/home/claude/work/GunmansProofSNESRecomp
mk() { # dir exe builddir
  local d="$OUT/Soul Blazer-v$V-$1"; rm -rf "$d"; mkdir -p "$d"
  cp "$3/$2" "$d/"; cp -r "$3/assets" "$d/"; mkdir -p "$d/mods/preloaded/packages"
  cp -r build/mods/preloaded/state.toml "$d/mods/preloaded/" 2>/dev/null || true
  touch "$d/mods/preloaded/packages/.gitkeep"
  cp CHANGELOG.md "$d/CHANGELOG.txt"; cp /tmp/claude-0/soulblazer_readme.txt "$d/README.txt"
  cp LICENSE "$d/LICENSE.txt"
  for f in LICENSE-snesrecomp.txt LICENSE-recomp-ui.txt THIRD_PARTY_ATTRIBUTION.txt; do
    cp "/tmp/claude-0/pkg/v100/GunmansProof-v1.0.0-win64/$f" "$d/"; done
}
mk linux-x86_64 SoulBlazerSNESRecomp build
mk win64 SoulBlazerSNESRecomp.exe build-win
( cd "$OUT" && tar czf Soul Blazer-v$V-linux-x86_64.tar.gz Soul Blazer-v$V-linux-x86_64 && rm -f Soul Blazer-v$V-win64.zip && zip -qr Soul Blazer-v$V-win64.zip Soul Blazer-v$V-win64 )
