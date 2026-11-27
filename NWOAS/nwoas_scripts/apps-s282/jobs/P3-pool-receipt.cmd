@echo off
echo APPS P3 pool receipt (window size as the KMD sees it), driver version, GPU device state
set T=C:\NWOAS\apps\p53
for %%D in (C:\NWOAS\apps\p51 C:\NWOAS\apps\p53) do if exist %%D\nwgl_probe.exe set PB=%%D\nwgl_probe.exe
echo PROBE %PB%
> C:\NWOAS\apps\p3.cmd echo @echo off
>> C:\NWOAS\apps\p3.cmd echo %PB% --pool-receipt ^> C:\NWOAS\apps\p3-receipt.txt 2^>^&1
>> C:\NWOAS\apps\p3.cmd echo echo done^> C:\NWOAS\apps\p3-done.txt
del /q C:\NWOAS\apps\p3-done.txt C:\NWOAS\apps\p3-receipt.txt 2>nul
powershell -NoProfile -ExecutionPolicy Bypass -File C:\NWOAS\gpucov\usersess.ps1 -Name NWOAS-P3 -Cmd C:\NWOAS\apps\p3.cmd -Done C:\NWOAS\apps\p3-done.txt -Timeout 60
type C:\NWOAS\apps\p3-receipt.txt
powershell -NoProfile -Command "Get-CimInstance Win32_VideoController | %%{ 'VC '+$_.Name+' | '+$_.DriverVersion+' | '+$_.Status+' | '+$_.CurrentHorizontalResolution+'x'+$_.CurrentVerticalResolution }; $o=Get-CimInstance Win32_OperatingSystem; 'MEM total_mb='+[int]($o.TotalVisibleMemorySize/1024)+' free_mb='+[int]($o.FreePhysicalMemory/1024)"
echo APPS P3 DONE
