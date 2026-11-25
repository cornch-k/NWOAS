@echo off
rem SAC T13 (2026-11-26, user approved in chat): Smart App Control off = VerifiedAndReputablePolicyState 0, nothing else.
echo SAC T13 BEGIN
reg query "HKLM\SYSTEM\CurrentControlSet\Control\CI\Policy" /v VerifiedAndReputablePolicyState
reg add "HKLM\SYSTEM\CurrentControlSet\Control\CI\Policy" /v VerifiedAndReputablePolicyState /t REG_DWORD /d 0 /f
echo SAC T13 REG ADD EXIT %ERRORLEVEL%
reg query "HKLM\SYSTEM\CurrentControlSet\Control\CI\Policy"
echo SAC T13 DONE
exit /b 0
