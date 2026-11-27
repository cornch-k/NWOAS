#!/bin/bash
# NWOAS g284A (host only; installs nothing, touches no device): m1n1-g284A = g283A (gpupool-s283/build-g283a.sh)
# + hv2-g283A-to-g284A.patch (monitor modes: CAP_DISPLAY_MODES mode table, CMD_SET_MODE, synthesized EDID; all
# behind the launcher flag NWOAS_AGX_CFG_FLAG_DISPLAY_MODES 0x8 - without it the scanout service is g283A's).
#   bash build-g284a.sh <new work dir>      A_WORK=<dir with src-g283A/ and build-g283A/ of build-g283a.sh>
#                                           skips rebuilding g283A (and g262U under it)
# Runs, against the patched source: hosttest/test_display_modes.c, test_broker_modes.c, test_scanout_diff.c (the
# same guest MMIO script on g283A and g284A must give byte-identical traces), test_module_blob_s284.py,
# gpupool-s283/hosttest/test_pool_size.c, hv-latch-g262U/hosttest/test_latch.c and port-j274/gpu/hv/tools-hv2/hosttest
# (non-S251 part, see gpupool-s283/build-g283a.sh), then the build and an object-by-object comparison with g283A.
# The binary is NOT copied anywhere; copy it to display-s284/out by hand after checking the printed sha256.
set -eu
HERE="$(cd "$(dirname "$0")" && pwd)"
ROOT="$(cd "$HERE/../.." && pwd)"
WORK="${1:?usage: build-g284a.sh <new work dir>}"
[ -e "$WORK" ] && { echo "work dir exists: $WORK"; exit 2; }
PATCH="$HERE/hv2-g283A-to-g284A.patch"; PSHA="${G284A_PATCH_SHA:-4dcd68fb742accf68e069b0ebc1b5672e712ff13c431d1a58c138affed587e15}"
ASHA=08e0b81abb2e7d8e914d7d892ec0cd6117217346a3de58d6383b49bf9e832fd7
[ "$(shasum -a 256 "$PATCH" | awk '{print $1}')" = "$PSHA" ] || { echo "STOP: the patch differs from the recorded one"; exit 2; }
A="${A_WORK:-$WORK/g283A}"
if [ -z "${A_WORK:-}" ]; then
    mkdir -p "$WORK"
    WANT=$ASHA bash "$ROOT/nwoas_scripts/gpupool-s283/build-g283a.sh" "$A" > "$WORK/build-g283a.log" 2>&1 \
        || { tail -20 "$WORK/build-g283a.log"; exit 1; }
fi
[ "$(shasum -a 256 "$A/build-g283A/build/m1n1.bin" | awk '{print $1}')" = "$ASHA" ] || { echo "STOP: g283A binary is not the recorded one"; exit 2; }
echo "g283A reproduced: $ASHA"
mkdir -p "$WORK"
rsync -a --exclude build "$A/src-g283A/" "$WORK/src-g284A/"
( cd "$WORK/src-g284A" && patch -p1 -s --no-backup-if-mismatch < "$PATCH" )
S="$WORK/src-g284A/src"; SA="$A/src-g283A/src"; T="$HERE/hosttest"
CC="cc -std=gnu11 -Wall -Wextra -Werror"
$CC -I"$S" "$T/test_display_modes.c" -o "$WORK/test_display_modes"
perl -e 'alarm 60; exec @ARGV' "$WORK/test_display_modes"
$CC -DNWOAS_AGX_SCANOUT_J274=1 -I"$S" "$T/test_broker_modes.c" "$S/hv_agx_scanout_broker.c" "$S/hv_agx_scanout_service.c" \
    -o "$WORK/test_broker_modes"
