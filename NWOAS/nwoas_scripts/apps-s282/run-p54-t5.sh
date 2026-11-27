#!/bin/bash
# P54 turn 5 hardware chain: install 2792, G9 (swap stage only, arm64), G10a..e with picked trace lines pulled to runs/G10/.
ROOT=/Users/angigyeom/Desktop/DEV/NWOAS/nwoas_scripts; cd $ROOT; J=apps-s282/jobs; mkdir -p apps-s282/runs/G10
W=$(ls -t bt-s268/runs/wrap-*.txt | head -1); L=$(grep -a -o 'S269 DONE link=[^ ]*' $W | tail -1 | sed 's/.*link=//'); O=$(grep -a -o ' out=[^ ]*' $W | tail -1 | cut -d= -f2)
bash apps-s282/run-2792-install.sh $O $L > apps-s282/runs/install-2792-wrap.txt 2>&1
grep -a -E 'VC |S269 DONE|FAIL' apps-s282/runs/install-2792-wrap.txt | cut -c1-100
grep -a -q '30.0.2792.0' apps-s282/runs/install-2792-wrap.txt || { echo STOP no 2792; exit 1; }
for v in 0x145 0x1c5; do sed "s/@V@/$v/g" $J/D19-g9-swap.tmpl | perl -pe 's/\r?\n/\r\n/' > $J/D19-g9-$v.cmd; Q_MAX=6000 bash apps-s282/q.sh $J/D19-g9-$v.cmd 300 | grep -v USERSESS | cut -c1-330; done
g10() { sed -e "s/@NAME@/$1/g" -e "s/@METH@/$2/g" -e "s/@DIAG@/$3/g" -e "s/@TAG@/$4/g" $J/D20-godot-g10.tmpl | perl -pe 's/\r?\n/\r\n/' > $J/D20-$1.cmd; Q_MAX=3000 bash apps-s282/q.sh $J/D20-$1.cmd 400 | grep -v USERSESS | cut -c1-300; bash apps-s282/pull-file.sh "C:\\NWOAS\\apps\\p54\\$1-pick.txt" apps-s282/runs/G10/$1-pick.txt | tail -1; }
g10 g10a forward_plus 0x700 2c296d4b; g10 g10b forward_plus 0x145 2c296d4b; g10 g10c forward_plus 0x1c5 2c296d4b
g10 g10d mobile 0x700 0f73df81; g10 g10e forward_plus 0x700 eb0d061f
echo P54-T5 CHAIN END
