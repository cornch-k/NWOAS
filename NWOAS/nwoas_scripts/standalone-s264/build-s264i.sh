#!/bin/bash
# NWOAS S264I: reproducible build of the s264I hypervisor (host only; installs nothing, touches no device)
#   m1n1-s264I = s264H (pmu-cyc/build-pmu.sh s264H = s264G + PMCR1_EL12 cycle-counter fix)
#              + out-s264I/hv2-s264H-to-s264I.patch:
#                  hv-latch-g262U/hv2-g262T-to-g262U.patch unchanged (display.c, hv_agx_scanout_broker.c, nwoas_latch.h)
#                  + s264_default_config(): agx_pool_ipa 0xd00000000 and pwr WFI|SEC_TICK 100 Hz (daily S269)
# then the hash compare, hosttest/test_latch.c (g262U), hosttest/test_pmu_filter.c (g262T) and binary checks.
# usage: build-s264i.sh <new work dir>        H_WORK=<existing work dir of build-pmu.sh s264H> skips s264A..H
#        (build-pmu.sh needs BASE_WORK for s264H: its own default "$WORK/base" fails before mkdir, 11-26)
# The binary is NOT copied anywhere; copy it to out-s264I by hand after checking the printed sha256.
set -eu
HERE="$(cd "$(dirname "$0")" && pwd)"
ROOT="$(cd "$HERE/../.." && pwd)"
WORK="${1:?usage: build-s264i.sh <new work dir>}"
[ -e "$WORK" ] && { echo "work dir exists: $WORK"; exit 2; }
PATCH="$HERE/out-s264I/hv2-s264H-to-s264I.patch"; P_SHA=b240f0ffb2413b3a80673220e82cb8c0c49405680204b6b36a84551b158e5164
H_SHA=e5070a2e3268a04cb0571c96e4ea2ee382efdcf154c6699ee291a0c9ff466949
I_SHA="${S264I_EXPECT_SHA:-35db01bfe1cc81e89a9474c578d1ec23645e063fd82a702ce637aecb274ce140}"
[ "$(shasum -a 256 "$PATCH" | awk '{print $1}')" = "$P_SHA" ] || { echo 'STOP: hv2-s264H-to-s264I.patch differs from the recorded one'; exit 2; }
mkdir -p "$WORK"
H="${H_WORK:-}"
if [ -z "$H" ]; then
    bash "$HERE/build-s264g.sh" "$WORK/g" > "$WORK/build-s264g.log" 2>&1 || { tail -20 "$WORK/build-s264g.log"; exit 1; }
    grep -a '^S264G OFFLINE' "$WORK/build-s264g.log"
    H="$WORK/h"
    BASE_WORK="$WORK/g" bash "$ROOT/nwoas_scripts/pmu-cyc/build-pmu.sh" s264H "$H" > "$WORK/build-s264h.log" 2>&1 \
        || { tail -20 "$WORK/build-s264h.log"; exit 1; }
fi
[ "$(shasum -a 256 "$H/build-s264H/build/m1n1.bin" | awk '{print $1}')" = "$H_SHA" ] || { echo 'STOP: s264H binary is not the recorded one'; exit 2; }
echo "s264H reproduced: $H_SHA"
rsync -a --exclude build "$H/src-s264H/" "$WORK/src-s264I/"
( cd "$WORK/src-s264I" && patch -p1 --no-backup-if-mismatch < "$PATCH" )
S="$WORK/src-s264I/src"
cc -std=gnu11 -Wall -Wextra -I"$S" "$ROOT/nwoas_scripts/hv-latch-g262U/hosttest/test_latch.c" "$S/hv_agx_scanout_broker.c" -o "$WORK/test_latch"
"$WORK/test_latch"
cc -std=gnu11 -Wall -Wextra -I"$S" "$ROOT/nwoas_scripts/pmu-cyc/hosttest/test_pmu_filter.c" -o "$WORK/test_pmu_filter"
"$WORK/test_pmu_filter"
bash "$ROOT/port-j274/gpu/hv/tools-hv2/buildvar.sh" "$WORK/src-s264I" "$WORK/build-s264I" s264I NWOAS_AGX=1
BIN="$WORK/build-s264I/build/m1n1.bin"
python3 -I - "$BIN" <<'PY'
import sys, struct
d = open(sys.argv[1], 'rb').read(); w = struct.unpack('<%dI' % (len(d) // 4), d[:len(d) // 4 * 4])
n = lambda b: sum(1 for x in w if (x & ~0x1f) == b)
print('PMCR1_EL12 (s3_1_c15_c7_2): mrs %d msr %d' % (n(0xD539F740), n(0xD519F740)))
sys.exit(0 if (n(0xD539F740), n(0xD519F740)) == (2, 1) else 1)
PY
G=$(strings -a "$BIN" | grep -c 'NWOAS-DCP-G262U'); echo "G262U log strings in the binary: $G"; [ "$G" -ge 1 ]
echo "s264I: $(stat -f %z "$BIN") B sha256 $(shasum -a 256 "$BIN" | awk '{print $1}')"
[ -z "$I_SHA" ] || { [ "$(shasum -a 256 "$BIN" | awk '{print $1}')" = "$I_SHA" ] && echo "s264I reproduced: $I_SHA" \
    || { echo 's264I binary differs from the recorded one'; exit 1; }; }
