@echo off
rem 1-2 (2026-11-26) T4: startup task v4 = D28 (G3Armed=1 + restart ACPI\APPL0002\0) in EVERY boot, 1 min after start.
rem Skips: off-file C:\NWOAS\s264\d28-off; a bugcheck in the previous boot (System 1001 WER-SystemErrorReporting or
rem 41 with BugcheckCode != 0; 41 code 0 / 6008 alone = power cut -> still runs); already started (DEV OK stage 12 status 0).
rem Every line logs the device state read before the decision; v4 writes START before the restart (11-26: a restart
rem 90 s after boot cut the v3 RUN line). Replaces T1 (same task name). Undo: T2. Log: T3.
echo 1-2 T4 INSTALL D28 BOOT TASK V4
if not exist C:\NWOAS\s264 mkdir C:\NWOAS\s264
> C:\NWOAS\s264\D28-boot.ps1 echo $l='C:\NWOAS\s264\d28-boot.log'; $t=(Get-Date).ToString('s'); $k='HKLM:\SYSTEM\CurrentControlSet\Enum\ACPI\APPL0002\0\Device Parameters'
>> C:\NWOAS\s264\D28-boot.ps1 echo $d=Get-PnpDevice -InstanceId 'ACPI\APPL0002\0' -ErrorAction SilentlyContinue; $g=Get-Item $k; $p=' before: DEV '+$d.Status+' '+$d.Problem+' stage='+$g.GetValue('Wom1StartStage')+' status='+$g.GetValue('Wom1StartStatus')
>> C:\NWOAS\s264\D28-boot.ps1 echo if(Test-Path 'C:\NWOAS\s264\d28-off'){ Add-Content $l ($t+' v4 SKIP off-file'+$p); exit 0 }
>> C:\NWOAS\s264\D28-boot.ps1 echo $b=(Get-CimInstance Win32_OperatingSystem).LastBootUpTime; $e=@(Get-WinEvent -FilterHashtable @{LogName='System';Id=41,6008,1001;StartTime=$b.AddMinutes(-1)} -ErrorAction SilentlyContinue)
>> C:\NWOAS\s264\D28-boot.ps1 echo $bc=@($e ^| Where-Object { ($_.Id -eq 1001 -and $_.ProviderName -eq 'Microsoft-Windows-WER-SystemErrorReporting') -or ($_.Id -eq 41 -and [uint64]$_.Properties[0].Value -ne 0) })
>> C:\NWOAS\s264\D28-boot.ps1 echo $ev=' events='+(($e ^| ForEach-Object { $_.Id }) -join ',')
>> C:\NWOAS\s264\D28-boot.ps1 echo if($bc.Count -gt 0){ Add-Content $l ($t+' v4 SKIP bugcheck in previous boot'+$ev+$p); exit 0 }
>> C:\NWOAS\s264\D28-boot.ps1 echo if($d.Status -eq 'OK' -and $g.GetValue('Wom1StartStage') -eq 12 -and $g.GetValue('Wom1StartStatus') -eq 0){ Add-Content $l ($t+' v4 SKIP already started'+$ev+$p); exit 0 }
>> C:\NWOAS\s264\D28-boot.ps1 echo $n=@(Get-PhysicalDisk -ErrorAction SilentlyContinue ^| Where-Object { $_.BusType -eq 'NVMe' }).Count
>> C:\NWOAS\s264\D28-boot.ps1 echo Add-Content $l ($t+' v4 START nvme='+$n+$ev+$p)
>> C:\NWOAS\s264\D28-boot.ps1 echo New-ItemProperty -Path $k -Name G3Armed -PropertyType DWord -Value 1 -Force ^| Out-Null
>> C:\NWOAS\s264\D28-boot.ps1 echo $o=(pnputil /restart-device 'ACPI\APPL0002\0' 2^>^&1) -join ' '; Start-Sleep -Seconds 45
>> C:\NWOAS\s264\D28-boot.ps1 echo $d=Get-PnpDevice -InstanceId 'ACPI\APPL0002\0' -ErrorAction SilentlyContinue; $g=Get-Item $k
>> C:\NWOAS\s264\D28-boot.ps1 echo Add-Content $l ($t+' v4 RUN nvme='+$n+$ev+$p+' restart: '+$o+' -^> DEV '+$d.Status+' '+$d.Problem+' stage='+$g.GetValue('Wom1StartStage')+' status='+$g.GetValue('Wom1StartStatus')+' end '+(Get-Date).ToString('s'))
type C:\NWOAS\s264\D28-boot.ps1
schtasks /create /f /tn "NWOAS-S264-D28" /sc onstart /delay 0001:00 /ru SYSTEM /rl HIGHEST /tr "powershell.exe -NoProfile -NonInteractive -ExecutionPolicy Bypass -File C:\NWOAS\s264\D28-boot.ps1"
echo 1-2 T4 SCHTASKS EXIT %ERRORLEVEL%
schtasks /query /tn "NWOAS-S264-D28" /fo LIST
echo 1-2 T4 DONE
exit /b 0
