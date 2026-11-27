#!/bin/bash
# P54 turn 8 hardware chain: install 2795, 86-stage probe, probe with DIAG 0x8000, G15a/b (Godot DIAG 0x8100).
ROOT=/Users/angigyeom/Desktop/DEV/NWOAS/nwoas_scripts; cd $ROOT; J=apps-s282/jobs; mkdir -p apps-s282/runs/G15
bash apps-s282/run-2795-install.sh $1 $2 > apps-s282/runs/install-2795-wrap.txt 2>&1
grep -a -E 'VC |S269 DONE|FAIL' apps-s282/runs/install-2795-wrap.txt | cut -c1-100
grep -a -q '30.0.2795.0' apps-s282/runs/install-2795-wrap.txt || { echo STOP no 2795; exit 1; }
Q_MAX=14000 bash apps-s282/q.sh $J/D26-godotinit-2795-arm64.cmd 500 | grep -v USERSESS | cut -c1-330
Q_MAX=6000 bash apps-s282/q.sh $J/D27-g15p.cmd 500 | grep -v USERSESS | cut -c1-420
g() { sed -e "s/@NAME@/$1/g" -e "s/@METH@/$2/g" -e "s/@DIAG@/$3/g" -e "s/@TAG@/$4/g" -e "s/@DUMP@/$5/g" $J/D28-godot-g15.tmpl | perl -pe 's/\r?\n/\r\n/' > $J/D28-$1.cmd; Q_MAX=3000 bash apps-s282/q.sh $J/D28-$1.cmd 400 | grep -v USERSESS | cut -c1-300; bash apps-s282/pull-file.sh "C:\\NWOAS\\apps\\p54\\$1-pick.txt" apps-s282/runs/G15/$1-pick.txt | tail -1; }
g g15a forward_plus 0x8100 2c296d4b 0; g g15b mobile 0x8100 0f73df81 0
echo P54-T8 CHAIN END
