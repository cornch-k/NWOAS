@echo off
echo APPS S15 T4: turn the UMD refusal trace on for the running explorer.exe for 12 s (registry switch), then off; summarise the file (streamed)
set D=C:\NWOAS\apps\frozen-taskbar\trace
if not exist %D% md %D%
icacls %D% /grant *S-1-5-32-545:(OI)(CI)M /T >nul
if not exist C:\NWOAS\umdtrace-seen md C:\NWOAS\umdtrace-seen
icacls C:\NWOAS\umdtrace-seen /grant *S-1-5-32-545:(OI)(CI)M /T >nul
reg add HKLM\SOFTWARE\NWOAS\AgxUmdTrace /v Dir /t REG_SZ /d %D% /f >nul
reg add HKLM\SOFTWARE\NWOAS\AgxUmdTrace /v Process /t REG_SZ /d explorer.exe /f >nul
reg add HKLM\SOFTWARE\NWOAS\AgxUmdTrace /v RefusalsOnly /t REG_DWORD /d 1 /f >nul
ping -n 14 127.0.0.1 >nul
reg delete HKLM\SOFTWARE\NWOAS\AgxUmdTrace /f >nul
ping -n 4 127.0.0.1 >nul
dir /b %D% C:\NWOAS\umdtrace-seen 2>nul
powershell -NoProfile -Command "foreach($f in (gci C:\NWOAS\apps\frozen-taskbar\trace\*.log -EA 0)){ 'FILE '+$f.Name+' '+$f.Length; $h=@{}; $n=0; $first=@(); foreach($l in [IO.File]::ReadLines($f.FullName)){ $n++; $x=($l -replace ' pid=\d+ tid=\d+ session=1 qpc=\d+',''); $k=(($x -split ' ')[0..1] -join ' '); $h[$k]++; if($h[$k] -le 2 -and $first.Count -lt 40){ $first+=('L '+$x) } }; 'LINES '+$n; $h.GetEnumerator() | sort Value -desc | select -First 20 | %%{ 'N '+$_.Value+' '+$_.Name }; $first | %%{ if($_.Length -gt 230){ $_.Substring(0,230) } else { $_ } } }; gci C:\NWOAS\umdtrace-seen\*explorer* -EA 0 | %%{ 'SEEN '+$_.Name; Get-Content $_.FullName -TotalCount 6 | %%{ '  '+$_ } }"
echo APPS S15 DONE
