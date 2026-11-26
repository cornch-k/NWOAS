@echo off
echo APPS H9 GRAVITYMARK d3d11 (2784) WITH refusal trace to C:\NWOAS\apps\big\gm11-2784-umd.log, then streamed summary (never read whole)
set T=C:\NWOAS\apps
> %T%\h9.cmd echo @echo off
>> %T%\h9.cmd echo set APPLE_AGX_UMD_TRACE_FILE=%T%\big\gm11-2784-umd.log
>> %T%\h9.cmd echo set APPLE_AGX_UMD_REFUSALS_ONLY=1
>> %T%\h9.cmd echo cd /d %T%\gm\GravityMark\bin
>> %T%\h9.cmd echo GravityMark.exe -temporal 1 -fps 1 -info 1 -benchmark 1 -d3d11 -vsync 0 -fullscreen 0 -width 1280 -height 720 -asteroids 50000 -close 1 -count 1 ^> %T%\h9-out.txt 2^>^&1
>> %T%\h9.cmd echo echo done^> %T%\h9-done.txt
del /q %T%\h9-done.txt %T%\h9-out.txt %T%\big\gm11-2784-umd.log 2>nul
powershell -NoProfile -ExecutionPolicy Bypass -File C:\NWOAS\gpucov\usersess.ps1 -Name NWOAS-H9 -Cmd %T%\h9.cmd -Done %T%\h9-done.txt -Timeout 420
findstr /c:"Score:" /c:"FPS:" %T%\h9-out.txt
for %%F in (%T%\big\gm11-2784-umd.log) do echo TRACE %%~zF
powershell -NoProfile -Command "$h=@{}; $r=@{}; foreach($l in [IO.File]::ReadLines('C:\NWOAS\apps\big\gm11-2784-umd.log')){ $i=$l.IndexOf(' '); if($i -lt 1){continue}; $k=$l.Substring(0,$i); $h[$k]++; if($k -eq 'measure-perf-reason'){ $w=($l -split ' ') | ?{ $_ -match '^[0-9a-f]{8}$' }; $t=''; for($j=4;$j -lt $w.Count;$j++){ $v=[Convert]::ToUInt32($w[$j],16); for($b=0;$b -lt 4;$b++){ $c=($v -shr (8*$b)) -band 255; if($c -ge 32 -and $c -lt 127){ $t+=[char]$c } } }; $t=($t -replace '\d+','#'); $r[$t]++ } }; $h.GetEnumerator() | sort Value -desc | select -First 8 | %%{ 'N '+$_.Value+' '+$_.Key }; $r.GetEnumerator() | sort Value -desc | select -First 26 | %%{ 'R '+$_.Value+' '+$_.Key }"
taskkill /f /im GravityMark.exe >nul 2>&1 && echo H9 KILLED LEFTOVER
echo APPS H9 DONE
