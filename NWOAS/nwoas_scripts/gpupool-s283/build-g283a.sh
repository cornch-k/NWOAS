#!/bin/bash
# NWOAS g283A (host only; installs nothing, touches no device): m1n1-g283A = g262U (hv-latch-g262U/build-g262u.sh)
# + hv2-g262U-to-g283A.patch (pool window size from the launcher: nwoas_agx_config.flags bits 8..15 = 64 MiB units,
# 0 = 4096 MiB = g262U; GPU broker table = window + 512 MiB as before).
#   bash build-g283a.sh <new work dir>      U_WORK=<existing build-g262u.sh work dir> skips rebuilding g262U
# Runs: hosttest/test_pool_size.c, hosttest/test_module_blob.py, hv-latch-g262U/hosttest/test_latch.c and
# port-j274/gpu/hv/tools-hv2/hosttest (run.sh's command) against the patched source, then the build, then
# compares every object file with g262U's (only nwoas_agx_broker.o and the version objects may differ).
# The binary is NOT copied anywhere; copy it to gpupool-s283/out by hand after checking the printed sha256.
set -eu
HERE="$(cd "$(dirname "$0")" && pwd)"
ROOT="$(cd "$HERE/../.." && pwd)"
WORK="${1:?usage: build-g283a.sh <new work dir>}"
[ -e "$WORK" ] && { echo "work dir exists: $WORK"; exit 2; }
PATCH="$HERE/hv2-g262U-to-g283A.patch"; PSHA=87d19a88b3aa819b18d27281446c75152135f71f47ff47d5f94814451f43f62a
USHA=7ef111d7e0bcc1b2b769818354e860afd26e8773f233e9757f9461a529ce9d7a
[ "$(shasum -a 256 "$PATCH" | awk '{print $1}')" = "$PSHA" ] || { echo "STOP: the patch differs from the recorded one"; exit 2; }
U="${U_WORK:-$WORK/g262U}"
[ -n "${U_WORK:-}" ] || WANT=$USHA bash "$ROOT/nwoas_scripts/hv-latch-g262U/build-g262u.sh" "$U"
[ "$(shasum -a 256 "$U/build-g262U/build/m1n1.bin" | awk '{print $1}')" = "$USHA" ] || { echo "STOP: g262U binary is not the recorded one"; exit 2; }
mkdir -p "$WORK"
rsync -a --exclude build "$U/src-g262U/" "$WORK/src-g283A/"
( cd "$WORK/src-g283A" && patch -p1 -s --no-backup-if-mismatch < "$PATCH" )
S="$WORK/src-g283A/src"
cc -std=gnu11 -Wall -Wextra -I"$S" -I"$S/agx_shared/include" "$HERE/hosttest/test_pool_size.c" \
    "$S/hv_agx_pool_window.c" "$S/hv_agx_gpuva_v5.c" "$S/agx_shared/src/apple_agx_uat.c" -o "$WORK/test_pool_size"
