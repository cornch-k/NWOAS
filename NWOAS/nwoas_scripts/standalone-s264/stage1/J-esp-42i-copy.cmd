@echo off
echo NWOAS ESP-42I COPY BEGIN: C:\NWOAS\drop\esp-42i-a5 -> ESP \m1n1
set "T=C:\NWOAS\drop\esp-42i-a5"
mountvol S: /S
if errorlevel 1 (echo NWOAS ESP MOUNT FAIL & exit /b 1)
if not exist S:\m1n1 mkdir S:\m1n1
if not exist "%T%\before" mkdir "%T%\before"
if exist "S:\m1n1\nwoas-payload.bin" copy /Y "S:\m1n1\nwoas-payload.bin" "%T%\before\nwoas-payload.bin" >nul
copy /Y "%T%\nwoas-payload.bin" "S:\m1n1\nwoas-payload.bin" >nul
if errorlevel 1 (echo NWOAS ESP COPY FAIL nwoas-payload.bin & mountvol S: /D & exit /b 1)
if exist "S:\m1n1\nwoas-s264i.bin" copy /Y "S:\m1n1\nwoas-s264i.bin" "%T%\before\nwoas-s264i.bin" >nul
copy /Y "%T%\nwoas-s264i.bin" "S:\m1n1\nwoas-s264i.bin" >nul
if errorlevel 1 (echo NWOAS ESP COPY FAIL nwoas-s264i.bin & mountvol S: /D & exit /b 1)
"%SystemRoot%\System32\WindowsPowerShell\v1.0\powershell.exe" -NoProfile -NonInteractive -Command "$n=@('nwoas-payload.bin','nwoas-s264i.bin'); $h=@('8b0730fd6787306f4ada28bf858c5c60c846fe47b4777ccc05d318b5a84da158','b783b321afde77d219b1af2ce9f84810d2eb45418fc196c48e2433f9dcd58efa'); $bad=0; for($i=0;$i -lt $n.Count;$i++){ $f='S:\m1n1\'+$n[$i]; $g=(Get-FileHash -LiteralPath $f -Algorithm SHA256).Hash.ToLower(); if($g -eq $h[$i]){ 'NWOAS ESP READBACK MATCH '+$n[$i]+' '+$g } else { 'NWOAS ESP READBACK MISMATCH '+$n[$i]+' '+$g; $bad=1 } }; exit $bad" 2>&1
set RB=%errorlevel%
dir S:\m1n1
mountvol S: /D
if not "%RB%"=="0" (echo NWOAS ESP-42I COPY FAIL readback & exit /b 1)
echo NWOAS ESP-42I COPY COMPLETE
exit /b 0
