@echo off
echo APPS D2 GODOT 4.7.2 x64 driver=opengl3 method=gl_compatibility (2786): 400 animated meshes, sun + 6 shadowed lights, 12 s, vsync off
set T=C:\NWOAS\apps\godot
> %T%\d2.cmd echo @echo off
>> %T%\d2.cmd echo set NWGD_SHOT=%T%\shot-x64-opengl3-gl_compatibility.png
>> %T%\d2.cmd echo %T%\Godot_v4.7.2-stable_win64.exe --path %T%\proj --rendering-driver opengl3 --rendering-method gl_compatibility --resolution 1280x720 --disable-vsync ^> %T%\out-x64-opengl3-gl_compatibility.txt 2^>^&1
>> %T%\d2.cmd echo echo rc=%%errorlevel%%^> %T%\d2-done.txt
del /q %T%\d2-done.txt %T%\out-x64-opengl3-gl_compatibility.txt %T%\shot-x64-opengl3-gl_compatibility.png 2>nul
powershell -NoProfile -ExecutionPolicy Bypass -File C:\NWOAS\gpucov\usersess.ps1 -Name NWOAS-D2 -Cmd %T%\d2.cmd -Done %T%\d2-done.txt -Timeout 240
type %T%\d2-done.txt 2>nul
powershell -NoProfile -Command "Get-Process Godot* -EA 0 | %%{ 'D2 STILL RUNNING '+$_.Name+' cpu_s='+[int]$_.CPU }; Get-Content C:\NWOAS\apps\godot\out-x64-opengl3-gl_compatibility.txt -TotalCount 400 | ?{ $_ -match 'NWGD|ERROR|WARNING|Godot Engine|Direct3D|OpenGL|Vulkan|rror' } | select -First 22 | %%{ 'O '+$_ }"
for %%F in (%T%\shot-x64-opengl3-gl_compatibility.png) do echo SHOT %%~zF
taskkill /f /im Godot_v4.7.2-stable_win64.exe >nul 2>&1 && echo D2 KILLED LEFTOVER
echo APPS D2 DONE
