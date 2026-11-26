@echo off
echo APPS G5 read p50 p1 results
findstr /c:"result=" /c:"isolate test=" /c:"ok=0" /c:"exception" /c:"watchdog" /c:"summary" /c:"layered" /c:"recover" /c:"blenderinit" C:\NWOAS\apps\p50\p1.txt
echo ---- REJECTS
findstr /b /c:"reject-" C:\NWOAS\apps\p50\p1-trace.log
echo APPS G5 DONE
