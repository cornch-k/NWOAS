@echo off
echo APPS D16 G7 trace: all lines of one frame (between present 100 and 101) to a file
powershell -NoProfile -Command "$n=0; $w=New-Object IO.StreamWriter 'C:\NWOAS\apps\p54\g7-frame100.txt'; foreach($l in [IO.File]::ReadLines('C:\NWOAS\apps\p54\g7-trace.log')){ if($l.StartsWith('measure-d3d12-present ')){ $n++; if($n -gt 101){break} }; if($n -ge 100){ $w.WriteLine(($l -replace ' pid=\d+ tid=\d+ session=1','')) } }; $w.Close(); 'FRAME BYTES '+(Get-Item C:\NWOAS\apps\p54\g7-frame100.txt).Length"
echo APPS D16 DONE
