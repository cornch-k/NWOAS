@echo off
echo APPS D4 read the Godot d3d12 trace (92 KB): lines with a failing hr before the first cxx throw, and the 14 lines before it
powershell -NoProfile -Command "$l=Get-Content C:\NWOAS\apps\godot\d3-umd.log -TotalCount 3000 | %%{ $_ -replace ' pid=\d+ tid=\d+ session=1 qpc=\d+','' }; 'lines='+$l.Count; $f=0; for($i=0;$i -lt $l.Count;$i++){ if($l[$i].StartsWith('reject-cxx-throw')){ $f=$i; break } }; 'first_throw_line='+$f; $l[0..($f-1)] | ?{ $_ -notmatch 'hr=0x0000000[01] ' } | select -First 24 | %%{ 'E '+$_ }; $l[([Math]::Max(0,$f-14))..($f-1)] | %%{ 'B '+$_ }; $l[0..($f-1)] | %%{ ($_ -split ' ')[0] } | group | sort Count -desc | select -First 14 | %%{ 'N '+$_.Count+' '+$_.Name }"
echo APPS D4 DONE
