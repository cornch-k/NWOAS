@echo off
echo APPS B21 BLENDER 5.0.1 MODES (2785): viewport solid/wire/material/rendered screenshots, Workbench/EEVEE/Cycles-CPU renders; refusal trace
set T=C:\NWOAS\apps
set B=%T%\blender-5.0.1-windows-arm64\blender.exe
> %T%\b21.cmd echo @echo off
>> %T%\b21.cmd echo set APPLE_AGX_UMD_REFUSALS_ONLY=1
>> %T%\b21.cmd echo set APPLE_AGX_UMD_TRACE_FILE=%T%\p51\b21-trace.log
>> %T%\b21.cmd echo %B% --factory-startup --debug-gpu -P %T%\bl_modes.py ^> %T%\b21-out.txt 2^>^&1
>> %T%\b21.cmd echo echo rc=%%errorlevel%%^> %T%\b21-done.txt
del /q %T%\b21-done.txt %T%\b21-out.txt %T%\p51\b21-trace.log %T%\bl5\*.png C:\Users\angigyeom\AppData\Local\Temp\blender.crash.txt 2>nul
powershell -NoProfile -ExecutionPolicy Bypass -File C:\NWOAS\gpucov\usersess.ps1 -Name NWOAS-B21 -Cmd %T%\b21.cmd -Done %T%\b21-done.txt -Timeout 540
type %T%\b21-done.txt 2>nul
taskkill /f /im blender.exe >nul 2>&1 && echo B21 KILLED LEFTOVER BLENDER (it was still running)
for %%F in (%T%\b21-out.txt %T%\p51\b21-trace.log %T%\bl5\*.png) do echo FILE %%~nxF %%~zF
findstr /c:"NWBL" /c:"ERROR" /c:"EXCEPTION" /c:"Error" %T%\b21-out.txt | powershell -NoProfile -Command "$n=0; foreach($l in $input){ $n++; if($n -le 40){ 'O '+$l } }; 'OLINES '+$n"
if exist C:\Users\angigyeom\AppData\Local\Temp\blender.crash.txt (echo B21 CRASHFILE & powershell -NoProfile -Command "Get-Content C:\Users\angigyeom\AppData\Local\Temp\blender.crash.txt -TotalCount 24 | %%{ 'C '+$_ }")
findstr /b /c:"reject-" %T%\p51\b21-trace.log | powershell -NoProfile -Command "$h=@{}; $n=0; foreach($l in $input){ $n++; $k=(($l -replace ' pid=\d+ tid=\d+ session=1 qpc=\d+','') -split ' ')[0..3] -join ' '; $h[$k]++ }; 'REJECTLINES '+$n; $h.GetEnumerator() | sort Value -desc | select -First 10 | %%{ 'T '+$_.Value+' '+$_.Key }"
echo APPS B21 DONE
