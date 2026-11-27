@echo off
echo APPS S5 start a detached sampler: waits 45 s (job channel idle), then samples disk counters for 10 s into C:\NWOAS\apps\idle-disk.txt
del /q C:\NWOAS\apps\idle-disk.txt 2>nul
> C:\NWOAS\apps\s5.ps1 echo Start-Sleep 45; $o=(Get-Counter '\PhysicalDisk(0*)\Disk Transfers/sec','\PhysicalDisk(0*)\Disk Bytes/sec','\PhysicalDisk(0*)\%% Idle Time','\Cache\Data Flushes/sec','\Process(System)\IO Data Operations/sec' -SampleInterval 2 -MaxSamples 5).CounterSamples ^| %%{ '{0} = {1:N1}' -f $_.Path,$_.CookedValue }; $o ^| Out-File C:\NWOAS\apps\idle-disk.txt
powershell -NoProfile -Command "Start-Process powershell -ArgumentList '-NoProfile','-ExecutionPolicy','Bypass','-File','C:\NWOAS\apps\s5.ps1' -WindowStyle Hidden"
echo APPS S5 DONE
