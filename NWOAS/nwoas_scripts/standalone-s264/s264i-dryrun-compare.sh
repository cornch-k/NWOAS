#!/bin/bash
# NWOAS S264I hardware step (a) (copy of s264g-dryrun-compare.sh): s264I HV (= s264H + g262U latch fix + C defaults
# GPU pool 0xd00000000 and power WFI + tick 100 Hz), S280 payload, s264i_compare.py (Python side in the daily S269
# environment).  The s264I HV has never run on the Mac mini: run only with the user present.
# NWOAS S264G hardware step (copy of s264f-dryrun-compare.sh): s264G HV = s264F + 4-2 auto-start code. Chainloaded by the
# MacBook (no "nwoas_autostart=" variable) it behaves exactly as s264F; the same s264f_*.py files are used.
# NWOAS S264F hardware step (copy of s264e-dryrun-compare.sh): s264F HV = s264E + power_module.py in C.
# NWOAS S264E hardware step (copy of s264d-dryrun-compare.sh): s264E HV (S261 module set in C, bounded RTKit/SMC/AFK waits,
# sound protection moderate), S261 Bluetooth payload.
# (the dry-run compare is always the S261 set: Python bt_module.py vs the s264E default plan)
# NWOAS S264D hardware step (a) (copy of s264c-dryrun-compare.sh for the s264D HV + s264D config).
# NWOAS S264C hardware step (a) (copy of s264-dryrun-compare.sh for the s264C HV + s264C config):
# NWOAS S264 hardware step (a): MacBook chainloads the S264 HV, asks the C launcher for a DRY-RUN
# (ADT, boot args, stage-2 map, sysregs, ... nothing executed) and compares it with the Python
# launcher path in the same boot.  The guest is NEVER started.  Afterwards reboot the Mac mini.
# Prologue (gates, chainload, vUART capture) = agxdcp-s259-guest-test.sh.  HARDWARE-UNVERIFIED.
# TOUCHES THE MAC MINI: run only when the orchestrator schedules a hardware slot.
set -eu
ROOT=/Users/angigyeom/Desktop/DEV/NWOAS
M1N1="$ROOT/m1n1_windows"
HERE="$ROOT/nwoas_scripts/standalone-s264"
DEV=/dev/cu.usbmodemC07HL05SQ6NY1
VUART=/dev/cu.usbmodemC07HL05SQ6NY3
PY="$M1N1/.venv-hv/bin/python3"
HV="$ROOT/nwoas_scripts/standalone-s264/out-s264I/m1n1-s264I-agx-hv2-standalone.bin"
HV_SIZE=2605056 HV_SHA=35db01bfe1cc81e89a9474c578d1ec23645e063fd82a702ce637aecb274ce140
PAYLOAD="$ROOT/nwoas_scripts/fw-btmadt-s280/out/s280/m1n1-payload-s280-btmadt.bin"
PAYLOAD_SHA=8b0730fd6787306f4ada28bf858c5c60c846fe47b4777ccc05d318b5a84da158
S244="$ROOT/nwoas_scripts/display-s244"
OUT="$ROOT/nwoas_scripts/logs/s264i-compare-$(date '+%Y%m%d-%H%M%S')"
export M1N1DEVICE="$DEV" M1N1_KEEP_BAUD=1 M1N1_SPLIT_CONSOLE=1 PYTHONDONTWRITEBYTECODE=1
export PYTHONPATH="$M1N1/proxyclient:$ROOT/nwoas_scripts"
export NWOAS_LOG="$OUT.log" NWOAS_LINK_DIR="$OUT.link" NWOAS_HV_IMAGE="$HV"
[ -e "$DEV" ] || { echo 'STOP: direct CDC proxy missing'; exit 1; }
[ -e "$VUART" ] || { echo 'STOP: direct CDC diagnostic pipe missing'; exit 1; }
[ "$(stat -f %z "$HV")" -eq "$HV_SIZE" ]
[ "$(shasum -a 256 "$HV" | awk '{print $1}')" = "$HV_SHA" ]
[ "$(shasum -a 256 "$PAYLOAD" | awk '{print $1}')" = "$PAYLOAD_SHA" ]
( cd "$HERE" && shasum -a 256 -c - ) <<'SUMS'
bab895591f45582252bfe2cdef19cd4a79338a985a6c64b419398352534cddcb  s264_common.py
c40f1d0dbcfca1ea2dcbdcdf67caac58271b161cd76ada80fa5859f6c7d25431  s264_pyref.py
1b60292cf5b7e7e6e7ce9d497e2382d8fcb53d736796572e36e354b7f515934d  s264c.py
d3fa010e7b3b1cdd3f5f1b2c2aeca8647d86033372ea383130fac79615864f7a  s264d.py
9d7cd0de5d88e7a3dfb11b73c0d5eeb1f48863f73e2ad0b4d77a59e6bc4108cf  s264e.py
b8537756e06a6d0c5961091df0ccc824fa50944cbd9583c39aa2fc18da990a7f  s264f.py
1e992c1619c0fae98743b30940491cef11aad4ced9e109d703696fb54538b43e  s264i.py
251222bd0aa9327868e46386a84ec744c2d7ff80386de30dc4aefd38d5c75fc0  s264i_compare.py
SUMS
[ "$(md5 -q "$ROOT/experiments/tahoe-afk-20260906/m1n1-dcp-defer.bin")" = 7bec0225edc101857be3b7f195dd7357 ]
if /usr/sbin/lsof -t "$DEV" "$VUART" >/dev/null 2>&1; then echo 'STOP: CDC pipe busy'; exit 1; fi
VUART_PID=
cleanup() { [ -z "$VUART_PID" ] || { kill "$VUART_PID" >/dev/null 2>&1 || true; wait "$VUART_PID" >/dev/null 2>&1 || true; }; }
trap cleanup EXIT HUP TERM
trap ':' INT
echo "Log: $OUT.log"
"$PY" -u "$ROOT/nwoas_scripts/recovery-s126/proxy_ready.py" >> "$OUT.log" 2>&1
PROBE_RC=0
"$PY" -B -u "$S244/probe_fw135_s244.py" > "$OUT.probe" 2>&1 || PROBE_RC=$?
cat "$OUT.probe" >> "$OUT.log"
[ "$PROBE_RC" -eq 0 ] || { echo "STOP: S244 probe exit $PROBE_RC; nothing chainloaded"; exit 1; }
"$PY" -u "$M1N1/proxyclient/tools/chainload.py" -r "$HV" >> "$OUT.log" 2>&1
grep -qa 'Proxy is alive again\|WARNING: chainload confirm' "$OUT.log" || exit 2
"$PY" -u "$ROOT/nwoas_scripts/baud-s144/capture_vuart.py" --port "$VUART" --output "$OUT.vuart" --ignore-sigint &
VUART_PID=$!
set +e
"$PY" -B -u "$HERE/s264i_compare.py" --payload "$PAYLOAD" --out "$OUT" 2>&1 | tee -a "$OUT.log"
RC=${PIPESTATUS[0]}
set -e
echo "[S264I] result table: $OUT/compare.md (exit $RC). The Mac mini must be rebooted now."
exit "$RC"
