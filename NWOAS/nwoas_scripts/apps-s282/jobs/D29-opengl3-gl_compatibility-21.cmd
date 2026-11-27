@echo off
echo APPS D29 GODOT arm64 opengl3 gl_compatibility (2796) NWGD_SCENE=21: 8 s
set T=C:\NWOAS\apps\godot
> %T%\d29.cmd echo @echo off
>> %T%\d29.cmd echo set NWGD_SCENE=21
>> %T%\d29.cmd echo set NWGD_SHOT=%T%\d29-opengl3-gl_compatibility-21.png
>> %T%\d29.cmd echo %T%\Godot_v4.7.2-stable_windows_arm64.exe --path %T%\proj --rendering-driver opengl3 --rendering-method gl_compatibility --resolution 1280x720 --disable-vsync ^> %T%\d29-out.txt 2^>^&1
>> %T%\d29.cmd echo echo done^> %T%\d29-done.txt
del /q %T%\d29-done.txt %T%\d29-opengl3-gl_compatibility-21.png 2>nul
powershell -NoProfile -ExecutionPolicy Bypass -File C:\NWOAS\gpucov\usersess.ps1 -Name NWOAS-D29 -Cmd %T%\d29.cmd -Done %T%\d29-done.txt -Timeout 120
findstr /c:"NWGD scene" /c:"NWGD frames" /c:"ERROR" %T%\d29-out.txt
for %%F in (%T%\d29-opengl3-gl_compatibility-21.png) do echo SIZE %%~nxF %%~zF
taskkill /f /im Godot_v4.7.2-stable_windows_arm64.exe >nul 2>&1 && echo D29 KILLED LEFTOVER
echo APPS D29 DONE
