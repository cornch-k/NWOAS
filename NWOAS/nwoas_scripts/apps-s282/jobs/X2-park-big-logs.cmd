@echo off
echo APPS X2: move UMD trace files larger than 20 MB out of the way (C:\NWOAS\apps\big, never read whole), sizes, pagefile, free RAM
if not exist C:\NWOAS\apps\big md C:\NWOAS\apps\big
for %%F in (C:\NWOAS\apps\*-umd.log C:\NWOAS\apps\*.log) do if %%~zF GTR 20000000 (move /y %%F C:\NWOAS\apps\big\ >nul & echo MOVED %%~nxF %%~zF)
dir C:\NWOAS\apps\big | findstr /i "log"
wmic pagefile get AllocatedBaseSize,CurrentUsage,PeakUsage 2>nul
wmic OS get FreePhysicalMemory,TotalVisibleMemorySize 2>nul
reg query "HKLM\SYSTEM\CurrentControlSet\Control\Session Manager\Memory Management" /v PagingFiles
echo APPS X2 DONE
