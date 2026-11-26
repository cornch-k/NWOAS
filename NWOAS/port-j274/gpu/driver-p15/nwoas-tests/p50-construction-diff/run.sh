#!/bin/bash
# NWOAS P50: host check that the P50 construction table (mesa/winsys/agx_win32_construction_address.c) gives the
# same results as the 2782 one at the default capacity (no AgxWin32ConstructionSetCapacity = every D3D owner).
# Builds cdiff.c against the base commit's file (git show, BASE default 772a2e1) and against the working tree,
# runs both with the same seeds and compares every result line. Prints SAME/DIFF per seed; exit 1 on any DIFF.
set -eu
here=$(cd "$(dirname "$0")" && pwd)
repo=$(cd "$here/../.." && pwd)
base=${BASE:-772a2e1}
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
mkdir -p "$work/old"
git -C "$repo" show "$base:drivers/apple-agx/mesa/winsys/agx_win32_construction_address.c" > "$work/old/agx_win32_construction_address.c"
git -C "$repo" show "$base:drivers/apple-agx/mesa/winsys/agx_win32_construction_address.h" > "$work/old/agx_win32_construction_address.h"
inc="$repo/drivers/apple-agx/shared/include"
clang -O2 -std=c11 -w -I"$inc" -I"$work/old" "$here/cdiff.c" "$work/old/agx_win32_construction_address.c" -o "$work/old.bin"
clang -O2 -std=c11 -w -I"$inc" -I"$repo/drivers/apple-agx/mesa/winsys" "$here/cdiff.c" \
  "$repo/drivers/apple-agx/mesa/winsys/agx_win32_construction_address.c" -o "$work/new.bin"
bad=0
for seed in 1 2 3 4 5; do
  "$work/old.bin" $seed > "$work/o.txt"; "$work/new.bin" $seed > "$work/n.txt"
  if cmp -s "$work/o.txt" "$work/n.txt"; then r=SAME; else r=DIFF; bad=1; fi
  echo "seed=$seed lines=$(wc -l < "$work/o.txt" | tr -d ' ') capacity_refusals=$(grep -c '^R .* 3 ' "$work/o.txt") $r"
done
exit $bad
