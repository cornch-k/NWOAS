#!/bin/bash
# NWOAS 4-2 (s264I, 2026-11-26) step 3: can the MacBook catch the s264I auto-start window and bring D4 back?
# Rehearsal state only (ESP m1n1/boot.bin is still D4; m1n1/nwoas-s264i.bin + S280 payload are on the ESP).
# Windows is never started.  Per round: D4 proxy -> chainload_nonop.py stage1-42i.bin (no host bytes) ->
# catch_s264i.py (waits for the proxy device to go and come back, then sends one nop at once) ->
# probe_running_image.py (is it s264I?) -> NY3 must show no "auto-start" launch -> chainload.py D4 -> D4 probe.
#   bash run-catch-s264i.sh <old launcher .out> <old .link> [rounds=5]   (Windows running: W4 first)
#   bash run-catch-s264i.sh idle - [rounds]                               (Mac mini already in the D4 proxy)
# Ends with the daily S269 boot (bt-s268/run-s269.sh idle -, detached, judged by "S269 DONE").
# rc: 0 every round caught and D4 back | 2 a round missed (s264I auto-started: the user must restart Windows)
#     3 D4 did not come back | 1 STOP before anything
set -u
ROOT=/Users/angigyeom/Desktop/DEV/NWOAS
M1N1="$ROOT/m1n1_windows"; S="$ROOT/nwoas_scripts"
HERE="$S/standalone-s264/stage1"
DEV=/dev/cu.usbmodemC07HL05SQ6NY1; VUART=/dev/cu.usbmodemC07HL05SQ6NY3
PY="$M1N1/.venv-hv/bin/python3"; S244="$S/display-s244"
ST1="$HERE/rehearsal/stage1-42i.bin"; IMG="$HERE/esp-42i/nwoas-s264i.bin"; D4="$HERE/esp-4-1/boot.bin"
N="${3:-5}"
R=$S/standalone-s264/runs; mkdir -p $R
RES=$R/catch-s264i-$(date +%Y%m%d-%H%M%S).txt
say() { echo "$(date '+%H:%M:%S') $*" | tee -a $RES; }
export M1N1DEVICE="$DEV" M1N1_KEEP_BAUD=1 M1N1_SPLIT_CONSOLE=1 PYTHONDONTWRITEBYTECODE=1
export PYTHONPATH="$M1N1/proxyclient:$S"
( cd "$HERE" && shasum -a 256 -c --quiet SHA256SUMS && shasum -a 256 -c --quiet SHA256SUMS-s264i ) || { say "STOP: stage-1 files changed"; exit 1; }
[ "$(md5 -q "$D4")" = 7bec0225edc101857be3b7f195dd7357 ] || { say "STOP: esp-4-1/boot.bin is not D4"; exit 1; }
if [ "$1" != idle ]; then
    python3 -I $S/transport-s123/queue_job.py $2 $S/layout-s231/jobs/W4-restart.cmd >/dev/null || { say "ABORT queue W4"; exit 1; }
    for i in $(seq 1 200); do grep -q "LAUNCHER EXIT" $1 && break; sleep 2; done
    grep -q "LAUNCHER EXIT" $1 || { say "ABORT old launcher did not exit"; exit 1; }
    for i in $(seq 1 90); do [ -e $DEV ] && [ -e $VUART ] && break; sleep 2; done
    sleep 6; say "old launcher exited, D4 expected"
fi
fail=0; nojump=0; k=0
while [ $k -lt $N ]; do k=$((k+1))
    O=$R/catch-s264i-round$k-$(date +%H%M%S)
    "$PY" -u $S/recovery-s126/proxy_ready.py >> $O.log 2>&1
    RC=0; "$PY" -B -u "$S244/probe_fw135_s244.py" > $O.probe-d4 2>&1 || RC=$?
    [ $RC -eq 0 ] || { say "round $k STOP: not in the D4 proxy (probe $RC)"; fail=3; break; }
    : > $O.vuart
    "$PY" -u $S/baud-s144/capture_vuart.py --port $VUART --output $O.vuart --ignore-sigint & VP=$!
    sleep 1
    "$PY" -B -u "$HERE/catch_s264i.py" > $O.catch 2>&1 & CP=$!
    sleep 0.3
    "$PY" -u "$HERE/chainload_nonop.py" -r "$ST1" >> $O.log 2>&1 || true
    wait $CP; CRC=$?
    say "round $k catch rc=$CRC $(tail -1 $O.catch)"
    if [ $CRC -eq 3 ]; then k=$((k-1)); RC=0; "$PY" -B -u "$S244/probe_fw135_s244.py" > $O.probe-still 2>&1 || RC=$?
        if [ $RC -eq 0 ]; then nojump=$((nojump+1)); say "round $k JUMP NOT TAKEN (device never left, D4 still answers; Windows not started) - retry ($nojump)";
            kill $VP >/dev/null 2>&1; wait $VP 2>/dev/null; [ $nojump -le 3 ] || { fail=3; break; }; sleep 3; continue; fi; fi
    RC=0; "$PY" -B -u "$HERE/probe_running_image.py" "$IMG" "NWOAS-S264G: waiting" >> $O.log 2>&1 || RC=$?
    sleep 2; kill $VP >/dev/null 2>&1; wait $VP 2>/dev/null
    AUTO=$(grep -a -c 'auto-start: nowin\|S264 entering guest' $O.vuart)
    say "round $k running image s264I probe rc=$RC, NY3 auto-start/guest lines=$AUTO, host-seen lines=$(grep -a -c 'host seen' $O.vuart)"
    if [ $CRC -ne 0 ] || [ $AUTO -ne 0 ]; then say "round $k MISSED: s264I may be starting Windows"; fail=2; break; fi
    "$PY" -u "$M1N1/proxyclient/tools/chainload.py" -r "$D4" >> $O.log 2>&1 || true
    sleep 3
    for i in $(seq 1 30); do [ -e $DEV ] && break; sleep 1; done
    "$PY" -u $S/recovery-s126/proxy_ready.py >> $O.log 2>&1
    RC=0; "$PY" -B -u "$S244/probe_fw135_s244.py" > $O.probe-back 2>&1 || RC=$?
    say "round $k D4 back probe rc=$RC"
    [ $RC -eq 0 ] || { fail=3; break; }
done
say "CATCH SUMMARY fail=$fail rounds=$N"
grep -a 'catch rc=' $RES | sed 's/.*catch rc=//' | tee -a $RES >/dev/null
if [ $fail -ne 2 ]; then
    T=$R/boot-after-catch-$(date +%H%M%S).txt
    (nohup bash $S/bt-s268/run-s269.sh idle - > $T 2>&1 &)
    for i in $(seq 1 240); do grep -a -q -E "S269 DONE|ABORT" $T && break; sleep 5; done
    say "daily boot: $(grep -a -E 'S269 DONE|ABORT' $T | tail -1 | cut -c1-200)"
fi
exit $fail
