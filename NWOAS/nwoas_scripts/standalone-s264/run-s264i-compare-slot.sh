#!/bin/bash
# S264I: copy of run-s264g-compare-slot.sh with the s264I hardware step (HV never run on the Mac mini: user present only).
# S264E (copy of run-s264d-compare-slot.sh; was: copy of run-s264c-compare-slot.sh): restart running Windows (W4) -> wait launcher exit -> S264C dry-run compare -> S268 daily boot (idle)
# 2026-11-21: return boot is the daily S269 (bt-s268/run-s269.sh, GPU pool on), was run-s268.sh
#   bash standalone-s264/run-s264g-compare-slot.sh <old .out> <old .link>
# (copy of run-s264-compare-slot.sh; the return boot is the S268 daily stack bt-s268/run-s268.sh, not S259)
set -u
ROOT=/Users/angigyeom/Desktop/DEV/NWOAS/nwoas_scripts; R=$ROOT/standalone-s264/runs; mkdir -p $R
RES=$R/slot-s264i-$(date +%Y%m%d-%H%M%S).txt
say() { echo "$(date '+%H:%M:%S') $*" | tee -a $RES; }
python3 -I $ROOT/transport-s123/queue_job.py $2 $ROOT/layout-s231/jobs/W4-restart.cmd >/dev/null || { say "ABORT queue W4"; exit 3; }
for i in $(seq 1 200); do grep -q "LAUNCHER EXIT" $1 && break; sleep 2; done
grep -q "LAUNCHER EXIT" $1 || { say "ABORT old launcher did not exit"; exit 4; }
say "old launcher exited"
for i in $(seq 1 90); do [ -e /dev/cu.usbmodemC07HL05SQ6NY1 ] && [ -e /dev/cu.usbmodemC07HL05SQ6NY3 ] && break; sleep 2; done
sleep 6
caffeinate -i bash $ROOT/standalone-s264/s264i-dryrun-compare.sh >> $RES 2>&1; say "compare rc=$?"
T=$R/boot-$(date +%H%M%S).txt
(nohup bash $ROOT/bt-s268/run-s269.sh idle - > $T 2>&1 &)
for i in $(seq 1 240); do grep -a -q -E "S269 DONE|ABORT" $T && break; sleep 5; done
cat $T >> $RES
if ! grep -a -q "S269 DONE" $T; then say "retry idle boot"; T2=$R/boot2-$(date +%H%M%S).txt
  (nohup bash $ROOT/bt-s268/run-s269.sh idle - > $T2 2>&1 &)
  for i in $(seq 1 240); do grep -a -q -E "S269 DONE|ABORT" $T2 && break; sleep 5; done; cat $T2 >> $RES; T=$T2; fi
say "SLOT DONE $(grep -a 'S269 DONE' $T | tail -1)"
