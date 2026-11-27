@echo off
echo APPS D20 G10 g10e: Godot arm64 d3d12 forward_plus (2792) DIAG=0x700 TAG=eb0d061f, 8 s
set T=C:\NWOAS\apps\godot
set P=C:\NWOAS\apps\p54
> %T%\d20.cmd echo @echo off
>> %T%\d20.cmd echo set APPLE_AGX_UMD_REFUSALS_ONLY=1
>> %T%\d20.cmd echo set APPLE_AGX_UMD_TRACE_FILE=%P%\g10e-trace.log
>> %T%\d20.cmd echo set APPLE_AGX_D3D12_DIAG=0x700
>> %T%\d20.cmd echo set APPLE_AGX_D3D12_DIAG_TAG=eb0d061f
>> %T%\d20.cmd echo set NWGD_SHOT=%P%\g10e.png
>> %T%\d20.cmd echo %T%\Godot_v4.7.2-stable_windows_arm64.exe --path %T%\proj --rendering-driver d3d12 --rendering-method forward_plus --resolution 1280x720 --disable-vsync ^> %T%\d20-out.txt 2^>^&1
>> %T%\d20.cmd echo echo done^> %T%\d20-done.txt
del /q %T%\d20-done.txt %P%\g10e.png %P%\g10e-trace.log %P%\g10e-pick.txt 2>nul
powershell -NoProfile -ExecutionPolicy Bypass -File C:\NWOAS\gpucov\usersess.ps1 -Name NWOAS-D20 -Cmd %T%\d20.cmd -Done %T%\d20-done.txt -Timeout 150
findstr /c:"NWGD frames" %T%\d20-out.txt
for %%F in (%P%\g10e.png %P%\g10e-trace.log) do echo SIZE %%~nxF %%~zF
taskkill /f /im Godot_v4.7.2-stable_windows_arm64.exe >nul 2>&1 && echo D20 KILLED LEFTOVER
powershell -NoProfile -Command "$n=0; $w=New-Object IO.StreamWriter 'C:\NWOAS\apps\p54\g10e-pick.txt'; $c=@{}; foreach($l in [IO.File]::ReadLines('C:\NWOAS\apps\p54\g10e-trace.log')){ $k=$l.Split(' ')[0]; $t=($l -replace ' pid=\d+ tid=\d+ session=1',''); if($k -eq 'measure-d3d12-present'){ $n++ }; if($k -match '^(measure-d3d12-rt-average|measure-d3d12-bind-dump|measure-d3d12-pso-state|reject-)' -or ($k -eq 'measure-d3d12-draw' -and $l -match 'hr=0x80004001')){ $c[$k]++; if($c[$k] -le 400){ $w.WriteLine($t) } } elseif(($n -eq 100 -or $n -eq 101 -or $n -eq 2) -and $k -match '^(measure-d3d12-pass-submit|measure-umd-submit|measure-gpu-completion|measure-gpu-stages|measure-gpu-tvb|measure-render-tile-layout|measure-d3d12-present)$'){ $w.WriteLine('F'+$n+' '+$t) } }; $w.Close(); $c.GetEnumerator() | %%{ 'COUNT '+$_.Value+' '+$_.Key }; 'PRESENTS '+$n; 'PICK BYTES '+(Get-Item C:\NWOAS\apps\p54\g10e-pick.txt).Length"
echo APPS D20 DONE
