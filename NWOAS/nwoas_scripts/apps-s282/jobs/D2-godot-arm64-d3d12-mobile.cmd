@echo off
echo APPS D2 GODOT 4.7.2 arm64 driver=d3d12 method=mobile (2786): 400 animated meshes, sun + 6 shadowed lights, 12 s, vsync off
set T=C:\NWOAS\apps\godot
> %T%\d2.cmd echo @echo off
>> %T%\d2.cmd echo set NWGD_SHOT=%T%\shot-arm64-d3d12-mobile.png
>> %T%\d2.cmd echo %T%\Godot_v4.7.2-stable_windows_arm64.exe --path %T%\proj --rendering-driver d3d12 --rendering-method mobile --resolution 1280x720 --disable-vsync ^> %T%\out-arm64-d3d12-mobile.txt 2^>^&1
>> %T%\d2.cmd echo echo rc=%%errorlevel%%^> %T%\d2-done.txt
del /q %T%\d2-done.txt %T%\out-arm64-d3d12-mobile.txt %T%\shot-arm64-d3d12-mobile.png 2>nul
powershell -NoProfile -ExecutionPolicy Bypass -File C:\NWOAS\gpucov\usersess.ps1 -Name NWOAS-D2 -Cmd %T%\d2.cmd -Done %T%\d2-done.txt -Timeout 240
type %T%\d2-done.txt 2>nul
powershell -NoProfile -Command "Get-Process Godot* -EA 0 | %%{ 'D2 STILL RUNNING '+$_.Name+' cpu_s='+[int]$_.CPU }; Get-Content C:\NWOAS\apps\godot\out-arm64-d3d12-mobile.txt -TotalCount 400 | ?{ $_ -match 'NWGD|ERROR|WARNING|Godot Engine|Direct3D|OpenGL|Vulkan|rror' } | select -First 22 | %%{ 'O '+$_ }"
for %%F in (%T%\shot-arm64-d3d12-mobile.png) do echo SHOT %%~zF
taskkill /f /im Godot_v4.7.2-stable_windows_arm64.exe >nul 2>&1 && echo D2 KILLED LEFTOVER
echo APPS D2 DONE
