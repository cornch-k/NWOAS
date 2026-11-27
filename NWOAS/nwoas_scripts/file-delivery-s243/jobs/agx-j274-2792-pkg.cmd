@echo off
echo S243 DELIVER BEGIN 9 file(s) to C:\NWOAS\drop\agx-j274-2792
set "T=C:\NWOAS\drop\agx-j274-2792"
"%SystemRoot%\System32\WindowsPowerShell\v1.0\powershell.exe" -NoProfile -NonInteractive -Command "$ErrorActionPreference='Stop'; $p=$env:T; while($p){ if(Test-Path -LiteralPath $p){ $x=Get-Item -LiteralPath $p -Force; if(-not $x.PSIsContainer -or ($x.Attributes -band [IO.FileAttributes]::ReparsePoint)){ throw ('unsafe path component '+$p) } }; $p=Split-Path -Parent $p }; New-Item -ItemType Directory -Force -Path $env:T | Out-Null; 'S243 DIR READY '+$env:T" 2>&1
if errorlevel 1 (echo S243 DELIVER FAIL dir & exit /b 1)
"%~d0\NWGET243.EXE" 0 e68ca3ac8294020c949f2d8dcd93e82e5424e003b9d45981759d672e99fb96fe "%T%\AppleAgxRenderAdmission.sys" 2>&1
if errorlevel 1 (echo S243 DELIVER FAIL index 0 & exit /b 1)
"%~d0\NWGET243.EXE" 1 7ef0424aab5832a090975658c4b67ee72cc04f820494ac2d2d3a6aa17d0d03e9 "%T%\AppleAgxRenderAdmissionUmd.dll" 2>&1
if errorlevel 1 (echo S243 DELIVER FAIL index 1 & exit /b 1)
"%~d0\NWGET243.EXE" 2 510f051fd6d0764ee08daec8020d67fa5480c79fa04f561c0d3afc662d19536e "%T%\AppleAgxRenderAdmissionUmdArm64.dll" 2>&1
if errorlevel 1 (echo S243 DELIVER FAIL index 2 & exit /b 1)
"%~d0\NWGET243.EXE" 3 64caf96f294df16b912a022e855a57638dd6fac49a9fda2ab75b3d33be664195 "%T%\AppleAgxRenderAdmissionUmdX64.dll" 2>&1
if errorlevel 1 (echo S243 DELIVER FAIL index 3 & exit /b 1)
"%~d0\NWGET243.EXE" 4 878f08be28aa675f61dd03e63a9568a26ce3ea3ccb21aaf0ef4327186569cf8b "%T%\AppleAgxRenderAdmissionUmd32.dll" 2>&1
if errorlevel 1 (echo S243 DELIVER FAIL index 4 & exit /b 1)
"%~d0\NWGET243.EXE" 5 8cfbcd9384990d3522347f644d2ae295691532978865d5ab3faba2cb85916c9c "%T%\AppleAgxRenderAdmission.arm64xwow.inf" 2>&1
if errorlevel 1 (echo S243 DELIVER FAIL index 5 & exit /b 1)
"%~d0\NWGET243.EXE" 6 9efd2e34a047768af2bd56fd726842fc4f7ebecfc8c2a2e71e958e3adcff88ce "%T%\appleagxrenderadmission.cat" 2>&1
if errorlevel 1 (echo S243 DELIVER FAIL index 6 & exit /b 1)
"%~d0\NWGET243.EXE" 7 d238a2d80eabacf5d0e896a552de9d80e7d0a8fedfbe3e9ccb4ef783a406af13 "%T%\AppleAgxOpenGL64.dll" 2>&1
if errorlevel 1 (echo S243 DELIVER FAIL index 7 & exit /b 1)
"%~d0\NWGET243.EXE" 8 f2f60149bec74e5d3fbea250f9dc4fcad3789820879755907598af5aef1b79e6 "%T%\nwd3d12_godotinit-arm64.exe" 2>&1
if errorlevel 1 (echo S243 DELIVER FAIL index 8 & exit /b 1)
"%SystemRoot%\System32\WindowsPowerShell\v1.0\powershell.exe" -NoProfile -NonInteractive -Command "$n=@('AppleAgxRenderAdmission.sys','AppleAgxRenderAdmissionUmd.dll','AppleAgxRenderAdmissionUmdArm64.dll','AppleAgxRenderAdmissionUmdX64.dll','AppleAgxRenderAdmissionUmd32.dll','AppleAgxRenderAdmission.arm64xwow.inf','appleagxrenderadmission.cat','AppleAgxOpenGL64.dll','nwd3d12_godotinit-arm64.exe'); $h=@('e68ca3ac8294020c949f2d8dcd93e82e5424e003b9d45981759d672e99fb96fe','7ef0424aab5832a090975658c4b67ee72cc04f820494ac2d2d3a6aa17d0d03e9','510f051fd6d0764ee08daec8020d67fa5480c79fa04f561c0d3afc662d19536e','64caf96f294df16b912a022e855a57638dd6fac49a9fda2ab75b3d33be664195','878f08be28aa675f61dd03e63a9568a26ce3ea3ccb21aaf0ef4327186569cf8b','8cfbcd9384990d3522347f644d2ae295691532978865d5ab3faba2cb85916c9c','9efd2e34a047768af2bd56fd726842fc4f7ebecfc8c2a2e71e958e3adcff88ce','d238a2d80eabacf5d0e896a552de9d80e7d0a8fedfbe3e9ccb4ef783a406af13','f2f60149bec74e5d3fbea250f9dc4fcad3789820879755907598af5aef1b79e6'); $bad=0; for($i=0;$i -lt $n.Count;$i++){ $f=Join-Path $env:T $n[$i]; $g=(Get-FileHash -LiteralPath $f -Algorithm SHA256).Hash.ToLower(); $l=(Get-Item -LiteralPath $f).Length; if($g -eq $h[$i]){ 'S243 READBACK MATCH '+$n[$i]+' '+$l+' '+$g } else { 'S243 READBACK MISMATCH '+$n[$i]+' '+$l+' '+$g; $bad=1 } }; exit $bad" 2>&1
if errorlevel 1 (echo S243 DELIVER FAIL readback & exit /b 1)
echo S243 DELIVER COMPLETE
exit /b 0
