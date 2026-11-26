#!/bin/bash
# apps-s282/pull-image.sh <windows image path> <local .jpg>: fetch a picture from the Mac mini as a JPEG (max width 1600) through a job log
set -u
ROOT=/Users/angigyeom/Desktop/DEV/NWOAS/nwoas_scripts; J=$ROOT/apps-s282/jobs/_pull.cmd
cat > $J <<EOF
@echo off
echo APPS PULL IMAGE $1
powershell -NoProfile -Command "Add-Type -AssemblyName System.Drawing; \$i=[Drawing.Image]::FromFile('$1'); \$w=[Math]::Min(1600,\$i.Width); \$h=[int](\$i.Height*\$w/\$i.Width); \$b=New-Object Drawing.Bitmap \$i,\$w,\$h; \$b.Save('C:\NWOAS\apps\_pull.jpg',[Drawing.Imaging.ImageFormat]::Jpeg); 'SRC '+\$i.Width+'x'+\$i.Height"
del /q C:\NWOAS\apps\_pull.b64 2>nul
certutil -f -encode C:\NWOAS\apps\_pull.jpg C:\NWOAS\apps\_pull.b64 >nul
echo PULL BEGIN-BASE64
findstr /v /c:"-----" C:\NWOAS\apps\_pull.b64
echo PULL END-BASE64
EOF
Q_MAX=120 bash $ROOT/apps-s282/q.sh $J 200 | head -3
R=$(ls -t $ROOT/apps-s282/runs/_pull-*.txt | head -1)
awk '/PULL END-BASE64/{p=0} p{print} /PULL BEGIN-BASE64/{p=1}' "$R" | base64 -D > "$2" && rm "$R" $J && ls -la "$2"
