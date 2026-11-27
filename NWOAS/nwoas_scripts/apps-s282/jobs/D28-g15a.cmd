@echo off
echo APPS D28 g15a: Godot arm64 d3d12 forward_plus (2795) DIAG=0x8100 TAG=2c296d4b DUMP=0, 8 s
set T=C:\NWOAS\apps\godot
set P=C:\NWOAS\apps\p54
if not exist %P%\g15a-dump md %P%\g15a-dump
icacls %P% /grant *S-1-5-32-545:(OI)(CI)M /T >nul
> %T%\d28.cmd echo @echo off
>> %T%\d28.cmd echo set APPLE_AGX_UMD_REFUSALS_ONLY=1
>> %T%\d28.cmd echo set APPLE_AGX_UMD_TRACE_FILE=%P%\g15a-trace.log
>> %T%\d28.cmd echo set APPLE_AGX_D3D12_DIAG=0x8100
>> %T%\d28.cmd echo set APPLE_AGX_D3D12_DIAG_TAG=2c296d4b
>> %T%\d28.cmd echo set APPLE_AGX_D3D12_DUMP_TAG=0
>> %T%\d28.cmd echo set APPLE_AGX_D3D12_SHADER_DUMP_DIR=%P%\g15a-dump
>> %T%\d28.cmd echo set NWGD_SHOT=%P%\g15a.png
>> %T%\d28.cmd echo %T%\Godot_v4.7.2-stable_windows_arm64.exe --path %T%\proj --rendering-driver d3d12 --rendering-method forward_plus --resolution 1280x720 --disable-vsync ^> %T%\d28-out.txt 2^>^&1
>> %T%\d28.cmd echo echo done^> %T%\d28-done.txt
del /q %T%\d28-done.txt %P%\g15a.png %P%\g15a-trace.log %P%\g15a-pick.txt 2>nul
powershell -NoProfile -ExecutionPolicy Bypass -File C:\NWOAS\gpucov\usersess.ps1 -Name NWOAS-D28 -Cmd %T%\d28.cmd -Done %T%\d28-done.txt -Timeout 150
findstr /c:"NWGD frames" %T%\d28-out.txt
for %%F in (%P%\g15a.png %P%\g15a-trace.log) do echo SIZE %%~nxF %%~zF
taskkill /f /im Godot_v4.7.2-stable_windows_arm64.exe >nul 2>&1 && echo D28 KILLED LEFTOVER
powershell -NoProfile -Command "$w=New-Object IO.StreamWriter 'C:\NWOAS\apps\p54\g15a-pick.txt'; $c=@{}; foreach($l in [IO.File]::ReadLines('C:\NWOAS\apps\p54\g15a-trace.log')){ $k=$l.Split(' ')[0]; if($k -match '^(measure-d3d12-rt-average|measure-d3d12-asahi-draw|measure-d3d12-draw-state|reject-)'){ $c[$k]++; if($c[$k] -le 300){ $w.WriteLine(($l -replace ' pid=\d+ tid=\d+ session=1','')) } } }; $w.Close(); $c.GetEnumerator() | %%{ 'COUNT '+$_.Value+' '+$_.Key }; $f=Get-ChildItem C:\NWOAS\apps\p54\g15a-dump; 'DUMP FILES '+$f.Count+' BYTES '+(($f|Measure-Object Length -Sum).Sum)"
echo APPS D28 DONE
