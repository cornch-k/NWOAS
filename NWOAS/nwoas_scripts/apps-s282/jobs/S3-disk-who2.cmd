@echo off
echo APPS S3 DISK ACTIVITY 2 (read-only): per-process IO operations/s and bytes/s (perf counters, 2 samples), top 10
powershell -NoProfile -Command "Get-CimInstance Win32_PerfFormattedData_PerfProc_Process | ?{ $_.Name -ne '_Total' -and $_.Name -ne 'Idle' } | sort IODataOperationsPersec -desc | select -First 10 Name,IDProcess,IODataOperationsPersec,IODataBytesPersec,IOOtherOperationsPersec | ft -a | Out-String -Width 140"
powershell -NoProfile -Command "Start-Sleep 3; Get-CimInstance Win32_PerfFormattedData_PerfProc_Process | ?{ $_.Name -ne '_Total' -and $_.Name -ne 'Idle' } | sort IODataOperationsPersec -desc | select -First 6 Name,IDProcess,IODataOperationsPersec,IODataBytesPersec | ft -a | Out-String -Width 140; Get-CimInstance Win32_PerfFormattedData_PerfDisk_LogicalDisk | select Name,DiskTransfersPersec,DiskBytesPersec,PercentIdleTime | ft -a | Out-String -Width 120"
echo APPS S3 DONE
