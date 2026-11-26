@echo off
echo APPS X4 R0: measure-memory lines of the 2785 B19 trace (findstr, stream), around the reject lines
for %%F in (C:\NWOAS\apps\p51\b19-trace.log) do echo TRACE %%~zF
findstr /b /c:"measure-memory" /c:"reject-" C:\NWOAS\apps\p51\b19-trace.log | powershell -NoProfile -Command "$a=New-Object Collections.ArrayList; foreach($l in $input){ [void]$a.Add(($l -replace ' pid=\d+ tid=\d+ session=1','')) }; 'LINES '+$a.Count; $names=@{}; foreach($l in $a){ $names[($l -split ' ')[0]]++ }; $names.GetEnumerator() | %%{ 'N '+$_.Value+' '+$_.Key }; $idx=@(); for($i=0;$i -lt $a.Count;$i++){ if($a[$i].StartsWith('reject-')){ $idx+=$i } }; if($idx.Count){ $lo=[Math]::Max(0,$idx[0]-14); $hi=[Math]::Min($a.Count-1,$idx[-1]+6); $a[$lo..$hi] }; '---- LAST 6'; $a | select -Last 6"
echo APPS X4 DONE
