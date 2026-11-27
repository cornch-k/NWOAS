#!/bin/bash
# P54 turn 3 hardware chain: install 2790, then the 65-stage probe (arm64).
ROOT=/Users/angigyeom/Desktop/DEV/NWOAS/nwoas_scripts; cd $ROOT
W=$(ls -t bt-s268/runs/wrap-*.txt | head -1); L=$(grep -a -o 'S269 DONE link=[^ ]*' $W | tail -1 | sed 's/.*link=//'); O=$(grep -a -o ' out=[^ ]*' $W | tail -1 | cut -d= -f2)
bash apps-s282/run-2790-install.sh $O $L > apps-s282/runs/install-2790-wrap.txt 2>&1
grep -a -E 'VC |S269 DONE|FAIL' apps-s282/runs/install-2790-wrap.txt | cut -c1-100
Q_MAX=14000 bash apps-s282/q.sh apps-s282/jobs/D12-godotinit-2790.cmd 500 | grep -v USERSESS | cut -c1-300
echo P54-T3 CHAIN END
