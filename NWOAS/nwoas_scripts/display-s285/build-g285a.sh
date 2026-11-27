#!/bin/bash
# NWOAS g285A (host only; installs nothing, touches no device): m1n1-g285A = g284A (display-s284/build-g284a.sh)
# + hv2-g284A-to-g285A.patch (S254 HDMI reconnect watch: always-on S285 record lines, two launcher switches
# 0x20 colour-count / 0x40 drain-defer, both off by default = g284A's watch).
#   bash build-g285a.sh <new work dir>      A_WORK=<dir with src-g284A/ and build-g284A/ of build-g284a.sh>
#                                           skips rebuilding g284A (and g283A, g262U under it)
# Runs, against the patched source: hosttest/test_hpd_watch.c (fix 0 = a transcription of g284A's watch),
# test_module_blob_s285.py, display-s284/hosttest (test_display_modes.c, test_broker_modes.c, test_scanout_diff.c:
# g284A and g285A must give byte-identical traces), gpupool-s283/hosttest/test_pool_size.c,
# hv-latch-g262U/hosttest/test_latch.c, port-j274/gpu/hv/tools-hv2/hosttest (non-S251 part), then the build and an
# object-by-object comparison with g284A.  The binary is NOT copied anywhere; copy it to display-s285/out by hand.
set -eu
HERE="$(cd "$(dirname "$0")" && pwd)"
ROOT="$(cd "$HERE/../.." && pwd)"
WORK="${1:?usage: build-g285a.sh <new work dir>}"
[ -e "$WORK" ] && { echo "work dir exists: $WORK"; exit 2; }
PATCH="$HERE/hv2-g284A-to-g285A.patch"; PSHA="${G285A_PATCH_SHA:-6d1dcbf365bc09c1bcfd848f951fb68dcb927c27e454acb4be654671a1a6eef0}"
ASHA=0de2f18d947f9decf6aa4d007791598e8d0885902905eaa6b21d94acbe772d09
[ "$(shasum -a 256 "$PATCH" | awk '{print $1}')" = "$PSHA" ] || { echo "STOP: the patch differs from the recorded one"; exit 2; }
A="${A_WORK:-$WORK/g284A}"
if [ -z "${A_WORK:-}" ]; then
    mkdir -p "$WORK"
    A_WORK= WANT=$ASHA bash "$ROOT/nwoas_scripts/display-s284/build-g284a.sh" "$A" > "$WORK/build-g284a.log" 2>&1 \
        || { tail -20 "$WORK/build-g284a.log"; exit 1; }
fi
[ "$(shasum -a 256 "$A/build-g284A/build/m1n1.bin" | awk '{print $1}')" = "$ASHA" ] || { echo "STOP: g284A binary is not the recorded one"; exit 2; }
echo "g284A reproduced: $ASHA"
mkdir -p "$WORK"
rsync -a --exclude build "$A/src-g284A/" "$WORK/src-g285A/"
( cd "$WORK/src-g285A" && patch -p1 -s --no-backup-if-mismatch < "$PATCH" )
S="$WORK/src-g285A/src"; SA="$A/src-g284A/src"; T="$HERE/hosttest"; T4="$ROOT/nwoas_scripts/display-s284/hosttest"
CC="cc -std=gnu11 -Wall -Wextra -Werror"
$CC -O2 -I"$S" "$T/test_hpd_watch.c" -o "$WORK/test_hpd_watch"
perl -e 'alarm 300; exec @ARGV' "$WORK/test_hpd_watch" > "$WORK/test_hpd_watch.txt"; tail -1 "$WORK/test_hpd_watch.txt"
perl -e 'alarm 120; exec @ARGV' python3 -I "$T/test_module_blob_s285.py" | tail -1
$CC -I"$S" "$T4/test_display_modes.c" -o "$WORK/test_display_modes"
perl -e 'alarm 60; exec @ARGV' "$WORK/test_display_modes" | tail -1
$CC -DNWOAS_AGX_SCANOUT_J274=1 -I"$S" "$T4/test_broker_modes.c" "$S/hv_agx_scanout_broker.c" "$S/hv_agx_scanout_service.c" \
    -o "$WORK/test_broker_modes"
