@echo off
echo APPS G7 read p53 p1 results
findstr /c:"result=" /c:"ok=0" /c:"exception" /c:"watchdog" /c:"summary isolate" /c:"NWGL layered" /c:"NWGL shadowatlas" /c:"skip" /c:"NWGL poolramp" C:\NWOAS\apps\p53\p1.txt
echo ---- REJECTS
findstr /b /c:"reject-" C:\NWOAS\apps\p53\p1-trace.log
echo APPS G7 DONE
