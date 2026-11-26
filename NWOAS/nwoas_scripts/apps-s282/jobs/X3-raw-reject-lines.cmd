@echo off
echo APPS X3 raw reject lines (untruncated) of the B16 and B18 traces, findstr only
echo ---- B16
findstr /b /c:"reject-" C:\NWOAS\apps\p50\b16-trace.log
echo ---- B18 (first 12)
findstr /b /c:"reject-" C:\NWOAS\apps\p50\b18-trace.log | powershell -NoProfile -Command "$n=0; foreach($l in $input){ $n++; if($n -le 12){ $l } }; 'B18 REJECTLINES '+$n"
echo APPS X3 DONE
