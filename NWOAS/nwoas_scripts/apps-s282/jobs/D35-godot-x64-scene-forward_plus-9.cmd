@echo off
echo APPS D35 GODOT x64 d3d12 forward_plus (2798) NWGD_SCENE=9: 8 s
set T=C:\NWOAS\apps\godot
> %T%\d35.cmd echo @echo off
>> %T%\d35.cmd echo set NWGD_SCENE=9
>> %T%\d35.cmd echo set NWGD_SHOT=%T%\d29x-d3d12-forward_plus-9.png
>> %T%\d35.cmd echo %T%\Godot_v4.7.2-stable_win64.exe --path %T%\proj --rendering-driver d3d12 --rendering-method forward_plus --resolution 1280x720 --disable-vsync ^> %T%\d29x-out.txt 2^>^&1
>> %T%\d35.cmd echo echo done^> %T%\d29x-done.txt
del /q %T%\d29x-done.txt %T%\d29x-d3d12-forward_plus-9.png 2>nul
powershell -NoProfile -ExecutionPolicy Bypass -File C:\NWOAS\gpucov\usersess.ps1 -Name NWOAS-D35 -Cmd %T%\d35.cmd -Done %T%\d29x-done.txt -Timeout 120
findstr /c:"NWGD scene" /c:"NWGD frames" /c:"ERROR" %T%\d29x-out.txt
for %%F in (%T%\d29x-d3d12-forward_plus-9.png) do echo SIZE %%~nxF %%~zF
taskkill /f /im Godot_v4.7.2-stable_win64.exe >nul 2>&1 && echo D35 KILLED LEFTOVER
echo APPS D35 DONE
