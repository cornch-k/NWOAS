@echo off
echo APPS B14 BLENDER 4.5.9 GUI (2783 OpenGL ICD, no override): user session, GPU info, screenshot, quit; refusal trace
set T=C:\NWOAS\apps
set B=%T%\blender-4.5.9-windows-arm64\blender.exe
> %T%\b3.cmd echo @echo off
>> %T%\b3.cmd echo set APPLE_AGX_UMD_REFUSALS_ONLY=1
>> %T%\b3.cmd echo set APPLE_AGX_UMD_TRACE_FILE=%T%\p50\b14-trace.log
>> %T%\b3.cmd echo %B% --factory-startup --debug-gpu -P %T%\b3.py ^> %T%\b14-out.txt 2^>^&1
>> %T%\b3.cmd echo echo rc=%%errorlevel%%^> %T%\b3-done.txt
del /q %T%\b3-done.txt %T%\b14-out.txt %T%\b3-shot.png %T%\p50\b14-trace.log C:\Users\angigyeom\AppData\Local\Temp\blender.crash.txt 2>nul
powershell -NoProfile -ExecutionPolicy Bypass -File C:\NWOAS\gpucov\usersess.ps1 -Name NWOAS-B14 -Cmd %T%\b3.cmd -Done %T%\b3-done.txt -Timeout 300
type %T%\b3-done.txt 2>nul
for %%F in (%T%\b14-out.txt %T%\p50\b14-trace.log %T%\b3-shot.png) do echo FILE %%~nxF %%~zF
taskkill /f /im blender.exe >nul 2>&1 && echo B14 KILLED LEFTOVER BLENDER (it was still running)
powershell -NoProfile -Command "Get-Process blender -EA 0 | %%{ 'B14 STILL RUNNING cpu_s='+[int]$_.CPU+' ws_mb='+[int]($_.WS/1MB)+' title='+$_.MainWindowTitle+' responding='+$_.Responding }; $h=@{}; $n=0; $first=@(); foreach($l in (Get-Content C:\NWOAS\apps\b14-out.txt -TotalCount 6000)){ $n++; if($l -match 'ERROR|WARN|NWBL|Win32 Error|EXCEPTION|Exception'){ $k=($l -replace '0x[0-9A-Fa-f]+','#'); $h[$k]++; if($first.Count -lt 12){ $first+=('F '+$n+': '+$l) } } }; 'B14 out lines='+$n; $first; $h.GetEnumerator() | sort Value -desc | select -First 12 | %%{ 'M '+$_.Value+' '+$_.Key }; 'B14 crashfile='+(Test-Path C:\Users\angigyeom\AppData\Local\Temp\blender.crash.txt)"
findstr /b /c:"reject-" %T%\p50\b14-trace.log | powershell -NoProfile -Command "$n=0; foreach($l in $input){ $n++; if($n -le 14){ 'T '+($l -replace ' pid=\d+ tid=\d+ session=1 qpc=\d+','') } }; 'REJECTLINES '+$n"
taskkill /f /im blender.exe >nul 2>&1 && echo B14 KILLED LEFTOVER BLENDER
echo APPS B14 DONE
