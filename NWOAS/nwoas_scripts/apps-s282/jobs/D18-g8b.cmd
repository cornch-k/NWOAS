@echo off
echo APPS D18 G8 g8b: Godot arm64 d3d12 forward_plus (2791) DIAG=0x145 TAG=eb0d061f, 8 s
set T=C:\NWOAS\apps\godot
set P=C:\NWOAS\apps\p54
> %T%\d18.cmd echo @echo off
>> %T%\d18.cmd echo set APPLE_AGX_UMD_REFUSALS_ONLY=1
>> %T%\d18.cmd echo set APPLE_AGX_UMD_TRACE_FILE=%P%\g8b-trace.log
>> %T%\d18.cmd echo set APPLE_AGX_D3D12_DIAG=0x145
>> %T%\d18.cmd echo set APPLE_AGX_D3D12_DIAG_TAG=eb0d061f
>> %T%\d18.cmd echo set NWGD_SHOT=%P%\g8b.png
>> %T%\d18.cmd echo %T%\Godot_v4.7.2-stable_windows_arm64.exe --path %T%\proj --rendering-driver d3d12 --rendering-method forward_plus --resolution 1280x720 --disable-vsync ^> %T%\d18-out.txt 2^>^&1
>> %T%\d18.cmd echo echo done^> %T%\d18-done.txt
del /q %T%\d18-done.txt %P%\g8b.png %P%\g8b-trace.log 2>nul
powershell -NoProfile -ExecutionPolicy Bypass -File C:\NWOAS\gpucov\usersess.ps1 -Name NWOAS-D18 -Cmd %T%\d18.cmd -Done %T%\d18-done.txt -Timeout 150
findstr /c:"NWGD frames" %T%\d18-out.txt
for %%F in (%P%\g8b.png %P%\g8b-trace.log) do echo SIZE %%~nxF %%~zF
taskkill /f /im Godot_v4.7.2-stable_windows_arm64.exe >nul 2>&1 && echo D18 KILLED LEFTOVER
findstr /b /c:"measure-d3d12-rt-average" %P%\g8b-trace.log | powershell -NoProfile -Command "$n=0; $h=@{}; foreach($l in $input){ $n++; $t=($l -replace '^.* qpc=\d+ ',''); $h[$t]++; }; $h.GetEnumerator() | sort Value -Descending | select -First 14 | %%{ 'AVG x'+$_.Value+' '+$_.Key }; 'AVGLINES '+$n"
findstr /b /c:"measure-d3d12-pso-state" %P%\g8b-trace.log | powershell -NoProfile -Command "$n=0; foreach($l in $input){ $t=($l -replace '^.* qpc=\d+ ',''); if($t -match ' 4000[0-9a-f]{4}$'){ $n++; if($n -le 8){ 'PSO '+$t } } }; 'SWAPPED '+$n"
findstr /b /c:"reject-" %P%\g8b-trace.log | powershell -NoProfile -Command "$n=0; foreach($l in $input){ $n++; if($n -le 8){ ($l -replace ' pid=\d+ tid=\d+ session=1 qpc=\d+','') } }; 'REJECTLINES '+$n"
echo APPS D18 DONE
