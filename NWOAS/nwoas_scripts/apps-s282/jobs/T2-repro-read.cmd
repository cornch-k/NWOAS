@echo off
echo APPS T2 read the repro trace: each reject-seterror with the 5 non-msaa lines before it and 2 after; clean up Task Manager / Cinebench
taskkill /im Taskmgr.exe /f >nul 2>&1
taskkill /im Cinebench.exe /f >nul 2>&1
powershell -NoProfile -Command "$l=Get-Content 'C:\NWOAS\apps\frozen-taskbar\trace2\explorer.exe-10060.log' -TotalCount 200000 | ?{ $_ -notmatch '^measure-msaa-check' }; 'KEPT '+$l.Count; $q0=[int64][regex]::Match($l[0],'qpc=(\d+)').Groups[1].Value; for($i=0;$i -lt $l.Count;$i++){ if($l[$i].StartsWith('reject-seterror')){ '--- seterror at kept line '+$i; $l[([Math]::Max(0,$i-5))..([Math]::Min($l.Count-1,$i+2))] | %%{ $t=[regex]::Match($_,'tid=(\d+)').Groups[1].Value; $q=[regex]::Match($_,'qpc=(\d+)').Groups[1].Value; $x=($_ -replace ' pid=\d+ tid=\d+ session=1 qpc=\d+',''); if($x.Length -gt 150){ $x=$x.Substring(0,150) }; ('t{0} +{1:N3}s {2}' -f $t,(([int64]$q-$q0)/24000000.0),$x) } } }; ($l | %%{ ($_ -split ' ')[0] } | group | sort Count -desc | select -First 12 | %%{ 'N '+$_.Count+' '+$_.Name })"
echo APPS T2 DONE
