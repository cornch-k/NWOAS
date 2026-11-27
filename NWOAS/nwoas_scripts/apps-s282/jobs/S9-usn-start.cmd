@echo off
echo APPS S9 start usn sampler (detached)
del /q C:\NWOAS\apps\usn-out.txt 2>nul
powershell -NoProfile -Command "Start-Process powershell -ArgumentList '-NoProfile','-ExecutionPolicy','Bypass','-File','C:\NWOAS\apps\usn_sample.ps1' -WindowStyle Hidden"
echo APPS S9 DONE
