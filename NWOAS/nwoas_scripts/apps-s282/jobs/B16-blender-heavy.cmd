@echo off
echo APPS B16 BLENDER 4.5.9 HEAVY SCENE (2783): 36 subdivided objects, materials, sun, sky; viewport fps in 3 modes, EEVEE and Cycles-CPU stills; refusal trace
set T=C:\NWOAS\apps
set B=%T%\blender-4.5.9-windows-arm64\blender.exe
> %T%\b16.cmd echo @echo off
>> %T%\b16.cmd echo set APPLE_AGX_UMD_REFUSALS_ONLY=1
>> %T%\b16.cmd echo set APPLE_AGX_UMD_TRACE_FILE=%T%\p50\b16-trace.log
>> %T%\b16.cmd echo %B% --factory-startup --debug-gpu -P %T%\bl_heavy.py ^> %T%\b16-out.txt 2^>^&1
>> %T%\b16.cmd echo echo rc=%%errorlevel%%^> %T%\b16-done.txt
del /q %T%\b16-done.txt %T%\b16-out.txt %T%\p50\b16-trace.log %T%\bl2\*.png C:\Users\angigyeom\AppData\Local\Temp\blender.crash.txt 2>nul
powershell -NoProfile -ExecutionPolicy Bypass -File C:\NWOAS\gpucov\usersess.ps1 -Name NWOAS-B16 -Cmd %T%\b16.cmd -Done %T%\b16-done.txt -Timeout 840
type %T%\b16-done.txt 2>nul
taskkill /f /im blender.exe >nul 2>&1 && echo B16 KILLED LEFTOVER BLENDER (it was still running)
for %%F in (%T%\b16-out.txt %T%\p50\b16-trace.log %T%\bl2\*.png) do echo FILE %%~nxF %%~zF
findstr /c:"NWBL" /c:"ERROR" /c:"EXCEPTION" /c:"Error" %T%\b16-out.txt | powershell -NoProfile -Command "$n=0; foreach($l in $input){ $n++; if($n -le 40){ 'O '+$l } }; 'OLINES '+$n"
if exist C:\Users\angigyeom\AppData\Local\Temp\blender.crash.txt (echo B16 CRASHFILE & powershell -NoProfile -Command "Get-Content C:\Users\angigyeom\AppData\Local\Temp\blender.crash.txt -TotalCount 24 | %%{ 'C '+$_ }")
findstr /b /c:"reject-" %T%\p50\b16-trace.log | powershell -NoProfile -Command "$h=@{}; $n=0; foreach($l in $input){ $n++; $k=(($l -replace ' pid=\d+ tid=\d+ session=1 qpc=\d+','') -split ' ')[0..3] -join ' '; $h[$k]++ }; 'REJECTLINES '+$n; $h.GetEnumerator() | sort Value -desc | select -First 10 | %%{ 'T '+$_.Value+' '+$_.Key }"
echo APPS B16 DONE
