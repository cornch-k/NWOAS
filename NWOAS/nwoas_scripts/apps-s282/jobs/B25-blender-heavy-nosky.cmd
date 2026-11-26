@echo off
echo APPS B25 BLENDER 4.5.9 HEAVY SCENE NO SKY, LOW SUN (2786): EEVEE vs Cycles-CPU stills; refusal trace
set T=C:\NWOAS\apps
set B=%T%\blender-4.5.9-windows-arm64\blender.exe
> %T%\b25.cmd echo @echo off
>> %T%\b25.cmd echo set APPLE_AGX_UMD_REFUSALS_ONLY=1
>> %T%\b25.cmd echo set APPLE_AGX_UMD_TRACE_FILE=%T%\p53\b25-trace.log
>> %T%\b25.cmd echo %B% --factory-startup --debug-gpu -P %T%\bl_heavy_nosky.py ^> %T%\b25-out.txt 2^>^&1
>> %T%\b25.cmd echo echo rc=%%errorlevel%%^> %T%\b25-done.txt
del /q %T%\b25-done.txt %T%\b25-out.txt %T%\p53\b25-trace.log %T%\bl4\*.png C:\Users\angigyeom\AppData\Local\Temp\blender.crash.txt 2>nul
powershell -NoProfile -ExecutionPolicy Bypass -File C:\NWOAS\gpucov\usersess.ps1 -Name NWOAS-B25 -Cmd %T%\b25.cmd -Done %T%\b25-done.txt -Timeout 540
type %T%\b25-done.txt 2>nul
taskkill /f /im blender.exe >nul 2>&1 && echo B25 KILLED LEFTOVER BLENDER (it was still running)
for %%F in (%T%\b25-out.txt %T%\p53\b25-trace.log %T%\bl4\*.png) do echo FILE %%~nxF %%~zF
findstr /c:"NWBL" /c:"ERROR" /c:"EXCEPTION" /c:"Error" %T%\b25-out.txt | powershell -NoProfile -Command "$n=0; foreach($l in $input){ $n++; if($n -le 40){ 'O '+$l } }; 'OLINES '+$n"
if exist C:\Users\angigyeom\AppData\Local\Temp\blender.crash.txt (echo B25 CRASHFILE & powershell -NoProfile -Command "Get-Content C:\Users\angigyeom\AppData\Local\Temp\blender.crash.txt -TotalCount 24 | %%{ 'C '+$_ }")
findstr /b /c:"reject-" %T%\p53\b25-trace.log | powershell -NoProfile -Command "$h=@{}; $n=0; foreach($l in $input){ $n++; $k=(($l -replace ' pid=\d+ tid=\d+ session=1 qpc=\d+','') -split ' ')[0..3] -join ' '; $h[$k]++ }; 'REJECTLINES '+$n; $h.GetEnumerator() | sort Value -desc | select -First 10 | %%{ 'T '+$_.Value+' '+$_.Key }"
echo APPS B25 DONE
