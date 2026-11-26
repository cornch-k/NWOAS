@echo off
echo APPS G1 OPENGL ICD (2781): nwgl_smoke.exe + glinfo2.ps1 in the user session, UMD refusal trace, loaded GL modules
set T=C:\NWOAS\apps
> %T%\g1.cmd echo @echo off
>> %T%\g1.cmd echo set APPLE_AGX_UMD_TRACE_FILE=%T%\g1-umd.log
>> %T%\g1.cmd echo set APPLE_AGX_UMD_REFUSALS_ONLY=1
>> %T%\g1.cmd echo C:\NWOAS\drop\agx-j274-2781\nwgl_smoke.exe ^> %T%\g1-smoke.txt 2^>^&1
>> %T%\g1.cmd echo echo smoke_rc=%%errorlevel%%^>^> %T%\g1-smoke.txt
>> %T%\g1.cmd echo powershell -NoProfile -ExecutionPolicy Bypass -File %T%\glinfo2.ps1 ^> %T%\g1-info.txt 2^>^&1
>> %T%\g1.cmd echo echo done^> %T%\g1-done.txt
del /q %T%\g1-done.txt %T%\g1-smoke.txt %T%\g1-info.txt %T%\g1-umd.log 2>nul
powershell -NoProfile -ExecutionPolicy Bypass -File C:\NWOAS\gpucov\usersess.ps1 -Name NWOAS-G1 -Cmd %T%\g1.cmd -Done %T%\g1-done.txt -Timeout 240
echo ---- SMOKE
type %T%\g1-smoke.txt
echo ---- INFO
type %T%\g1-info.txt
powershell -NoProfile -Command "if(Test-Path C:\NWOAS\apps\g1-umd.log){ $l=Get-Content C:\NWOAS\apps\g1-umd.log; 'G1 umd lines='+$l.Count; $l | ?{ $_ -match '^reject|set-error' } | select -First 10 | %%{ 'G1 R '+($_ -replace ' pid=\d+ tid=\d+ session=1 qpc=\d+','') } } else { 'G1 NO UMD TRACE' }; Get-WinEvent -FilterHashtable @{LogName='Application'; StartTime=(Get-Date).AddMinutes(-6)} -EA 0 | ?{ $_.Id -in 1000,1001 } | select -First 3 | %%{ 'G1 EVT '+(($_.Message -replace '\s+',' ')+(' '*400)).Substring(0,400).Trim() }"
echo APPS G1 DONE
