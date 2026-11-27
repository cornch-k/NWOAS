#!/bin/bash
# apps-s282/pull-file.sh <windows file path> <local path>: fetch one file (gzip is not available there; plain base64) through a job log.  Keep files under ~600 KB.
set -u
ROOT=/Users/angigyeom/Desktop/DEV/NWOAS/nwoas_scripts; J=$ROOT/apps-s282/jobs/_pullf.cmd
printf '@echo off\r\necho APPS PULL FILE %s\r\ndel /q C:\\NWOAS\\apps\\_pullf.b64 2>nul\r\ncertutil -f -encode "%s" C:\\NWOAS\\apps\\_pullf.b64 >nul\r\necho PULL BEGIN-BASE64\r\nfindstr /v /c:"-----" C:\\NWOAS\\apps\\_pullf.b64\r\necho PULL END-BASE64\r\n' "$1" "$1" > $J
Q_MAX=20 bash $ROOT/apps-s282/q.sh $J 300 | head -2
R=$(ls -t $ROOT/apps-s282/runs/_pullf-*.txt | head -1)
awk '/PULL END-BASE64/{p=0} p{print} /PULL BEGIN-BASE64/{p=1}' "$R" | tr -d '\r' | base64 -D > "$2" && rm "$R" $J && ls -la "$2"
