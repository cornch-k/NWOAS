@echo off
echo APPS S7 which files change (read-only): detached sampler reads the NTFS change journal over 6 idle seconds, groups by file name
del /q C:\NWOAS\apps\usn-out.txt 2>nul
> C:\NWOAS\apps\s7.ps1 echo Start-Sleep 30; $q=fsutil usn queryjournal C:; $n=(($q ^| sls 'Next Usn^|USN').Line ^| select -First 3) -join ' / '; $u=[regex]::Match(($q -join ' '),'0x[0-9a-fA-F]{8,16}(?=\s*(Lowest^|$^|\S))'); $all=[regex]::Matches(($q -join ' '),'0x[0-9a-fA-F]+'); $next=$all[1].Value; Start-Sleep 6; $r=fsutil usn readjournal C: startusn=$next; $names=$r ^| sls '^^(File name)\s*:\s*(.+)$' ^| %%{ $_.Matches[0].Groups[2].Value.Trim() }; $o=@('Q '+($q -join ' ^| ')); $o+='NEXT '+$next+' records='+@($names).Count; $o+=($names ^| group ^| sort Count -desc ^| select -First 15 ^| %%{ 'F '+$_.Count+' '+$_.Name }); $o ^| Out-File C:\NWOAS\apps\usn-out.txt
powershell -NoProfile -Command "Start-Process powershell -ArgumentList '-NoProfile','-ExecutionPolicy','Bypass','-File','C:\NWOAS\apps\s7.ps1' -WindowStyle Hidden"
echo APPS S7 DONE
