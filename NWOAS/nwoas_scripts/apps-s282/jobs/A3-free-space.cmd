@echo off
echo APPS A3 FREE SPACE: delete the five install-image copies (*.swm, 2026-11-15) only, hibernate off; small records stay
for %%F in (C:\NWT\T1.swm C:\NWT\T2.swm C:\NWT\T3.swm C:\S231RC\install.swm C:\S231RC\install2.swm) do if exist %%F (del /f /q %%F && echo DELETED %%F)
powercfg /h off
echo POWERCFG_RC %errorlevel%
dir /b C:\NWT C:\S231RC
fsutil volume diskfree C:
echo APPS A3 DONE
