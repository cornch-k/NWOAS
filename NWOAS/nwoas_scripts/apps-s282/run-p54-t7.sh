#!/bin/bash
# P54 turn 7 hardware chain: install 2794, G12 (probe NIR diag x3 + dump all), G13a/b (Godot dump + depth), G14a/b/c (Godot NIR diag).
ROOT=/Users/angigyeom/Desktop/DEV/NWOAS/nwoas_scripts; cd $ROOT; J=apps-s282/jobs; mkdir -p apps-s282/runs/G13
bash apps-s282/run-2794-install.sh $1 $2 > apps-s282/runs/install-2794-wrap.txt 2>&1
grep -a -E 'VC |S269 DONE|FAIL' apps-s282/runs/install-2794-wrap.txt | cut -c1-100
grep -a -q '30.0.2794.0' apps-s282/runs/install-2794-wrap.txt || { echo STOP no 2794; exit 1; }
for v in 0x1045 0x2045 0x3045; do sed "s/@V@/$v/g" $J/D23-g12.tmpl | perl -pe 's/\r?\n/\r\n/' > $J/D23-g12-$v.cmd; Q_MAX=6000 bash apps-s282/q.sh $J/D23-g12-$v.cmd 300 | grep -v USERSESS | cut -c1-330; done
g() { sed -e "s/@NAME@/$1/g" -e "s/@METH@/$2/g" -e "s/@DIAG@/$3/g" -e "s/@TAG@/$4/g" -e "s/@DUMP@/$5/g" $J/D24-godot-g13.tmpl | perl -pe 's/\r?\n/\r\n/' > $J/D24-$1.cmd; Q_MAX=3000 bash apps-s282/q.sh $J/D24-$1.cmd 400 | grep -v USERSESS | cut -c1-300; bash apps-s282/pull-file.sh "C:\\NWOAS\\apps\\p54\\$1-pick.txt" apps-s282/runs/G13/$1-pick.txt | tail -1; }
D=2c296d4b,eb0d061f,313e3dde,38203963,0f73df81,c018faf1
g g13a forward_plus 0x4100 2c296d4b $D; g g13b mobile 0x4100 0f73df81 $D
g g14a forward_plus 0x1145 2c296d4b 0; g g14b forward_plus 0x2145 2c296d4b 0; g g14c forward_plus 0x3145 2c296d4b 0
echo P54-T7 CHAIN END