perl -e 'alarm 60; exec @ARGV' "$WORK/test_broker_modes"
for v in "g283A:$SA" "g284A:$S"; do
    n=${v%%:*}; s=${v#*:}
    $CC -DNWOAS_AGX_SCANOUT_J274=1 -I"$s" "$T/test_scanout_diff.c" "$s/hv_agx_scanout_broker.c" "$s/hv_agx_scanout_service.c" \
        -o "$WORK/test_scanout_diff_$n"
    perl -e 'alarm 60; exec @ARGV' "$WORK/test_scanout_diff_$n" "$WORK/scanout-trace-$n.txt" > /dev/null
done
cmp "$WORK/scanout-trace-g283A.txt" "$WORK/scanout-trace-g284A.txt" \
    && echo "SCANOUT DIFF TEST: PASS (g283A and g284A without the flag: identical $(wc -l < "$WORK/scanout-trace-g284A.txt")-line traces)" \
    || { echo "SCANOUT DIFF TEST: FAIL"; exit 1; }
perl -e 'alarm 120; exec @ARGV' python3 -I "$T/test_module_blob_s284.py" | tail -1
cc -std=gnu11 -Wall -Wextra -I"$S" -I"$S/agx_shared/include" "$ROOT/nwoas_scripts/gpupool-s283/hosttest/test_pool_size.c" \
    "$S/hv_agx_pool_window.c" "$S/hv_agx_gpuva_v5.c" "$S/agx_shared/src/apple_agx_uat.c" -o "$WORK/test_pool_size"
"$WORK/test_pool_size" | tail -1
cc -std=gnu11 -Wall -Wextra -I"$S" "$ROOT/nwoas_scripts/hv-latch-g262U/hosttest/test_latch.c" "$S/hv_agx_scanout_broker.c" -o "$WORK/test_latch"
"$WORK/test_latch" | tail -1
# tools-hv2/hosttest/run.sh's command with HV= the patched tree (as gpupool-s283/build-g283a.sh)
TH="$ROOT/port-j274/gpu/hv/tools-hv2/hosttest"; KMD="$ROOT/port-j274/gpu/driver-p15/drivers/apple-agx/shared"
ADT="$ROOT/nwoas_scripts/agx-g1-s246/evidence/g0-adt-20261116-live1/adt.bin"
clang -std=gnu11 -DNWOAS_AGX_HWDATA_J274=1 -O1 -Wall -Wno-unused-function -DHV_AGX_CONFIG_SNAPSHOT_HOST_TEST -DHV_GUEST_IPA_PA_HOST_TEST \
  -DHV_AGX_POWER_BROKER_HOST_TEST -DAGX_LOCAL_RESERVE_V2= -DNWOAS_AGX_SCANOUT_J274=1 -DAPPLE_AGX_BOARD_J274=1 \
  -I"$TH" -I"$S" -I"$S/agx_shared/include" -I"$KMD/include" \
  "$TH/test_hv2.c" "$TH/adt_host.c" "$S/hv_agx_config_snapshot.c" "$S/hv_guest_ipa_pa.c" \
  "$S/hv_agx_power_broker.c" "$S/hv_agx_power_platform.c" "$S/hv_agx_local_reserve.c" \
  "$S/hv_agx_scanout_broker.c" "$S/hv_agx_scanout_service.c" "$TH/test_scanout_svc.c" \
  "$KMD/src/apple_agx_scanout.c" -o "$WORK/test_hv2"
# Known since g262U (gpupool-s283/README.md 4): its S251 part spins forever in test_scanout_svc.c:511; cut at 15 s.
perl -e 'alarm 15; exec @ARGV' "$WORK/test_hv2" "$ADT" > "$WORK/test_hv2.txt" 2>&1 || true
NP=$(grep '^PASS' "$WORK/test_hv2.txt" | grep -vc 'S251' || true); NF=$(grep '^FAIL' "$WORK/test_hv2.txt" | grep -vc 'S251' || true)
echo "tools-hv2 hosttest (non-S251 part): PASS $NP FAIL $NF (g283A: PASS 31 FAIL 0)"
[ "$NP" = 31 ] && [ "$NF" = 0 ] || { echo "tools-hv2 hosttest differs from g283A"; exit 1; }
bash "$ROOT/port-j274/gpu/hv/tools-hv2/buildvar.sh" "$WORK/src-g284A" "$WORK/build-g284A" g284A NWOAS_AGX=1
BIN="$WORK/build-g284A/build/m1n1.bin"
grep -q 'warning:.*\(display\.c\|nwoas_agx_broker\.c\|hv_agx_scanout\|nwoas_display_modes\)' "$WORK/build-g284A/build.log" \
    && { echo "new warnings in the changed files"; exit 1; } || echo "changed files: no warnings"
strings -a "$BIN" | grep -c 'NWOAS-DCP-S284' | sed 's/^/S284 log strings in the binary: /'
strings -a "$BIN" | grep -c 'G284A display modes' | sed 's/^/G284A log strings in the binary: /'
# object-by-object comparison with g283A after --strip-debug (debug info holds the work dir path).
OC=/opt/homebrew/opt/llvm@20/bin/llvm-objcopy; TD="$WORK/objcmp"; mkdir -p "$TD"; DIFF=""
for o in $( cd "$WORK/build-g284A/build" && find . -name '*.o' | sort ); do
    "$OC" --strip-debug "$A/build-g283A/build/$o" "$TD/a.o"; "$OC" --strip-debug "$WORK/build-g284A/build/$o" "$TD/b.o"
    cmp -s "$TD/a.o" "$TD/b.o" || DIFF="$DIFF $o"; done
rm -rf "$TD"
echo "objects differing from g283A (debug info stripped):$DIFF"
[ "$DIFF" = " ./display.o ./hv_agx_scanout_broker.o ./hv_agx_scanout_service.o ./main.o ./nwoas_agx_broker.o ./usb_dwc3.o" ] \
    || { echo "unexpected object difference"; exit 1; }
echo "g284A: $(stat -f %z "$BIN") B sha256 $(shasum -a 256 "$BIN" | awk '{print $1}')"
[ -z "${WANT:-}" ] || { [ "$(shasum -a 256 "$BIN" | awk '{print $1}')" = "$WANT" ] && echo "g284A reproduced: $WANT" || { echo "g284A differs from WANT"; exit 1; }; }
