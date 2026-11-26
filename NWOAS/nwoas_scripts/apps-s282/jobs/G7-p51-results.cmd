@echo off
echo APPS G7 read p51 p1 results
findstr /c:"result=" /c:"ok=0" /c:"exception" /c:"watchdog" /c:"summary isolate" /c:"NWGL layered" /c:"NWGL shadowatlas" /c:"skip" C:\NWOAS\apps\p51\p1.txt
echo ---- REJECTS
findstr /b /c:"reject-" C:\NWOAS\apps\p51\p1-trace.log
echo APPS G7 DONE
