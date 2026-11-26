#!/bin/bash
# apps-s282/q.sh <job.cmd> [wait_s]: queue one job on the newest S269 boot's link, wait for its completion event,
# print the log as UTF-8 and keep a copy under apps-s282/runs.  One job at a time (queue_job refuses otherwise).
ROOT=/Users/angigyeom/Desktop/DEV/NWOAS/nwoas_scripts
W=$(ls -t $ROOT/bt-s268/runs/wrap-*.txt $ROOT/bt-s268/runs/run-s269-*.txt 2>/dev/null | head -1)
L=${NWOAS_LINK:-$(grep -a -o 'S269 DONE link=[^ ]*' "$W" | tail -1 | sed 's/.*link=//')}
[ -d "$L" ] || { echo "Q NO LINK ($W)"; exit 2; }
OUT=$(python3 -I $ROOT/transport-s123/queue_job.py "$L" "$1") || { echo "Q QUEUE FAILED"; exit 3; }
J=${OUT##* }
for i in $(seq 1 $(( ${2:-300} / 3 ))); do grep -q "\"job\": $J, \"kind\": 3" $L/events.jsonl && break; sleep 3; done
grep -q "\"job\": $J, \"kind\": 3" $L/events.jsonl || { echo "Q TIMEOUT job $J (still running on the Mac mini)"; exit 4; }
R=$ROOT/apps-s282/runs/$(basename "$1" .cmd)-$(date +%Y%m%d-%H%M%S).txt
iconv -c -f CP949 -t UTF-8 $L/job-$J.log | tr -d '\r' > $R
echo "Q job $J done -> $R"; head -c ${Q_MAX:-6000} $R
