@echo off
echo APPS D17 G1: nwd3d12_godotinit arm64 (2797, 101 stages) in the user session, refusal trace
set T=C:\NWOAS\apps\p54
if not exist %T% md %T%
icacls %T% /grant *S-1-5-32-545:(OI)(CI)M /T >nul
if exist C:\NWOAS\drop\agx-j274-2797\nwd3d12_godotinit-arm64.exe copy /y C:\NWOAS\drop\agx-j274-2797\nwd3d12_godotinit-arm64.exe %T%\ >nul
> %T%\g1.cmd echo @echo off
>> %T%\g1.cmd echo set APPLE_AGX_UMD_REFUSALS_ONLY=1
>> %T%\g1.cmd echo set APPLE_AGX_UMD_TRACE_FILE=%T%\g1-arm64-trace.log
>> %T%\g1.cmd echo %T%\nwd3d12_godotinit-arm64.exe --timeout 300 ^> %T%\g1-arm64.txt 2^>^&1
>> %T%\g1.cmd echo echo done^> %T%\g1-done.txt
del /q %T%\g1-done.txt %T%\g1-arm64.txt %T%\g1-arm64-trace.log 2>nul
powershell -NoProfile -ExecutionPolicy Bypass -File C:\NWOAS\gpucov\usersess.ps1 -Name NWOAS-D17 -Cmd %T%\g1.cmd -Done %T%\g1-done.txt -Timeout 360
for %%F in (%T%\g1-arm64.txt %T%\g1-arm64-trace.log) do echo FILE %%~nxF %%~zF
powershell -NoProfile -Command "Get-Content C:\NWOAS\apps\p54\g1-arm64.txt -TotalCount 600 | ?{ ($_ -notmatch 'result=PASS') -or ($_ -match 'step=(x-sm6-(rgb10a2|d24s8|tonemap)|r-clear)|summary') }"
echo ---- TRACE
findstr /b /c:"reject-" /c:"runtime-set-error" C:\NWOAS\apps\p54\g1-arm64-trace.log | powershell -NoProfile -Command "$n=0; foreach($l in $input){ $n++; if($n -le 24){ ($l -replace ' pid=\d+ tid=\d+ session=1 qpc=\d+','') } }; 'REJECTLINES '+$n"
echo APPS D17 DONE
