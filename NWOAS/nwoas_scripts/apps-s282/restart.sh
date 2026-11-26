#!/bin/bash
# apps-s282/restart.sh: restart Windows through the daily launcher (W4 on the current link), wait for S269 DONE.
ROOT=/Users/angigyeom/Desktop/DEV/NWOAS/nwoas_scripts
W=$(ls -t $ROOT/bt-s268/runs/wrap-*.txt | head -1); L=$(grep -a -o 'S269 DONE link=[^ ]*' $W | tail -1 | sed 's/.*link=//'); O=$(grep -a -o ' out=[^ ]*' $W | tail -1 | cut -d= -f2)
F=$ROOT/bt-s268/runs/wrap-$(date +%Y%m%d-%H%M%S).txt
(nohup bash $ROOT/bt-s268/run-s269.sh $O $L > $F 2>&1 &)
until grep -q -E 'S269 DONE|ABORT' $F; do sleep 6; done
grep -a -E 'S269 DONE|ABORT|pool armed' $F | cut -c1-110