perl -e 'alarm 60; exec @ARGV' "$WORK/test_broker_modes" | tail -1
for v in "g284A:$SA" "g285A:$S"; do
    n=${v%%:*}; s=${v#*:}
    $CC -DNWOAS_AGX_SCANOUT_J274=1 -I"$s" "$T4/test_scanout_diff.c" "$s/hv_agx_scanout_broker.c" "$s/hv_agx_scanout_service.c" \
        -o "$WORK/test_scanout_diff_$n"
    perl -e 'alarm 60; exec @ARGV' "$WORK/test_scanout_diff_$n" "$WORK/scanout-trace-$n.txt" > /dev/null
done
cmp "$WORK/scanout-trace-g284A.txt" "$WORK/scanout-trace-g285A.txt" \
    && echo "SCANOUT DIFF TEST: PASS (g284A and g285A: identical $(wc -l < "$WORK/scanout-trace-g285A.txt")-line traces)" \
    || { echo "SCANOUT DIFF TEST: FAIL"; exit 1; }
cc -std=gnu11 -Wall -Wextra -I"$S" -I"$S/agx_shared/include" "$ROOT/nwoas_scripts/gpupool-s283/hosttest/test_pool_size.c" \
    "$S/hv_agx_pool_window.c" "$S/hv_agx_gpuva_v5.c" "$S/agx_shared/src/apple_agx_uat.c" -o "$WORK/test_pool_size"
"$WORK/test_pool_size" | tail -1
cc -std=gnu11 -Wall -Wextra -I"$S" "$ROOT/nwoas_scripts/hv-latch-g262U/hosttest/test_latch.c" "$S/hv_agx_scanout_broker.c" -o "$WORK/test_latch"
"$WORK/test_latch" | tail -1
# tools-hv2/hosttest/run.sh's command with HV= the patched tree (as display-s284/build-g284a.sh).  It also compiles
# driver-p15/.../shared/src/apple_agx_scanout.c (another agent's tree): a different count there is not this patch.
TH="$ROOT/port-j274/gpu/hv/tools-hv2/hosttest"; KMD="$ROOT/port-j274/gpu/driver-p15/drivers/apple-agx/shared"
ADT="$ROOT/nwoas_scripts/agx-g1-s246/evidence/g0-adt-20261116-live1/adt.bin"
clang -std=gnu11 -DNWOAS_AGX_HWDATA_J274=1 -O1 -Wall -Wno-unused-function -DHV_AGX_CONFIG_SNAPSHOT_HOST_TEST -DHV_GUEST_IPA_PA_HOST_TEST \
  -DHV_AGX_POWER_BROKER_HOST_TEST -DAGX_LOCAL_RESERVE_V2= -DNWOAS_AGX_SCANOUT_J274=1 -DAPPLE_AGX_BOARD_J274=1 \
  -I"$TH" -I"$S" -I"$S/agx_shared/include" -I"$KMD/include" \
  "$TH/test_hv2.c" "$TH/adt_host.c" "$S/hv_agx_config_snapshot.c" "$S/hv_guest_ipa_pa.c" \
  "$S/hv_agx_power_broker.c" "$S/hv_agx_power_platform.c" "$S/hv_agx_local_reserve.c" \
  "$S/hv_agx_scanout_broker.c" "$S/hv_agx_scanout_service.c" "$TH/test_scanout_svc.c" \
  "$KMD/src/apple_agx_scanout.c" -o "$WORK/test_hv2"
perl -e 'alarm 15; exec @ARGV' "$WORK/test_hv2" "$ADT" > "$WORK/test_hv2.txt" 2>&1 || true
NP=$(grep '^PASS' "$WORK/test_hv2.txt" | grep -vc 'S251' || true); NF=$(grep '^FAIL' "$WORK/test_hv2.txt" | grep -vc 'S251' || true)
echo "tools-hv2 hosttest (non-S251 part): PASS $NP FAIL $NF (g284A: PASS 31 FAIL 0)"
[ "$NP" = 31 ] && [ "$NF" = 0 ] || { echo "tools-hv2 hosttest differs from g284A"; exit 1; }
bash "$ROOT/port-j274/gpu/hv/tools-hv2/buildvar.sh" "$WORK/src-g285A" "$WORK/build-g285A" g285A NWOAS_AGX=1
BIN="$WORK/build-g285A/build/m1n1.bin"
# warnings in the changed files must be exactly g284A's (dcp_iboot.c:40 has one since upstream)
WRX='warning:.*\(display\.c\|nwoas_agx_broker\.c\|afk\.[ch]\|dcp_iboot\.[ch]\|nwoas_hpd_watch\)'
grep "$WRX" "$A/build-g284A/build.log" | sort > "$WORK/warn-g284A.txt" || true
grep "$WRX" "$WORK/build-g285A/build.log" | sort > "$WORK/warn-g285A.txt" || true
cmp -s "$WORK/warn-g284A.txt" "$WORK/warn-g285A.txt" \
    && echo "changed files: no new warnings ($(wc -l < "$WORK/warn-g285A.txt" | tr -d ' ') as in g284A)" \
    || { echo "new warnings in the changed files"; diff "$WORK/warn-g284A.txt" "$WORK/warn-g285A.txt"; exit 1; }
strings -a "$BIN" | grep -c 'NWOAS-DCP-S285' | sed 's/^/S285 log strings in the binary: /'
strings -a "$BIN" | grep -c 'G285A' | sed 's/^/G285A log strings in the binary: /'
# object-by-object comparison with g284A after --strip-debug (debug info holds the work dir path).
OC=/opt/homebrew/opt/llvm@20/bin/llvm-objcopy; TD="$WORK/objcmp"; mkdir -p "$TD"; DIFF=""
for o in $( cd "$WORK/build-g285A/build" && find . -name '*.o' | sort ); do
    "$OC" --strip-debug "$A/build-g284A/build/$o" "$TD/a.o"; "$OC" --strip-debug "$WORK/build-g285A/build/$o" "$TD/b.o"
    cmp -s "$TD/a.o" "$TD/b.o" || DIFF="$DIFF $o"; done
rm -rf "$TD"
echo "objects differing from g284A (debug info stripped):$DIFF"
[ "$DIFF" = " ./afk.o ./dcp_iboot.o ./display.o ./main.o ./nwoas_agx_broker.o ./usb_dwc3.o" ] \
    || { echo "unexpected object difference"; exit 1; }
echo "g285A: $(stat -f %z "$BIN") B sha256 $(shasum -a 256 "$BIN" | awk '{print $1}')"
[ -z "${WANT:-}" ] || { [ "$(shasum -a 256 "$BIN" | awk '{print $1}')" = "$WANT" ] && echo "g285A reproduced: $WANT" || { echo "g285A differs from WANT"; exit 1; }; }
