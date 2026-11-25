@echo off
rem 4-2 T9 (read only): driver load failure details, CodeIntegrity, test signing, driver services
echo 4-2 T9 CHECK
bcdedit /enum {current} | findstr /i "testsigning nointegritychecks path description"
sc query type= driver state= all | findstr /i "SERVICE_NAME: nw SERVICE_NAME: apple"
powershell -NoProfile -NonInteractive -Command "$s=[datetime]'2026-11-26T01:15:00'; foreach($x in (@(Get-WinEvent -FilterHashtable @{LogName='System';Id=219,7000,7026;StartTime=$s} -ErrorAction SilentlyContinue) | Sort-Object TimeCreated | Select-Object -First 12)){ 'T9 EV '+$x.TimeCreated.ToString('s')+' id='+$x.Id+' '+($x.Message -replace '\s+',' ').Substring(0,[Math]::Min(260,($x.Message -replace '\s+',' ').Length)) }; foreach($x in (@(Get-WinEvent -FilterHashtable @{LogName='Microsoft-Windows-CodeIntegrity/Operational';StartTime=$s} -ErrorAction SilentlyContinue) | Sort-Object TimeCreated | Select-Object -First 12)){ 'T9 CI '+$x.TimeCreated.ToString('s')+' id='+$x.Id+' '+($x.Message -replace '\s+',' ').Substring(0,[Math]::Min(260,($x.Message -replace '\s+',' ').Length)) }; foreach($n in 'nwoaswifi','NwoasBthX','nwoasaudio','AppleAgxRenderAdmission'){ $k='HKLM:\SYSTEM\CurrentControlSet\Services\'+$n; if(Test-Path $k){ $p=(Get-ItemProperty $k).ImagePath; 'T9 SVC '+$n+' start='+(Get-ItemProperty $k).Start+' image='+$p } else { 'T9 SVC '+$n+' missing' } }"
echo 4-2 T9 DONE
exit /b 0
