@echo off
echo APPS P2 PERF REASONS (streamed): decode the text of measure-perf-reason lines of the GravityMark d3d11 trace, group
powershell -NoProfile -Command "$h=@{}; $n=0; foreach($l in [IO.File]::ReadLines('C:\NWOAS\apps\big\h5-d3d11-umd.log')){ if(-not $l.StartsWith('measure-perf-reason')){continue}; $n++; $w=($l -split ' ') | ?{ $_ -match '^[0-9a-f]{8}$' }; $t=''; for($i=4;$i -lt $w.Count;$i++){ $v=[Convert]::ToUInt32($w[$i],16); for($b=0;$b -lt 4;$b++){ $c=($v -shr (8*$b)) -band 255; if($c -ge 32 -and $c -lt 127){ $t+=[char]$c } } }; $k=$t+' | n1='+$w[1]+' n3='+$w[3]; $h[$t]++ }; 'total='+$n; $h.GetEnumerator() | sort Value -desc | select -First 25 | %%{ 'R '+$_.Value+' '+$_.Key }"
powershell -NoProfile -Command "$c=0; foreach($l in [IO.File]::ReadLines('C:\NWOAS\apps\big\h5-d3d11-umd.log')){ if($l.StartsWith('measure-perf-reason')){ $c++; if($c -in 5,50,500,1500,2500,3500,4000){ 'X '+($l -replace ' pid=\d+ tid=\d+ session=1','') } } }"
echo APPS P2 DONE
