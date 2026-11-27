#!/bin/bash
# NWOAS S287: USB-C DisplayPort alt mode probe WITHOUT Windows.  The Mac mini must be idle at the stage-1 m1n1
# proxy (the state the launchers start from), the portable monitor plugged in the port that is NOT the MacBook
# link.  Chainloads m1n1-g287A (never booted before) exactly as the launchers do, then runs dpalt_probe_s287.py.
#   bash usbc-s287/probe-s287.sh              (plug not upside down: CD3217 Status bit 4 = 0, as read on 2026-11-27)
#   bash usbc-s287/probe-s287.sh --flipped    (if the cable was turned over since)
# Afterwards the Mac mini is left in the chainloaded m1n1 with dcpext running: REBOOT it (the idle start of the
# run-*.sh wrappers does that) before starting Windows.  NOT RUN BY THE AGENT THAT WROTE IT.  HARDWARE-UNVERIFIED.
set -u
ROOT=/Users/angigyeom/Desktop/DEV/NWOAS
M1N1=$ROOT/m1n1_windows
PY="$M1N1/.venv-hv/bin/python3"
HV="$ROOT/nwoas_scripts/usbc-s287/out/m1n1-${NWOAS_S287_HV:-g287B}-agx-hv2-dpalt.bin"   # NWOAS_S287_HV=g287A = the first build
export M1N1DEVICE=/dev/cu.usbmodemC07HL05SQ6NY1 M1N1_KEEP_BAUD=1 PYTHONDONTWRITEBYTECODE=1
export PYTHONPATH="$M1N1/proxyclient"   # proxy_ready.py imports m1n1 (found missing on the first run, 2026-11-27 23:17)
mkdir -p $ROOT/nwoas_scripts/usbc-s287/runs
LOG=$ROOT/nwoas_scripts/usbc-s287/runs/probe-s287-$(date "+%Y%m%d-%H%M%S").txt
[ "$(shasum -a 256 "$HV" | awk '{print $1}')" = "$(awk -v f="$(basename "$HV")" '$2==f{print $1}' $ROOT/nwoas_scripts/usbc-s287/out/SHA256SUMS)" ] || { echo "STOP: HV binary differs from out/SHA256SUMS"; exit 1; }
[ -e "$M1N1DEVICE" ] || { echo "STOP: no proxy device $M1N1DEVICE (the Mac mini is not idle at the m1n1 proxy)"; exit 1; }
echo "S287 probe start $(date '+%H:%M:%S') args=$* HV=$(basename "$HV")" | tee "$LOG"
"$PY" -u "$ROOT/nwoas_scripts/recovery-s126/proxy_ready.py" >> "$LOG" 2>&1 || { echo "STOP: proxy not ready" | tee -a "$LOG"; exit 2; }
"$PY" -u "$M1N1/proxyclient/tools/chainload.py" -r "$HV" >> "$LOG" 2>&1
grep -qa 'Proxy is alive again\|WARNING: chainload confirm' "$LOG" || { echo "STOP: chainload not confirmed (see $LOG)" | tee -a "$LOG"; exit 2; }
perl -e 'alarm 300; exec @ARGV' "$PY" -I -B -u "$ROOT/nwoas_scripts/usbc-s287/dpalt_probe_s287.py" "$@" >> "$LOG" 2>&1
RC=$?
grep -a -E 'NWOAS-ATC1|NWOAS-USBC S287|NWOAS-DPTX|DPTX|dcp:|display:|i2c|rtkit|EPIC|Exception' "$LOG" | cut -c1-240 | tail -160
echo "S287 probe done rc=$RC log=$LOG" | tee -a "$LOG"
exit $RC
