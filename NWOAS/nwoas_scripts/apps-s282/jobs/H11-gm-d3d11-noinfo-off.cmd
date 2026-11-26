@echo off
echo APPS H7 GRAVITYMARK 1.89 arm64 -d3d11 (2784) -info 0 -fps 0, P49 switches OFF: windowed 1280x720, 50000 asteroids, vsync 0, one pass, NO driver trace
set T=C:\NWOAS\apps
> %T%\h7.cmd echo @echo off
>> %T%\h7.cmd echo set APPLE_AGX_D3D11_DISPATCH_KEEP_BATCH=0
>> %T%\h7.cmd echo set APPLE_AGX_D3D11_GPU_BUFFER_COPY=0
>> %T%\h7.cmd echo cd /d %T%\gm\GravityMark\bin
>> %T%\h7.cmd echo GravityMark.exe -temporal 1 -fps 0 -info 0 -benchmark 1 -d3d11 -vsync 0 -fullscreen 0 -width 1280 -height 720 -asteroids 50000 -close 1 -count 1 -image %T%\h7-d3d11.png ^> %T%\h7-d3d11-out.txt 2^>^&1
>> %T%\h7.cmd echo echo rc=%%errorlevel%%^> %T%\h7-done.txt
del /q %T%\h7-done.txt %T%\h7-d3d11-out.txt %T%\h7-d3d11.png 2>nul
powershell -NoProfile -ExecutionPolicy Bypass -File C:\NWOAS\gpucov\usersess.ps1 -Name NWOAS-H7 -Cmd %T%\h7.cmd -Done %T%\h7-done.txt -Timeout 420
type %T%\h7-done.txt 2>nul
findstr /c:"Score:" /c:"FPS:" /c:"Mode" /c:"E:" /c:"W:" /c:"rror" /c:"Creating 1280" /c:"Version" %T%\h7-d3d11-out.txt
for %%F in (%T%\h7-d3d11.png) do echo IMAGE %%~zF
taskkill /f /im GravityMark.exe >nul 2>&1 && echo H7 KILLED LEFTOVER
echo APPS H7 DONE
