@echo off
echo APPS B23 BLENDER 4.5.9 SHADOW SCENES (2786): ground + cube + sphere with sun, point, spot, area light; EEVEE vs Cycles-CPU stills; refusal trace
set T=C:\NWOAS\apps
set B=%T%\blender-4.5.9-windows-arm64\blender.exe
> %T%\b23.cmd echo @echo off
>> %T%\b23.cmd echo set APPLE_AGX_UMD_REFUSALS_ONLY=1
>> %T%\b23.cmd echo set APPLE_AGX_UMD_TRACE_FILE=%T%\p53\b23-trace.log
>> %T%\b23.cmd echo %B% --factory-startup --debug-gpu -P %T%\bl_shadow.py ^> %T%\b23-out.txt 2^>^&1
>> %T%\b23.cmd echo echo rc=%%errorlevel%%^> %T%\b23-done.txt
del /q %T%\b23-done.txt %T%\b23-out.txt %T%\p53\b23-trace.log %T%\bl3\*.png C:\Users\angigyeom\AppData\Local\Temp\blender.crash.txt 2>nul
powershell -NoProfile -ExecutionPolicy Bypass -File C:\NWOAS\gpucov\usersess.ps1 -Name NWOAS-B23 -Cmd %T%\b23.cmd -Done %T%\b23-done.txt -Timeout 540
type %T%\b23-done.txt 2>nul
taskkill /f /im blender.exe >nul 2>&1 && echo B23 KILLED LEFTOVER BLENDER (it was still running)
for %%F in (%T%\b23-out.txt %T%\p53\b23-trace.log %T%\bl3\*.png) do echo FILE %%~nxF %%~zF
findstr /c:"NWBL" /c:"ERROR" /c:"EXCEPTION" /c:"Error" %T%\b23-out.txt | powershell -NoProfile -Command "$n=0; foreach($l in $input){ $n++; if($n -le 40){ 'O '+$l } }; 'OLINES '+$n"
if exist C:\Users\angigyeom\AppData\Local\Temp\blender.crash.txt (echo B23 CRASHFILE & powershell -NoProfile -Command "Get-Content C:\Users\angigyeom\AppData\Local\Temp\blender.crash.txt -TotalCount 24 | %%{ 'C '+$_ }")
findstr /b /c:"reject-" %T%\p53\b23-trace.log | powershell -NoProfile -Command "$h=@{}; $n=0; foreach($l in $input){ $n++; $k=(($l -replace ' pid=\d+ tid=\d+ session=1 qpc=\d+','') -split ' ')[0..3] -join ' '; $h[$k]++ }; 'REJECTLINES '+$n; $h.GetEnumerator() | sort Value -desc | select -First 10 | %%{ 'T '+$_.Value+' '+$_.Key }"
echo APPS B23 DONE
