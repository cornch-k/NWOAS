@echo off
echo APPS B26 (2787) pool receipt before, Blender 4.5.9 heavy scene, pool receipt after (first GPU test of this boot)
set T=C:\NWOAS\apps
set P=%T%\p53
if not exist %P% md %P%
icacls %P% /grant *S-1-5-32-545:(OI)(CI)M /T >nul
copy /y C:\NWOAS\drop\agx-j274-2787\nwgl_probe.exe %P%\ >nul
> %T%\b22.cmd echo @echo off
>> %T%\b22.cmd echo %P%\nwgl_probe.exe --pool-receipt ^> %P%\b21-receipt-before.txt 2^>^&1
>> %T%\b22.cmd echo set APPLE_AGX_UMD_REFUSALS_ONLY=1
>> %T%\b22.cmd echo set APPLE_AGX_UMD_TRACE_FILE=%P%\b26-trace.log
>> %T%\b22.cmd echo %T%\blender-4.5.9-windows-arm64\blender.exe --factory-startup --debug-gpu -P %T%\bl_heavy.py ^> %T%\b22-out.txt 2^>^&1
>> %T%\b22.cmd echo set APPLE_AGX_UMD_TRACE_FILE=
>> %T%\b22.cmd echo %P%\nwgl_probe.exe --pool-receipt ^> %P%\b21-receipt-after.txt 2^>^&1
>> %T%\b22.cmd echo echo done^> %T%\b22-done.txt
del /q %T%\b22-done.txt %T%\b22-out.txt %P%\b26-trace.log %P%\b21-receipt-*.txt 2>nul
powershell -NoProfile -ExecutionPolicy Bypass -File C:\NWOAS\gpucov\usersess.ps1 -Name NWOAS-B22 -Cmd %T%\b22.cmd -Done %T%\b22-done.txt -Timeout 840
taskkill /f /im blender.exe >nul 2>&1 && echo B22 KILLED LEFTOVER BLENDER
echo ---- RECEIPT BEFORE
type %P%\b21-receipt-before.txt
echo ---- RECEIPT AFTER
type %P%\b21-receipt-after.txt
echo ---- BLENDER
findstr /c:"NWBL" %T%\b22-out.txt
echo ---- TRACE
findstr /b /c:"measure-memory-refusal" /c:"measure-memory-state" /c:"reject-" /c:"measure-wgl-alloc-retry" /c:"measure-wgl-census" %P%\b26-trace.log
echo APPS B26 DONE
