@echo off
echo APPS B9 TRACE DUMP: the whole b8 UMD trace in order (GLon12 context creation on 2780)
powershell -NoProfile -Command "Get-Content C:\NWOAS\apps\b8-umd.log | %%{ ($_ -replace ' pid=\d+ tid=\d+ session=1 qpc=\d+','') }"
echo APPS B9 DONE
