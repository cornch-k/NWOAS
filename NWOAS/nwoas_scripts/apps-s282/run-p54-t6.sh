#!/bin/bash
# P54 turn 6 hardware chain: install 2793, 81-stage probe (arm64), G11 (DIAG 0x900) forward_plus + mobile.
ROOT=/Users/angigyeom/Desktop/DEV/NWOAS/nwoas_scripts; cd $ROOT; J=apps-s282/jobs; mkdir -p apps-s282/runs/G11
W=$(ls -t bt-s268/runs/wrap-*.txt | head -1); L=$(grep -a -o 'S269 DONE link=[^ ]*' $W | tail -1 | sed 's/.*link=//'); O=$(grep -a -o ' out=[^ ]*' $W | tail -1 | cut -d= -f2)
bash apps-s282/run-2793-install.sh $O $L > apps-s282/runs/install-2793-wrap.txt 2>&1
grep -a -E 'VC |S269 DONE|FAIL' apps-s282/runs/install-2793-wrap.txt | cut -c1-100
grep -a -q '30.0.2793.0' apps-s282/runs/install-2793-wrap.txt || { echo STOP no 2793; exit 1; }
Q_MAX=14000 bash apps-s282/q.sh $J/D21-godotinit-2793-arm64.cmd 500 | grep -v USERSESS | cut -c1-330
g11() { sed -e "s/@NAME@/$1/g" -e "s/@METH@/$2/g" -e "s/@DIAG@/$3/g" -e "s/@TAG@/$4/g" $J/D22-godot-g11.tmpl | perl -pe 's/\r?\n/\r\n/' > $J/D22-$1.cmd; Q_MAX=3000 bash apps-s282/q.sh $J/D22-$1.cmd 400 | grep -v USERSESS | cut -c1-300; bash apps-s282/pull-file.sh "C:\\NWOAS\\apps\\p54\\$1-pick.txt" apps-s282/runs/G11/$1-pick.txt | tail -1; }
g11 g11a forward_plus 0x900 2c296d4b; g11 g11b mobile 0x900 0f73df81
echo P54-T6 CHAIN END
