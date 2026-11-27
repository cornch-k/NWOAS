@echo off
echo APPS S10 wait for and read usn sample 2
powershell -NoProfile -Command "$t=0; while(-not (Test-Path C:\NWOAS\apps\usn-out2.txt) -and $t -lt 90){ Start-Sleep 3; $t+=3 }; Start-Sleep 1; Get-Content C:\NWOAS\apps\usn-out2.txt -TotalCount 60"
del /q C:\NWOAS\apps\usn-out2.txt
echo APPS S10 DONE
