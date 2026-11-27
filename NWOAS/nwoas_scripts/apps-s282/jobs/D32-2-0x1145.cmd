@echo off
echo APPS D32 GODOT arm64 d3d12 forward_plus (2795) NWGD_SCENE=2 DIAG=0x1145 TAG=
set T=C:\NWOAS\apps\godot
set P=C:\NWOAS\apps\p54
> %T%\d32.cmd echo @echo off
>> %T%\d32.cmd echo set NWGD_SCENE=2
>> %T%\d32.cmd echo set APPLE_AGX_UMD_REFUSALS_ONLY=1
>> %T%\d32.cmd echo set APPLE_AGX_UMD_TRACE_FILE=%P%\d32-trace.log
>> %T%\d32.cmd echo set APPLE_AGX_D3D12_DIAG=0x1145
>> %T%\d32.cmd echo set APPLE_AGX_D3D12_DIAG_TAG=
>> %T%\d32.cmd echo set NWGD_SHOT=%P%\d32-2-0x1145.png
>> %T%\d32.cmd echo %T%\Godot_v4.7.2-stable_windows_arm64.exe --path %T%\proj --rendering-driver d3d12 --rendering-method forward_plus --resolution 1280x720 --disable-vsync ^> %T%\d32-out.txt 2^>^&1
>> %T%\d32.cmd echo echo done^> %T%\d32-done.txt
del /q %T%\d32-done.txt %P%\d32-2-0x1145.png %P%\d32-trace.log 2>nul
powershell -NoProfile -ExecutionPolicy Bypass -File C:\NWOAS\gpucov\usersess.ps1 -Name NWOAS-D32 -Cmd %T%\d32.cmd -Done %T%\d32-done.txt -Timeout 120
findstr /c:"NWGD frames" %T%\d32-out.txt
for %%F in (%P%\d32-2-0x1145.png) do echo SIZE %%~nxF %%~zF
taskkill /f /im Godot_v4.7.2-stable_windows_arm64.exe >nul 2>&1 && echo D32 KILLED LEFTOVER
powershell -NoProfile -Command "$h=@{}; $r=0; $sw=0; foreach($l in [IO.File]::ReadLines('C:\NWOAS\apps\p54\d32-trace.log')){ if($l.StartsWith('measure-d3d12-rt-average')){ $t=($l -replace '^.* qpc=\d+ ','').Split(' '); $k=$t[0]+' avg='+$t[7]+','+$t[8]+','+$t[9]+' diff='+$t[11]+' hr='+$t[3]; $h[$k]++ } elseif($l.StartsWith('reject-')){ $r++; if($r -le 4){ 'REJ '+($l -replace ' pid=\d+ tid=\d+ session=1 qpc=\d+','') } } elseif($l.StartsWith('measure-d3d12-pso-state') -and $l -match ' [46]000[0-9a-f]{4}$'){ $sw++; if($sw -le 3){ 'SWAP '+($l -replace '^.* qpc=\d+ ','') } } }; $h.GetEnumerator() | sort Value -Descending | select -First 8 | %%{ 'AVG x'+$_.Value+' '+$_.Key }; 'REJECTS '+$r+' SWAPPED '+$sw"
echo APPS D32 DONE
