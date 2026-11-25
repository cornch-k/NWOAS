@echo off
rem 1-2 T7 (read only): task scheduler runs of NWOAS-S264-D28, boots/shutdowns and APPL0002 PnP events since 00:58
echo 1-2 T7 CHECK
powershell -NoProfile -NonInteractive -Command "$s=[datetime]'2026-11-26T00:58:00'; $t=@(Get-WinEvent -FilterHashtable @{LogName='Microsoft-Windows-TaskScheduler/Operational';StartTime=$s} -ErrorAction SilentlyContinue | Where-Object { $_.Message -like '*NWOAS-S264-D28*' }); 'T7 TASKEV '+$t.Count; foreach($x in ($t | Sort-Object TimeCreated)){ 'T7 TS '+$x.TimeCreated.ToString('s')+' id='+$x.Id }; $y=@(Get-WinEvent -FilterHashtable @{LogName='System';Id=12,13,1074,41,6008,1001,6005,6006;StartTime=$s} -ErrorAction SilentlyContinue); foreach($x in ($y | Sort-Object TimeCreated)){ 'T7 SYS '+$x.TimeCreated.ToString('s')+' id='+$x.Id }; $p=@(Get-WinEvent -FilterHashtable @{LogName='Microsoft-Windows-Kernel-PnP/Configuration';StartTime=$s} -ErrorAction SilentlyContinue | Where-Object { $_.Message -like '*APPL0002*' }); foreach($x in ($p | Sort-Object TimeCreated)){ 'T7 PNP '+$x.TimeCreated.ToString('s')+' id='+$x.Id }"
echo 1-2 T7 DONE
exit /b 0
