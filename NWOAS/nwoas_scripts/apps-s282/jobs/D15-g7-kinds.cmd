@echo off
echo APPS D15 G7 trace: line kinds and perf-reason samples
powershell -NoProfile -Command "$h=@{}; $s=@{}; foreach($l in [IO.File]::ReadLines('C:\NWOAS\apps\p54\g7-trace.log')){ $k=$l.Split(' ')[0]; $h[$k]++; if($k -eq 'measure-perf-reason'){ $t=($l -replace '^.*qpc=\d+ ','' ); if($t.Length -gt 60){$t=$t.Substring(0,60)}; $s[$t]++ } }; $h.GetEnumerator() | sort Value -Descending | %%{ 'KIND '+$_.Value+' '+$_.Key }; $s.GetEnumerator() | sort Value -Descending | select -First 25 | %%{ 'REASON '+$_.Value+' '+$_.Key }"
echo APPS D15 DONE
