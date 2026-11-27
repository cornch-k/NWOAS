@echo off
echo APPS D31 GODOT arm64 d3d12 forward_plus (2795) NWGD_SCENE=2 (one unshaded box) full receipts DIAG=0xcf00, dump all
set T=C:\NWOAS\apps\godot
set P=C:\NWOAS\apps\p54
if not exist %P%\s2-dump md %P%\s2-dump
icacls %P% /grant *S-1-5-32-545:(OI)(CI)M /T >nul
> %T%\d31.cmd echo @echo off
>> %T%\d31.cmd echo set NWGD_SCENE=2
>> %T%\d31.cmd echo set APPLE_AGX_UMD_REFUSALS_ONLY=1
>> %T%\d31.cmd echo set APPLE_AGX_UMD_TRACE_FILE=%P%\s2-trace.log
>> %T%\d31.cmd echo set APPLE_AGX_D3D12_DIAG=0xcf00
>> %T%\d31.cmd echo set APPLE_AGX_D3D12_DUMP_TAG=all
>> %T%\d31.cmd echo set APPLE_AGX_D3D12_SHADER_DUMP_DIR=%P%\s2-dump
>> %T%\d31.cmd echo set NWGD_SHOT=%P%\s2.png
>> %T%\d31.cmd echo %T%\Godot_v4.7.2-stable_windows_arm64.exe --path %T%\proj --rendering-driver d3d12 --rendering-method forward_plus --resolution 1280x720 --disable-vsync ^> %T%\d31-out.txt 2^>^&1
>> %T%\d31.cmd echo echo done^> %T%\d31-done.txt
del /q %T%\d31-done.txt %P%\s2.png %P%\s2-trace.log %P%\s2-pick.txt %P%\s2-frame.txt 2>nul
powershell -NoProfile -ExecutionPolicy Bypass -File C:\NWOAS\gpucov\usersess.ps1 -Name NWOAS-D31 -Cmd %T%\d31.cmd -Done %T%\d31-done.txt -Timeout 150
findstr /c:"NWGD" %T%\d31-out.txt
for %%F in (%P%\s2.png %P%\s2-trace.log) do echo SIZE %%~nxF %%~zF
taskkill /f /im Godot_v4.7.2-stable_windows_arm64.exe >nul 2>&1 && echo D31 KILLED LEFTOVER
powershell -NoProfile -Command "$w=New-Object IO.StreamWriter 'C:\NWOAS\apps\p54\s2-pick.txt'; $fw=New-Object IO.StreamWriter 'C:\NWOAS\apps\p54\s2-frame.txt'; $c=@{}; $n=0; foreach($l in [IO.File]::ReadLines('C:\NWOAS\apps\p54\s2-trace.log')){ $k=$l.Split(' ')[0]; $t=($l -replace ' pid=\d+ tid=\d+ session=1',''); if($k -eq 'measure-d3d12-present'){ $n++ }; if($n -eq 100){ $fw.WriteLine($t) }; if($k -match '^(measure-d3d12-(rt-average|depth-average|translate-dump|pso-state|draw-state|asahi-draw|draw-args|draw-fetch|draw-instance|draw-cbv|draw-clip|bind-dump|pass-submit)|reject-)'){ $c[$k]++; if($c[$k] -le 60){ $w.WriteLine($t) } } }; $w.Close(); $fw.Close(); $c.GetEnumerator() | %%{ 'COUNT '+$_.Value+' '+$_.Key }; 'PRESENTS '+$n; $f=Get-ChildItem C:\NWOAS\apps\p54\s2-dump; 'DUMP FILES '+$f.Count+' BYTES '+(($f|Measure-Object Length -Sum).Sum); del C:\NWOAS\apps\p54\s2-dump.zip -EA 0; Compress-Archive -Path ($f | ?{ $_.Length -lt 300000 -and $_.Name -notmatch '\.bin$' }).FullName -DestinationPath C:\NWOAS\apps\p54\s2-dump.zip; 'ZIP '+(Get-Item C:\NWOAS\apps\p54\s2-dump.zip).Length"
echo APPS D31 DONE
