@echo off
echo APPS T1 REPRO taskbar freeze: explorer UMD refusal trace on from its start, Cinebench CPU test + Task Manager open/close, then look for reject-seterror
set D=C:\NWOAS\apps\frozen-taskbar\trace2
if not exist %D% md %D%
icacls %D% /grant *S-1-5-32-545:(OI)(CI)M /T >nul
del /q %D%\*.log 2>nul
reg add HKLM\SOFTWARE\NWOAS\AgxUmdTrace /v Dir /t REG_SZ /d %D% /f >nul
reg add HKLM\SOFTWARE\NWOAS\AgxUmdTrace /v Process /t REG_SZ /d explorer.exe /f >nul
reg add HKLM\SOFTWARE\NWOAS\AgxUmdTrace /v RefusalsOnly /t REG_DWORD /d 1 /f >nul
set T=C:\NWOAS\apps\frozen-taskbar
> %T%\t1r.cmd echo taskkill /f /im explorer.exe
>> %T%\t1r.cmd echo ping -n 3 127.0.0.1 ^>nul
>> %T%\t1r.cmd echo start explorer.exe
>> %T%\t1r.cmd echo ping -n 12 127.0.0.1 ^>nul
>> %T%\t1r.cmd echo cd /d C:\NWOAS\cb26\app
>> %T%\t1r.cmd echo start "" Cinebench.exe g_CinebenchCpuXTest=true g_CinebenchMinimumTestDuration=60
>> %T%\t1r.cmd echo for /l %%%%i in (1,1,6) do (ping -n 16 127.0.0.1 ^>nul ^& start taskmgr.exe ^& ping -n 9 127.0.0.1 ^>nul ^& taskkill /im Taskmgr.exe /f ^>nul 2^>^&1)
>> %T%\t1r.cmd echo echo done^> %T%\t1r-done.txt
del /q %T%\t1r-done.txt 2>nul
powershell -NoProfile -ExecutionPolicy Bypass -File C:\NWOAS\gpucov\usersess.ps1 -Name NWOAS-T1 -Cmd %T%\t1r.cmd -Done %T%\t1r-done.txt -Timeout 300
reg delete HKLM\SOFTWARE\NWOAS\AgxUmdTrace /f >nul
powershell -NoProfile -Command "Get-Process explorer,Cinebench,Taskmgr -EA 0 | %%{ 'PROC '+$_.Name+' pid='+$_.Id+' cpu_s='+[int]$_.CPU+' warp='+[bool]($_.Modules | ?{ $_.ModuleName -eq 'D3D10Warp.dll' }) }; $a=(Get-Process explorer | measure CPU -Sum).Sum; Start-Sleep 5; $b=(Get-Process explorer | measure CPU -Sum).Sum; 'EXPLORER cpu_ms_in_5s='+[int](($b-$a)*1000); foreach($f in (gci C:\NWOAS\apps\frozen-taskbar\trace2\*.log -EA 0)){ $l=Get-Content $f.FullName -TotalCount 200000; 'TRACE '+$f.Name+' bytes='+$f.Length+' lines_read='+$l.Count+' seterror='+@($l -match '^reject-seterror').Count+' rejects='+@($l -match '^reject-').Count; $l -match '^reject-' | select -First 6 | %%{ 'R '+($_ -replace ' pid=\d+ tid=\d+ session=1','') } }"
echo APPS T1 DONE
