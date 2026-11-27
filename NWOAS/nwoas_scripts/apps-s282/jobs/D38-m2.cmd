@echo off
echo APPS D38 m2: Godot arm64 d3d12 mobile (2797) NWGD_SCENE=2 APPLE_AGX_D3D12_DIAG=0x100 APPLE_AGX_D3D12_DIAG_TAG=fb8223ee
set T=C:\NWOAS\apps\godot
set P=C:\NWOAS\apps\p54
> %T%\d38.cmd echo @echo off
>> %T%\d38.cmd echo set NWGD_SCENE=2
>> %T%\d38.cmd echo set APPLE_AGX_UMD_TRACE_FILE=%P%\m2-trace.log
>> %T%\d38.cmd echo set APPLE_AGX_D3D12_DIAG=0x100
>> %T%\d38.cmd echo set APPLE_AGX_D3D12_DIAG_TAG=fb8223ee
>> %T%\d38.cmd echo set NWGD_SHOT=%P%\m2.png
>> %T%\d38.cmd echo %T%\Godot_v4.7.2-stable_windows_arm64.exe --path %T%\proj --rendering-driver d3d12 --rendering-method mobile --resolution 1280x720 --disable-vsync ^> %T%\d38-out.txt 2^>^&1
>> %T%\d38.cmd echo echo done^> %T%\d38-done.txt
del /q %T%\d38-done.txt %P%\m2.png %P%\m2-trace.log 2>nul
powershell -NoProfile -ExecutionPolicy Bypass -File C:\NWOAS\gpucov\usersess.ps1 -Name NWOAS-D38 -Cmd %T%\d38.cmd -Done %T%\d38-done.txt -Timeout 120
findstr /c:"NWGD frames" %T%\d38-out.txt
for %%F in (%P%\m2.png %P%\m2-trace.log) do echo SIZE %%~nxF %%~zF
taskkill /f /im Godot_v4.7.2-stable_windows_arm64.exe >nul 2>&1 && echo D38 KILLED LEFTOVER
powershell -NoProfile -Command "$h=@{}; $pr=@{}; $r=0; foreach($l in [IO.File]::ReadLines('C:\NWOAS\apps\p54\m2-trace.log')){ if($l.StartsWith('measure-d3d12-rt-average')){ $t=($l -replace '^.* qpc=\d+ ',''); $h[$t]++ } elseif($l.StartsWith('measure-d3d12-presentation')){ $t=($l -replace '^.* qpc=\d+ ',''); $pr[$t]++ } elseif($l.StartsWith('reject-')){ $r++ } }; $h.GetEnumerator() | sort Value -Descending | select -First 10 | %%{ 'AVG x'+$_.Value+' '+$_.Key }; $pr.GetEnumerator() | select -First 8 | %%{ 'PRES x'+$_.Value+' '+$_.Key }; 'REJECTS '+$r"
echo APPS D38 DONE
