@echo off
echo APPS D24 g13b: Godot arm64 d3d12 mobile (2794) DIAG=0x4100 TAG=0f73df81 DUMP=2c296d4b,eb0d061f,313e3dde,38203963,0f73df81,c018faf1, 8 s
set T=C:\NWOAS\apps\godot
set P=C:\NWOAS\apps\p54
if not exist %P%\g13b-dump md %P%\g13b-dump
icacls %P% /grant *S-1-5-32-545:(OI)(CI)M /T >nul
> %T%\d24.cmd echo @echo off
>> %T%\d24.cmd echo set APPLE_AGX_UMD_REFUSALS_ONLY=1
>> %T%\d24.cmd echo set APPLE_AGX_UMD_TRACE_FILE=%P%\g13b-trace.log
>> %T%\d24.cmd echo set APPLE_AGX_D3D12_DIAG=0x4100
>> %T%\d24.cmd echo set APPLE_AGX_D3D12_DIAG_TAG=0f73df81
>> %T%\d24.cmd echo set APPLE_AGX_D3D12_DUMP_TAG=2c296d4b,eb0d061f,313e3dde,38203963,0f73df81,c018faf1
>> %T%\d24.cmd echo set APPLE_AGX_D3D12_SHADER_DUMP_DIR=%P%\g13b-dump
>> %T%\d24.cmd echo set NWGD_SHOT=%P%\g13b.png
>> %T%\d24.cmd echo %T%\Godot_v4.7.2-stable_windows_arm64.exe --path %T%\proj --rendering-driver d3d12 --rendering-method mobile --resolution 1280x720 --disable-vsync ^> %T%\d24-out.txt 2^>^&1
>> %T%\d24.cmd echo echo done^> %T%\d24-done.txt
del /q %T%\d24-done.txt %P%\g13b.png %P%\g13b-trace.log %P%\g13b-pick.txt 2>nul
powershell -NoProfile -ExecutionPolicy Bypass -File C:\NWOAS\gpucov\usersess.ps1 -Name NWOAS-D24 -Cmd %T%\d24.cmd -Done %T%\d24-done.txt -Timeout 150
findstr /c:"NWGD frames" %T%\d24-out.txt
for %%F in (%P%\g13b.png %P%\g13b-trace.log) do echo SIZE %%~nxF %%~zF
taskkill /f /im Godot_v4.7.2-stable_windows_arm64.exe >nul 2>&1 && echo D24 KILLED LEFTOVER
powershell -NoProfile -Command "$w=New-Object IO.StreamWriter 'C:\NWOAS\apps\p54\g13b-pick.txt'; $c=@{}; foreach($l in [IO.File]::ReadLines('C:\NWOAS\apps\p54\g13b-trace.log')){ $k=$l.Split(' ')[0]; if($k -match '^(measure-d3d12-rt-average|measure-d3d12-depth-average|measure-d3d12-translate-dump|measure-d3d12-pso-state|reject-)'){ $c[$k]++; if($c[$k] -le 300){ $w.WriteLine(($l -replace ' pid=\d+ tid=\d+ session=1','')) } } }; $w.Close(); $c.GetEnumerator() | %%{ 'COUNT '+$_.Value+' '+$_.Key }; $f=Get-ChildItem C:\NWOAS\apps\p54\g13b-dump; 'DUMP FILES '+$f.Count+' BYTES '+(($f|Measure-Object Length -Sum).Sum)"
echo APPS D24 DONE
