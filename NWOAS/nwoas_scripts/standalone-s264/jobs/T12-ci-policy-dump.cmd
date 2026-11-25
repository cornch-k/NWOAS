@echo off
rem SAC T12 (read only): full dump of HKLM\SYSTEM\CurrentControlSet\Control\CI\Policy (baseline before turning Smart App Control off)
echo SAC T12 BEGIN
reg query "HKLM\SYSTEM\CurrentControlSet\Control\CI\Policy" /s
reg query "HKLM\SYSTEM\CurrentControlSet\Control\CI" /v * 2>nul
echo SAC T12 DONE
exit /b 0
