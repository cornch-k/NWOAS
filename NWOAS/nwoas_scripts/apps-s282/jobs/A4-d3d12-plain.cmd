@echo off
echo APPS A4 D3D12 PLAIN (2780): nwgpuprobe18-arm64 d3d12 in the user session, full output + UMD refusal trace
set D=C:\NWOAS\gpucov
set T=C:\NWOAS\apps
if not exist %T% md %T%
icacls %T% /grant *S-1-5-32-545:(OI)(CI)M /T >nul
dir /b %D%\nwgpuprobe1*-arm64.exe
> %T%\a4.cmd echo @echo off
>> %T%\a4.cmd echo set APPLE_AGX_UMD_TRACE_FILE=%T%\a4-umd.log
>> %T%\a4.cmd echo set APPLE_AGX_UMD_REFUSALS_ONLY=1
>> %T%\a4.cmd echo set APPLE_AGX_UMD_TRACE_SYNC=1
>> %T%\a4.cmd echo %D%\nwgpuprobe18-arm64.exe d3d12 ^> %T%\a4-out.txt 2^>^&1
>> %T%\a4.cmd echo echo done^> %T%\a4-done.txt
del /q %T%\a4-done.txt %T%\a4-out.txt %T%\a4-umd.log 2>nul
powershell -NoProfile -ExecutionPolicy Bypass -File %D%\usersess.ps1 -Name NWOAS-A4 -Cmd %T%\a4.cmd -Done %T%\a4-done.txt -Timeout 300
echo ---- OUT
type %T%\a4-out.txt
echo ---- UMD TRACE (last 60)
powershell -NoProfile -Command "if(Test-Path C:\NWOAS\apps\a4-umd.log){ $l=Get-Content C:\NWOAS\apps\a4-umd.log; 'lines='+$l.Count; $l | select -Last 60 } else { 'NO TRACE FILE' }"
echo APPS A4 DONE
