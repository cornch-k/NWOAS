@echo off
echo APPS A6 nwgpuprobe18-arm64 tex ui interop present (2798) in the user session, refusal trace
set D=C:\NWOAS\gpucov
set T=C:\NWOAS\apps
> %T%\a6.cmd echo @echo off
>> %T%\a6.cmd echo set APPLE_AGX_UMD_REFUSALS_ONLY=1
>> %T%\a6.cmd echo set APPLE_AGX_UMD_TRACE_FILE=%T%\a6-arm64-trace.log
>> %T%\a6.cmd echo %D%\nwgpuprobe18-arm64.exe tex ui interop present ^> %T%\a6-arm64.txt 2^>^&1
>> %T%\a6.cmd echo echo done^> %T%\a6-done.txt
del /q %T%\a6-done.txt %T%\a6-arm64.txt %T%\a6-arm64-trace.log 2>nul
dir /b %D%\nwgpuprobe18*.exe
powershell -NoProfile -ExecutionPolicy Bypass -File C:\NWOAS\gpucov\usersess.ps1 -Name NWOAS-A6 -Cmd %T%\a6.cmd -Done %T%\a6-done.txt -Timeout 400
powershell -NoProfile -Command "$l=Get-Content C:\NWOAS\apps\a6-arm64.txt; 'LINES '+$l.Count; 'PASS '+($l | ?{ $_ -match 'result=PASS' }).Count; 'FAIL '+($l | ?{ $_ -match 'result=FAIL' }).Count; $l | ?{ $_ -match 'result=FAIL|summary|SUMMARY|total' } | select -First 10"
findstr /b /c:"reject-" %T%\a6-arm64-trace.log | find /c /v ""
echo APPS A6 DONE