"$WORK/test_pool_size"
python3 -I "$HERE/hosttest/test_module_blob.py"
cc -std=gnu11 -Wall -Wextra -I"$S" "$ROOT/nwoas_scripts/hv-latch-g262U/hosttest/test_latch.c" "$S/hv_agx_scanout_broker.c" -o "$WORK/test_latch"
"$WORK/test_latch" | tail -1
# tools-hv2/hosttest/run.sh with HV= the patched tree (run.sh itself points at m1n1-gpu-hv2/src)
T="$ROOT/port-j274/gpu/hv/tools-hv2/hosttest"; KMD="$ROOT/port-j274/gpu/driver-p15/drivers/apple-agx/shared"
ADT="$ROOT/nwoas_scripts/agx-g1-s246/evidence/g0-adt-20261116-live1/adt.bin"
clang -std=gnu11 -DNWOAS_AGX_HWDATA_J274=1 -O1 -Wall -Wno-unused-function -DHV_AGX_CONFIG_SNAPSHOT_HOST_TEST -DHV_GUEST_IPA_PA_HOST_TEST \
  -DHV_AGX_POWER_BROKER_HOST_TEST -DAGX_LOCAL_RESERVE_V2= -DNWOAS_AGX_SCANOUT_J274=1 -DAPPLE_AGX_BOARD_J274=1 \
  -I"$T" -I"$S" -I"$S/agx_shared/include" -I"$KMD/include" \
  "$T/test_hv2.c" "$T/adt_host.c" "$S/hv_agx_config_snapshot.c" "$S/hv_guest_ipa_pa.c" \
  "$S/hv_agx_power_broker.c" "$S/hv_agx_power_platform.c" "$S/hv_agx_local_reserve.c" \
  "$S/hv_agx_scanout_broker.c" "$S/hv_agx_scanout_service.c" "$T/test_scanout_svc.c" \
  "$KMD/src/apple_agx_scanout.c" -o "$WORK/test_hv2"
# Known (11-27, same on unpatched g262U): its S251 scanout-service part was written for g251F and no longer
# matches the g252..g262U service; it prints 13 FAILs and then spins forever in test_scanout_svc.c:511, so the
# run is cut at 15 s (alarm survives exec) and only the non-S251 checks (ADT, pool/local reserve, broker) count.
perl -e 'alarm 15; exec @ARGV' "$WORK/test_hv2" "$ADT" > "$WORK/test_hv2.txt" 2>&1 || true
NP=$(grep '^PASS' "$WORK/test_hv2.txt" | grep -vc 'S251' || true); NF=$(grep '^FAIL' "$WORK/test_hv2.txt" | grep -vc 'S251' || true)
echo "tools-hv2 hosttest (non-S251 part): PASS $NP FAIL $NF (g262U: PASS 31 FAIL 0)"
[ "$NP" = 31 ] && [ "$NF" = 0 ] || { echo "tools-hv2 hosttest differs from g262U"; exit 1; }
bash "$ROOT/port-j274/gpu/hv/tools-hv2/buildvar.sh" "$WORK/src-g283A" "$WORK/build-g283A" g283A NWOAS_AGX=1
BIN="$WORK/build-g283A/build/m1n1.bin"
strings -a "$BIN" | grep -c 'G283A pool window size' | sed 's/^/G283A log strings in the binary: /'
strings -a "$BIN" | grep -c 'NWOAS-DCP-G262U' | sed 's/^/G262U log strings in the binary: /'
# object-by-object comparison with g262U after --strip-debug (debug info holds the work dir path).
# Expected: nwoas_agx_broker.o (the change), main.o and usb_dwc3.o (version tag "g262U"/"g283A" only).
OC=/opt/homebrew/opt/llvm@20/bin/llvm-objcopy; TD="$WORK/objcmp"; mkdir -p "$TD"; DIFF=""
for o in $( cd "$WORK/build-g283A/build" && find . -name '*.o' | sort ); do
    "$OC" --strip-debug "$U/build-g262U/build/$o" "$TD/a.o"; "$OC" --strip-debug "$WORK/build-g283A/build/$o" "$TD/b.o"
    cmp -s "$TD/a.o" "$TD/b.o" || DIFF="$DIFF $o"; done
rm -rf "$TD"
echo "objects differing from g262U (debug info stripped):$DIFF"
[ "$DIFF" = " ./main.o ./nwoas_agx_broker.o ./usb_dwc3.o" ] || { echo "unexpected object difference"; exit 1; }
echo "g283A: $(stat -f %z "$BIN") B sha256 $(shasum -a 256 "$BIN" | awk '{print $1}')"
[ -z "${WANT:-}" ] || { [ "$(shasum -a 256 "$BIN" | awk '{print $1}')" = "$WANT" ] && echo "g283A reproduced: $WANT" || { echo "g283A differs from WANT"; exit 1; }; }
