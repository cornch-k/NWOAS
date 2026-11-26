@echo off
echo APPS A1 DISK (read-only): partitions, volumes, what takes space on C:
powershell -NoProfile -Command "Get-Disk | ft Number,FriendlyName,BusType,@{n='GB';e={[math]::Round($_.Size/1GB,1)}},PartitionStyle -a | Out-String -Width 200; Get-Partition | ft DiskNumber,PartitionNumber,DriveLetter,Type,@{n='GB';e={[math]::Round($_.Size/1GB,2)}} -a | Out-String -Width 200; Get-Volume | ft DriveLetter,FileSystemLabel,FileSystem,@{n='GB';e={[math]::Round($_.Size/1GB,2)}},@{n='FreeGB';e={[math]::Round($_.SizeRemaining/1GB,2)}} -a | Out-String -Width 200"
powershell -NoProfile -Command "gci C:\ -Force -File -EA 0 | sort Length -desc | select -first 6 | %%{ 'FILE {0} {1:N2} GB' -f $_.Name,($_.Length/1GB) }"
powershell -NoProfile -Command "foreach($d in (gci C:\ -Force -Directory -EA 0)){ $s=(robocopy $d.FullName NUL /L /E /XJ /NFL /NDL /NJH /BYTES /R:0 /W:0 | sls '^\s*\S+ :\s+\d{7,}'); 'DIR {0} {1}' -f $d.Name,($s -replace '\s+',' ') }"
powershell -NoProfile -Command "foreach($d in (gci C:\NWOAS,C:\Users\*,'C:\Program Files','C:\Program Files (x86)',C:\ProgramData -Force -Directory -EA 0)){ $s=(robocopy $d.FullName NUL /L /E /XJ /NFL /NDL /NJH /BYTES /R:0 /W:0 | sls '^\s*\S+ :\s+\d{7,}'); $t=(($s -replace '\s+',' ') -split ' ')[3]; if([double]$t -gt 3e8){ 'SUB {0} {1:N2} GB' -f $d.FullName,([double]$t/1GB) } }"
echo APPS A1 DONE
