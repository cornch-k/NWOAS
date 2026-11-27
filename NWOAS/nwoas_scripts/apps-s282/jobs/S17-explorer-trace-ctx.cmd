@echo off
echo APPS S17 explorer UMD trace: the lines that are not msaa-check (first 9000 lines read), in order with tid, to see one full create/fail cycle
powershell -NoProfile -Command "$l=Get-Content 'C:\NWOAS\apps\frozen-taskbar\trace\Explorer.EXE-5240.log' -TotalCount 9000; $n=0; $c=0; foreach($x in $l){ $n++; if($x -match '^measure-msaa-check'){ continue }; $c++; if($c -gt 110){ break }; $t=[regex]::Match($x,'tid=(\d+)').Groups[1].Value; $q=[regex]::Match($x,'qpc=(\d+)').Groups[1].Value; $y=($x -replace ' pid=\d+ tid=\d+ session=1 qpc=\d+',''); if($y.Length -gt 150){ $y=$y.Substring(0,150) }; ('{0,5} t{1} q{2} {3}' -f $n,$t,$q.Substring([Math]::Max(0,$q.Length-9)),$y) }"
echo APPS S17 DONE
