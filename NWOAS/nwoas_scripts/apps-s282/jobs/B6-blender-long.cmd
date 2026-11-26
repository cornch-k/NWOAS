@echo off
echo APPS B5 BLENDER GUI + UMD REFUSAL TRACE (2780 + mapping layers): start with the default backend in the user session, GPU info, screenshot, quit
set T=C:\NWOAS\apps
set B=%T%\blender-4.5.9-windows-arm64\blender.exe
> %T%\b3.py echo import bpy, gpu
>> %T%\b3.py echo def go():
>> %T%\b3.py echo     print('NWBL backend', gpu.platform.backend_type_get(), '^|', gpu.platform.vendor_get(), '^|', gpu.platform.renderer_get(), '^|', gpu.platform.version_get(), flush=True)
>> %T%\b3.py echo     try:
>> %T%\b3.py echo         bpy.ops.screen.screenshot(filepath=r'C:\NWOAS\apps\b3-shot.png')
>> %T%\b3.py echo         print('NWBL screenshot ok', flush=True)
>> %T%\b3.py echo     except Exception as e:
>> %T%\b3.py echo         print('NWBL screenshot fail', e, flush=True)
>> %T%\b3.py echo     bpy.ops.wm.quit_blender()
>> %T%\b3.py echo bpy.app.timers.register(go, first_interval=6.0)
> %T%\b3.cmd echo @echo off
>> %T%\b3.cmd echo set APPLE_AGX_UMD_TRACE_FILE=%T%\b5-umd.log
>> %T%\b3.cmd echo set APPLE_AGX_UMD_REFUSALS_ONLY=1
>> %T%\b3.cmd echo set APPLE_AGX_UMD_TRACE_SYNC=1
>> %T%\b3.cmd echo %B% --factory-startup --debug-gpu -P %T%\b3.py ^> %T%\b3-out.txt 2^>^&1
>> %T%\b3.cmd echo echo rc=%%errorlevel%%^> %T%\b3-done.txt
del /q %T%\b5-umd.log %T%\b3-done.txt %T%\b3-out.txt %T%\b3-shot.png 2>nul
powershell -NoProfile -ExecutionPolicy Bypass -File C:\NWOAS\gpucov\usersess.ps1 -Name NWOAS-B6 -Cmd %T%\b3.cmd -Done %T%\b3-done.txt -Timeout 600
type %T%\b3-done.txt 2>nul
powershell -NoProfile -Command "Get-Process blender -EA 0 | %%{ 'B3 STILL RUNNING cpu_s='+[int]$_.CPU+' threads='+$_.Threads.Count+' ws_mb='+[int]($_.WS/1MB)+' pid='+$_.Id+' title='+$_.MainWindowTitle+' responding='+$_.Responding }; if(Test-Path C:\NWOAS\apps\b3-out.txt){ $l=Get-Content C:\NWOAS\apps\b3-out.txt; 'B3 out lines='+$l.Count; $l | select -First 45 | %%{ ('B3 '+$_).Substring(0,[Math]::Min(230,$_.Length+3)) } }; 'B3 shot='+(Test-Path C:\NWOAS\apps\b3-shot.png)"
taskkill /f /im blender.exe >nul 2>&1 && echo B3 KILLED LEFTOVER BLENDER
powershell -NoProfile -Command "Get-WinEvent -FilterHashtable @{LogName='Application'; StartTime=(Get-Date).AddMinutes(-12)} -EA 0 | ?{ $_.Id -in 1000,1001,1002 } | select -First 4 | %%{ 'B5 EVT '+$_.Id+' '+(($_.Message -replace '\s+',' ')).Substring(0,[Math]::Min(600,$_.Message.Length)) }; if(Test-Path C:\NWOAS\apps\b5-umd.log){ $l=Get-Content C:\NWOAS\apps\b5-umd.log; 'B5 umd lines='+$l.Count; $l | ?{ $_ -notmatch 'hr=0x00000000' } | select -Last 25 | %%{ ('B5 '+$_).Substring(0,[Math]::Min(220,$_.Length+3)) }; $l | select -Last 6 | %%{ ('B5 tail '+$_).Substring(0,[Math]::Min(200,$_.Length+8)) } } else { 'B5 NO UMD TRACE' }"
echo APPS B5 DONE
