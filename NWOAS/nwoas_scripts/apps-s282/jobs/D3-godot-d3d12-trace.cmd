@echo off
echo APPS D3 (refusal trace) GODOT 4.7.2 arm64 driver=d3d12 method=forward_plus (2786): 400 animated meshes, sun + 6 shadowed lights, 12 s, vsync off
set T=C:\NWOAS\apps\godot
> %T%\d2.cmd echo @echo off
>> %T%\d2.cmd echo set APPLE_AGX_UMD_REFUSALS_ONLY=1
>> %T%\d2.cmd echo set APPLE_AGX_UMD_TRACE_FILE=%T%\d3-umd.log
>> %T%\d2.cmd echo set NWGD_SHOT=%T%\shot-arm64-d3d12.png
>> %T%\d2.cmd echo %T%\Godot_v4.7.2-stable_windows_arm64.exe --path %T%\proj --rendering-driver d3d12 --rendering-method forward_plus --resolution 1280x720 --disable-vsync ^> %T%\out-arm64-d3d12.txt 2^>^&1
>> %T%\d2.cmd echo echo rc=%%errorlevel%%^> %T%\d2-done.txt
del /q %T%\d3-umd.log %T%\d2-done.txt %T%\out-arm64-d3d12.txt %T%\shot-arm64-d3d12.png 2>nul
powershell -NoProfile -ExecutionPolicy Bypass -File C:\NWOAS\gpucov\usersess.ps1 -Name NWOAS-D2 -Cmd %T%\d2.cmd -Done %T%\d2-done.txt -Timeout 240
type %T%\d2-done.txt 2>nul
powershell -NoProfile -Command "Get-Process Godot* -EA 0 | %%{ 'D2 STILL RUNNING '+$_.Name+' cpu_s='+[int]$_.CPU }; Get-Content C:\NWOAS\apps\godot\out-arm64-d3d12.txt -TotalCount 400 | ?{ $_ -match 'NWGD|ERROR|WARNING|Godot Engine|Direct3D|OpenGL|Vulkan|rror' } | select -First 22 | %%{ 'O '+$_ }"
for %%F in (%T%\shot-arm64-d3d12.png) do echo SHOT %%~zF
taskkill /f /im Godot_v4.7.2-stable_windows_arm64.exe >nul 2>&1 && echo D2 KILLED LEFTOVER
for %%F in (%T%\d3-umd.log) do echo TRACE %%~zF
findstr /b /c:"reject-" /c:"runtime-set-error" /c:"measure-d3d12-rejected" %T%\d3-umd.log | powershell -NoProfile -Command "$n=0; $h=@{}; foreach($l in $input){ $n++; $x=($l -replace ' pid=\d+ tid=\d+ session=1 qpc=\d+',''); if($n -le 14){ 'R '+$x }; $h[(($x -split ' ')[0..1] -join ' ')]++ }; 'REJECTLINES '+$n; $h.GetEnumerator() | sort Value -desc | select -First 8 | %%{ 'N '+$_.Value+' '+$_.Name }"
echo APPS D3 DONE
