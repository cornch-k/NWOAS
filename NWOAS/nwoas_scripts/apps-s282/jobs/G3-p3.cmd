@echo off
echo APPS G3 nwgl_probe p3 (2782) env "set APPLE_AGX_ICD_SERIALIZE=0" tests "info cubemap shared xfb msaa compute" in the user session, refusal trace
set T=C:\NWOAS\apps\p48
if not exist %T% md %T%
icacls %T% /grant *S-1-5-32-545:(OI)(CI)M /T >nul
copy /y C:\NWOAS\drop\agx-j274-2782\nwgl_probe.exe %T%\ >nul
> %T%\g3.cmd echo @echo off
>> %T%\g3.cmd echo set APPLE_AGX_UMD_REFUSALS_ONLY=1
>> %T%\g3.cmd echo set APPLE_AGX_UMD_TRACE_FILE=%T%\p3-trace.log
>> %T%\g3.cmd echo set APPLE_AGX_ICD_SERIALIZE=0
>> %T%\g3.cmd echo %T%\nwgl_probe.exe info cubemap shared xfb msaa compute --timeout 300 ^> %T%\p3.txt 2^>^&1
>> %T%\g3.cmd echo echo rc=%%errorlevel%%^> %T%\g3-done.txt
del /q %T%\g3-done.txt %T%\p3.txt %T%\p3-trace.log 2>nul
powershell -NoProfile -ExecutionPolicy Bypass -File C:\NWOAS\gpucov\usersess.ps1 -Name NWOAS-G3 -Cmd %T%\g3.cmd -Done %T%\g3-done.txt -Timeout 400
type %T%\g3-done.txt 2>nul
for %%F in (%T%\p3.txt %T%\p3-trace.log) do echo FILE %%~nxF %%~zF
powershell -NoProfile -Command "$n=0; foreach($l in [IO.File]::ReadLines('C:\NWOAS\apps\p48\p3.txt')){ $n++; if($n -le 140){ $l } }; 'OUTLINES '+$n"
echo ---- TRACE
findstr /b /c:"reject-" /c:"measure-wgl-" %T%\p3-trace.log | powershell -NoProfile -Command "$n=0; foreach($l in $input){ $n++; if($n -le 30){ ($l -replace ' pid=\d+ tid=\d+ session=1 qpc=\d+','') } }; 'TRACELINES '+$n"
taskkill /f /im nwgl_probe.exe >nul 2>&1 && echo G3 KILLED LEFTOVER
echo APPS G3 DONE
