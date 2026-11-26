#!/bin/bash
# apps-s282/push.sh <local file> <windows path>: send a small file to the Mac mini through the job channel
# (gzip + base64 in 3 KB pieces, one job per piece, certutil -decode + tar on the last one).  Small files only.
set -u
ROOT=/Users/angigyeom/Desktop/DEV/NWOAS/nwoas_scripts; SRC=$1; DST=$2
TMP=$(mktemp -d); N=$(basename "$SRC")
( cd "$(dirname "$SRC")" && tar -czf $TMP/p.tgz "$N" ) && base64 -i $TMP/p.tgz | fold -w 76 > $TMP/p.b64
split -l 34 $TMP/p.b64 $TMP/c.
i=0; total=$(ls $TMP/c.* | wc -l | tr -d ' ')
for c in $TMP/c.*; do i=$((i+1)); J=$ROOT/apps-s282/jobs/_push.cmd
  { echo "@echo off"; [ $i = 1 ] && echo "del /q C:\\NWOAS\\apps\\_p.b64 2>nul"
    while read -r l; do echo "echo $l>>C:\\NWOAS\\apps\\_p.b64"; done < $c
    if [ $i = $total ]; then echo "certutil -f -decode C:\\NWOAS\\apps\\_p.b64 C:\\NWOAS\\apps\\_p.tgz >nul"
      echo "tar -xzf C:\\NWOAS\\apps\\_p.tgz -C C:\\NWOAS\\apps"; echo "if /i not \"C:\\NWOAS\\apps\\$N\"==\"$DST\" move /y C:\\NWOAS\\apps\\$N $DST >nul"
      echo "certutil -hashfile $DST SHA256 | findstr /v /i \"hash certutil\""; fi
    echo "echo PUSH $i/$total"; } > $J
  Q_MAX=300 bash $ROOT/apps-s282/q.sh $J 120 | tail -2 | tr '\n' ' '; echo; done
shasum -a 256 "$SRC" | cut -c1-64; rm -r $TMP $ROOT/apps-s282/jobs/_push.cmd
