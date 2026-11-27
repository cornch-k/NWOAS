@echo off
echo APPS S18 restart explorer.exe in the user session (evidence already saved), then idle disk counters and explorer CPU after 40 s
set T=C:\NWOAS\apps\frozen-taskbar
> %T%\rx.cmd echo taskkill /f /im explorer.exe
>> %T%\rx.cmd echo ping -n 3 127.0.0.1 ^>nul
>> %T%\rx.cmd echo start explorer.exe
>> %T%\rx.cmd echo echo done^> %T%\rx-done.txt
del /q %T%\rx-done.txt 2>nul
powershell -NoProfile -ExecutionPolicy Bypass -File C:\NWOAS\gpucov\usersess.ps1 -Name NWOAS-S18 -Cmd %T%\rx.cmd -Done %T%\rx-done.txt -Timeout 60
ping -n 41 127.0.0.1 >nul
powershell -NoProfile -Command "Get-Process explorer -EA 0 | %%{ 'EXPLORER pid='+$_.Id+' start='+$_.StartTime.ToString('HH:mm:ss')+' cpu_s='+[int]$_.CPU+' warp='+[bool]($_.Modules | ?{ $_.ModuleName -eq 'D3D10Warp.dll' }) }; $a=(Get-Process explorer | measure CPU -Sum).Sum; Start-Sleep 5; $b=(Get-Process explorer | measure CPU -Sum).Sum; 'EXPLORER cpu_ms_in_5s='+[int](($b-$a)*1000); (Get-Counter '\PhysicalDisk(0*)\Disk Transfers/sec','\Cache\Data Flushes/sec','\Process(System)\IO Data Operations/sec' -SampleInterval 2 -MaxSamples 3).CounterSamples | %%{ '{0} = {1:N1}' -f ($_.Path -replace '^\\\\[^\\]+',''),$_.CookedValue }"
echo APPS S18 DONE
