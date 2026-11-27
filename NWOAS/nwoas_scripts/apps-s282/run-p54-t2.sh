#!/bin/bash
# P54 turn 2 hardware chain: install 2789, probe, Godot with each DIAG value (forward_plus), mobile once.
ROOT=/Users/angigyeom/Desktop/DEV/NWOAS/nwoas_scripts; cd $ROOT
W=$(ls -t bt-s268/runs/wrap-*.txt | head -1); L=$(grep -a -o 'S269 DONE link=[^ ]*' $W | tail -1 | sed 's/.*link=//'); O=$(grep -a -o ' out=[^ ]*' $W | tail -1 | cut -d= -f2)
bash apps-s282/run-2789-install.sh $O $L > apps-s282/runs/install-2789-wrap.txt 2>&1
grep -a -E 'VC |S269 DONE|FAIL' apps-s282/runs/install-2789-wrap.txt | cut -c1-100
Q_MAX=14000 bash apps-s282/q.sh apps-s282/jobs/D9-godotinit-2789.cmd 400 | grep -v USERSESS | cut -c1-260
for d in 0 0x1 0x2 0x4 0x8 0x10; do sed -e "s/@METH@/forward_plus/g" -e "s/@DIAG@/$d/g" apps-s282/jobs/D10-godot-diag.tmpl > apps-s282/jobs/D10-godot-fp-$d.cmd; Q_MAX=1500 bash apps-s282/q.sh apps-s282/jobs/D10-godot-fp-$d.cmd 260 | grep -a -E 'APPS D10 GODOT|NWGD|SIZE|KILLED|Q T' | cut -c1-160; done
sed -e "s/@METH@/mobile/g" -e "s/@DIAG@/0/g" apps-s282/jobs/D10-godot-diag.tmpl > apps-s282/jobs/D10-godot-mobile-0.cmd; Q_MAX=1500 bash apps-s282/q.sh apps-s282/jobs/D10-godot-mobile-0.cmd 260 | grep -a -E 'APPS D10 GODOT|NWGD|SIZE|KILLED|Q T' | cut -c1-160
echo P54-T2 CHAIN END
