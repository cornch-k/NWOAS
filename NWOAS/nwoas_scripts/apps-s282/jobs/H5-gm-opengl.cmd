@echo off
echo APPS H5 GRAVITYMARK 1.89 arm64 -opengl (2781): windowed 1280x720, 50000 asteroids, one benchmark pass, UMD refusal trace
set T=C:\NWOAS\apps
> %T%\h5.cmd echo @echo off
>> %T%\h5.cmd echo set APPLE_AGX_UMD_TRACE_FILE=%T%\h5-opengl-umd.log
>> %T%\h5.cmd echo set APPLE_AGX_UMD_REFUSALS_ONLY=1
>> %T%\h5.cmd echo cd /d %T%\gm\GravityMark\bin
>> %T%\h5.cmd echo GravityMark.exe -temporal 1 -fps 1 -info 1 -benchmark 1 -opengl -fullscreen 0 -width 1280 -height 720 -asteroids 50000 -close 1 -count 1 -times %T%\h5-opengl-times.txt -image %T%\h5-opengl.png ^> %T%\h5-opengl-out.txt 2^>^&1
>> %T%\h5.cmd echo echo rc=%%errorlevel%%^> %T%\h5-done.txt
del /q %T%\h5-done.txt %T%\h5-opengl-*.txt %T%\h5-opengl.png %T%\h5-opengl-umd.log 2>nul
powershell -NoProfile -ExecutionPolicy Bypass -File C:\NWOAS\gpucov\usersess.ps1 -Name NWOAS-H5 -Cmd %T%\h5.cmd -Done %T%\h5-done.txt -Timeout 420
type %T%\h5-done.txt 2>nul
powershell -NoProfile -Command "$a='opengl'; $t='C:\NWOAS\apps\h5-'+$a; Get-Process GravityMark -EA 0 | %%{ 'H5 STILL RUNNING cpu_s='+[int]$_.CPU+' title='+$_.MainWindowTitle }; if(Test-Path ($t+'-out.txt')){ $o=Get-Content ($t+'-out.txt'); 'H5 out lines='+@($o).Count; $o | ?{ $_ -match 'Window|Mode|Score|FPS|Frames|Error|rror|E:|W:|Benchmark|Version: 3' } | select -Last 16 | %%{ 'O '+$_ }; $o | select -Last 6 | %%{ 'L '+$_ } }; 'H5 image='+(Test-Path ($t+'.png')); if(Test-Path ($t+'-times.txt')){ $x=Get-Content ($t+'-times.txt'); 'H5 times lines='+$x.Count; $x | select -First 3 | %%{ 'TM '+$_ } }; if(Test-Path ($t+'-umd.log')){ $l=Get-Content ($t+'-umd.log'); 'H5 umd lines='+$l.Count; $l | ?{ $_ -match '^reject|set-error' } | %%{ ($_ -split ' ')[0..1] -join ' ' } | group | sort Count -desc | select -First 8 | %%{ 'R '+$_.Count+' '+$_.Name } }"
taskkill /f /im GravityMark.exe >nul 2>&1 && echo H5 KILLED LEFTOVER
echo APPS H5 DONE
