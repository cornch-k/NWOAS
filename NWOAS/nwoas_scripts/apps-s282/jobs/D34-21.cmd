@echo off
echo APPS D34 GODOT arm64 d3d12 forward_plus (2796) NWGD_SCENE=21 with refusal trace
set T=C:\NWOAS\apps\godot
set P=C:\NWOAS\apps\p54
> %T%\d34.cmd echo @echo off
>> %T%\d34.cmd echo set NWGD_SCENE=21
>> %T%\d34.cmd echo set APPLE_AGX_UMD_REFUSALS_ONLY=1
>> %T%\d34.cmd echo set APPLE_AGX_UMD_TRACE_FILE=%P%\d34-21-trace.log
>> %T%\d34.cmd echo set NWGD_SHOT=%P%\d34-21.png
>> %T%\d34.cmd echo %T%\Godot_v4.7.2-stable_windows_arm64.exe --path %T%\proj --rendering-driver d3d12 --rendering-method forward_plus --resolution 1280x720 --disable-vsync ^> %T%\d34-out.txt 2^>^&1
>> %T%\d34.cmd echo echo done^> %T%\d34-done.txt
del /q %T%\d34-done.txt %P%\d34-21.png %P%\d34-21-trace.log 2>nul
powershell -NoProfile -ExecutionPolicy Bypass -File C:\NWOAS\gpucov\usersess.ps1 -Name NWOAS-D34 -Cmd %T%\d34.cmd -Done %T%\d34-done.txt -Timeout 120
powershell -NoProfile -Command "Get-Content C:\NWOAS\apps\godot\d34-out.txt -TotalCount 60 | ?{ $_ -match 'NWGD|ERROR|at:' } | select -First 14 | %%{ 'O '+$_ }"
for %%F in (%P%\d34-21.png %P%\d34-21-trace.log) do echo SIZE %%~nxF %%~zF
taskkill /f /im Godot_v4.7.2-stable_windows_arm64.exe >nul 2>&1 && echo D34 KILLED LEFTOVER
findstr /b /c:"reject-" %P%\d34-21-trace.log | powershell -NoProfile -Command "$n=0; foreach($l in $input){ $n++; if($n -le 14){ ($l -replace ' pid=\d+ tid=\d+ session=1 qpc=\d+','') } }; 'REJECTLINES '+$n"
powershell -NoProfile -Command "$q=New-Object 'Collections.Generic.Queue[string]'; $hit=0; foreach($l in [IO.File]::ReadLines('C:\NWOAS\apps\p54\d34-21-trace.log')){ if($l.StartsWith('reject-')){ $hit=1; break }; $q.Enqueue($l); if($q.Count -gt 30){[void]$q.Dequeue()} }; if($hit){ $q.ToArray() | %%{ 'PRE '+($_ -replace ' pid=\d+ tid=\d+ session=1 qpc=\d+','') } }"
echo APPS D34 DONE
