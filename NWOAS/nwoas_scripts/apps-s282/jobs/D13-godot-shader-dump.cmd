@echo off
echo APPS D13 G7: Godot arm64 d3d12 forward_plus (2790) with DIAG=0x20 shader dump, 8 s run
set T=C:\NWOAS\apps\godot
set S=C:\NWOAS\apps\p54\shaders
if not exist %S% md %S%
icacls C:\NWOAS\apps\p54 /grant *S-1-5-32-545:(OI)(CI)M /T >nul
> %T%\d13.cmd echo @echo off
>> %T%\d13.cmd echo set APPLE_AGX_UMD_REFUSALS_ONLY=1
>> %T%\d13.cmd echo set APPLE_AGX_UMD_TRACE_FILE=C:\NWOAS\apps\p54\g7-trace.log
>> %T%\d13.cmd echo set APPLE_AGX_D3D12_DIAG=0x20
>> %T%\d13.cmd echo set APPLE_AGX_D3D12_SHADER_DUMP_DIR=%S%
>> %T%\d13.cmd echo set APPLE_AGX_D3D12_SHADER_DUMP_ALL=1
>> %T%\d13.cmd echo set NWGD_SHOT=%T%\d13.png
>> %T%\d13.cmd echo %T%\Godot_v4.7.2-stable_windows_arm64.exe --path %T%\proj --rendering-driver d3d12 --rendering-method forward_plus --resolution 1280x720 --disable-vsync ^> %T%\d13-out.txt 2^>^&1
>> %T%\d13.cmd echo echo done^> %T%\d13-done.txt
del /q %T%\d13-done.txt %T%\d13.png C:\NWOAS\apps\p54\g7-trace.log 2>nul
powershell -NoProfile -ExecutionPolicy Bypass -File C:\NWOAS\gpucov\usersess.ps1 -Name NWOAS-D13 -Cmd %T%\d13.cmd -Done %T%\d13-done.txt -Timeout 150
findstr /c:"NWGD frames" %T%\d13-out.txt
for %%F in (%T%\d13.png C:\NWOAS\apps\p54\g7-trace.log %S%\index.txt) do echo SIZE %%~nxF %%~zF
taskkill /f /im Godot_v4.7.2-stable_windows_arm64.exe >nul 2>&1 && echo D13 KILLED LEFTOVER
powershell -NoProfile -Command "$f=Get-ChildItem C:\NWOAS\apps\p54\shaders; 'FILES '+$f.Count+' BYTES '+(($f|Measure-Object Length -Sum).Sum); $f | ?{ $_.Name -match 'eb0d061f|2c296d4b|0f61f582|38203963' } | %%{ 'TAG '+$_.Name+' '+$_.Length }"
echo ---- PSO STATE eb0d061f (last field = DIAG)
findstr /c:"measure-d3d12-pso-state" C:\NWOAS\apps\p54\g7-trace.log | findstr /c:" eb0d061f " | powershell -NoProfile -Command "$n=0; foreach($l in $input){ $n++; if($n -le 2){ ($l -replace ' pid=\d+ tid=\d+ session=1 qpc=\d+','') } }; 'PSOLINES '+$n"
findstr /c:"measure-d3d12-shader-dump" C:\NWOAS\apps\p54\g7-trace.log | find /c /v ""
echo APPS D13 DONE
