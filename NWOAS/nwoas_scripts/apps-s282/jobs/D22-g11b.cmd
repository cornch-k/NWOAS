@echo off
echo APPS D22 G10 g11b: Godot arm64 d3d12 mobile (2793) DIAG=0x900 TAG=0f73df81, 8 s
set T=C:\NWOAS\apps\godot
set P=C:\NWOAS\apps\p54
> %T%\d22.cmd echo @echo off
>> %T%\d22.cmd echo set APPLE_AGX_UMD_REFUSALS_ONLY=1
>> %T%\d22.cmd echo set APPLE_AGX_UMD_TRACE_FILE=%P%\g11b-trace.log
>> %T%\d22.cmd echo set APPLE_AGX_D3D12_DIAG=0x900
>> %T%\d22.cmd echo set APPLE_AGX_D3D12_DIAG_TAG=0f73df81
>> %T%\d22.cmd echo set NWGD_SHOT=%P%\g11b.png
>> %T%\d22.cmd echo %T%\Godot_v4.7.2-stable_windows_arm64.exe --path %T%\proj --rendering-driver d3d12 --rendering-method mobile --resolution 1280x720 --disable-vsync ^> %T%\d22-out.txt 2^>^&1
>> %T%\d22.cmd echo echo done^> %T%\d22-done.txt
del /q %T%\d22-done.txt %P%\g11b.png %P%\g11b-trace.log %P%\g11b-pick.txt 2>nul
powershell -NoProfile -ExecutionPolicy Bypass -File C:\NWOAS\gpucov\usersess.ps1 -Name NWOAS-D22 -Cmd %T%\d22.cmd -Done %T%\d22-done.txt -Timeout 150
findstr /c:"NWGD frames" %T%\d22-out.txt
for %%F in (%P%\g11b.png %P%\g11b-trace.log) do echo SIZE %%~nxF %%~zF
taskkill /f /im Godot_v4.7.2-stable_windows_arm64.exe >nul 2>&1 && echo D22 KILLED LEFTOVER
powershell -NoProfile -Command "$n=0; $w=New-Object IO.StreamWriter 'C:\NWOAS\apps\p54\g11b-pick.txt'; $c=@{}; foreach($l in [IO.File]::ReadLines('C:\NWOAS\apps\p54\g11b-trace.log')){ $k=$l.Split(' ')[0]; $t=($l -replace ' pid=\d+ tid=\d+ session=1',''); if($k -eq 'measure-d3d12-present'){ $n++ }; if($k -match '^(measure-d3d12-rt-average|measure-d3d12-draw-args|measure-d3d12-draw-fetch|measure-d3d12-draw-instance|measure-d3d12-draw-cbv|measure-d3d12-draw-clip|reject-)' -or ($k -eq 'measure-d3d12-draw' -and $l -match 'hr=0x80004001')){ $c[$k]++; if($c[$k] -le 400){ $w.WriteLine($t) } } elseif(($n -eq 100 -or $n -eq 101 -or $n -eq 2) -and $k -match '^(measure-d3d12-pass-submit|measure-umd-submit|measure-gpu-completion|measure-gpu-stages|measure-gpu-tvb|measure-render-tile-layout|measure-d3d12-present)$'){ $w.WriteLine('F'+$n+' '+$t) } }; $w.Close(); $c.GetEnumerator() | %%{ 'COUNT '+$_.Value+' '+$_.Key }; 'PRESENTS '+$n; 'PICK BYTES '+(Get-Item C:\NWOAS\apps\p54\g11b-pick.txt).Length"
echo APPS D22 DONE
