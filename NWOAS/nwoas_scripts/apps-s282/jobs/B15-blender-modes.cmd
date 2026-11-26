@echo off
echo APPS B15 BLENDER 4.5.9 MODES (2783): viewport solid/wire/material/rendered screenshots, Workbench/EEVEE/Cycles-CPU renders; refusal trace
set T=C:\NWOAS\apps
set B=%T%\blender-4.5.9-windows-arm64\blender.exe
> %T%\b15.cmd echo @echo off
>> %T%\b15.cmd echo set APPLE_AGX_UMD_REFUSALS_ONLY=1
>> %T%\b15.cmd echo set APPLE_AGX_UMD_TRACE_FILE=%T%\p50\b15-trace.log
>> %T%\b15.cmd echo %B% --factory-startup --debug-gpu -P %T%\bl_modes.py ^> %T%\b15-out.txt 2^>^&1
>> %T%\b15.cmd echo echo rc=%%errorlevel%%^> %T%\b15-done.txt
del /q %T%\b15-done.txt %T%\b15-out.txt %T%\p50\b15-trace.log %T%\bl\*.png C:\Users\angigyeom\AppData\Local\Temp\blender.crash.txt 2>nul
powershell -NoProfile -ExecutionPolicy Bypass -File C:\NWOAS\gpucov\usersess.ps1 -Name NWOAS-B15 -Cmd %T%\b15.cmd -Done %T%\b15-done.txt -Timeout 540
type %T%\b15-done.txt 2>nul
taskkill /f /im blender.exe >nul 2>&1 && echo B15 KILLED LEFTOVER BLENDER (it was still running)
for %%F in (%T%\b15-out.txt %T%\p50\b15-trace.log %T%\bl\*.png) do echo FILE %%~nxF %%~zF
findstr /c:"NWBL" /c:"ERROR" /c:"EXCEPTION" /c:"Error" %T%\b15-out.txt | powershell -NoProfile -Command "$n=0; foreach($l in $input){ $n++; if($n -le 40){ 'O '+$l } }; 'OLINES '+$n"
if exist C:\Users\angigyeom\AppData\Local\Temp\blender.crash.txt (echo B15 CRASHFILE & powershell -NoProfile -Command "Get-Content C:\Users\angigyeom\AppData\Local\Temp\blender.crash.txt -TotalCount 24 | %%{ 'C '+$_ }")
findstr /b /c:"reject-" %T%\p50\b15-trace.log | powershell -NoProfile -Command "$h=@{}; $n=0; foreach($l in $input){ $n++; $k=(($l -replace ' pid=\d+ tid=\d+ session=1 qpc=\d+','') -split ' ')[0..3] -join ' '; $h[$k]++ }; 'REJECTLINES '+$n; $h.GetEnumerator() | sort Value -desc | select -First 10 | %%{ 'T '+$_.Value+' '+$_.Key }"
echo APPS B15 DONE
