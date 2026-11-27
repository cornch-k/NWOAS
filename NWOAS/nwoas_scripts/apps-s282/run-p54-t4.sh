#!/bin/bash
# P54 turn 4 hardware chain: install 2791, probe arm64 + x64 (71 stages), G8a..G8i.
ROOT=/Users/angigyeom/Desktop/DEV/NWOAS/nwoas_scripts; cd $ROOT; J=apps-s282/jobs
W=$(ls -t bt-s268/runs/wrap-*.txt | head -1); L=$(grep -a -o 'S269 DONE link=[^ ]*' $W | tail -1 | sed 's/.*link=//'); O=$(grep -a -o ' out=[^ ]*' $W | tail -1 | cut -d= -f2)
bash apps-s282/run-2791-install.sh $O $L > apps-s282/runs/install-2791-wrap.txt 2>&1
grep -a -E 'VC |S269 DONE|FAIL' apps-s282/runs/install-2791-wrap.txt | cut -c1-100
grep -a -q '30.0.2791.0' apps-s282/runs/install-2791-wrap.txt || { echo STOP no 2791; exit 1; }
bash apps-s282/push.sh ../vm-share/media/nwoas/out/j274-full-20261127-1400-p54/nwd3d12_godotinit-x64.exe 'C:\NWOAS\apps\p54\nwd3d12_godotinit-x64.exe' 2>&1 | tail -2
for a in arm64 x64; do sed "s/@ARCH@/$a/g" $J/D17-godotinit-2791.tmpl | perl -pe 's/\r?\n/\r\n/' > $J/D17-godotinit-2791-$a.cmd; Q_MAX=14000 bash apps-s282/q.sh $J/D17-godotinit-2791-$a.cmd 500 | grep -v USERSESS | cut -c1-300; done
g8() { sed -e "s/@NAME@/$1/g" -e "s/@METH@/$2/g" -e "s/@DIAG@/$3/g" -e "s/@TAG@/$4/g" $J/D18-godot-g8.tmpl | perl -pe 's/\r?\n/\r\n/' > $J/D18-$1.cmd; Q_MAX=3000 bash apps-s282/q.sh $J/D18-$1.cmd 300 | grep -v USERSESS | cut -c1-300; }
g8 g8a forward_plus 0x100 eb0d061f; g8 g8b forward_plus 0x145 eb0d061f; g8 g8c forward_plus 0x1c5 eb0d061f
g8 g8d forward_plus 0x100 2c296d4b; g8 g8e forward_plus 0x145 2c296d4b; g8 g8f forward_plus 0x1c5 2c296d4b
g8 g8g mobile 0x100 ""; g8 g8h mobile 0x145 ""; g8 g8i mobile 0x1c5 ""
echo P54-T4 CHAIN END
