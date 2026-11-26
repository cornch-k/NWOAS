@echo off
echo S243 DELIVER BEGIN 9 file(s) to C:\NWOAS\drop\agx-j274-2784
set "T=C:\NWOAS\drop\agx-j274-2784"
"%SystemRoot%\System32\WindowsPowerShell\v1.0\powershell.exe" -NoProfile -NonInteractive -Command "$ErrorActionPreference='Stop'; $p=$env:T; while($p){ if(Test-Path -LiteralPath $p){ $x=Get-Item -LiteralPath $p -Force; if(-not $x.PSIsContainer -or ($x.Attributes -band [IO.FileAttributes]::ReparsePoint)){ throw ('unsafe path component '+$p) } }; $p=Split-Path -Parent $p }; New-Item -ItemType Directory -Force -Path $env:T | Out-Null; 'S243 DIR READY '+$env:T" 2>&1
if errorlevel 1 (echo S243 DELIVER FAIL dir & exit /b 1)
"%~d0\NWGET243.EXE" 0 ce1717504e5015dbd2bdea1561f651a3c2400de6e71b1738e42b1641aea5d4eb "%T%\AppleAgxRenderAdmission.sys" 2>&1
if errorlevel 1 (echo S243 DELIVER FAIL index 0 & exit /b 1)
"%~d0\NWGET243.EXE" 1 4a1b31fc243fb403fbe986b89c324ea3dd07cc0674b911b5712906344ce083fc "%T%\AppleAgxRenderAdmissionUmd.dll" 2>&1
if errorlevel 1 (echo S243 DELIVER FAIL index 1 & exit /b 1)
"%~d0\NWGET243.EXE" 2 6256ddd6490607cfdc443dcee317c52b938f607e1dcbcb1edd76b65b1aaf7bfe "%T%\AppleAgxRenderAdmissionUmdArm64.dll" 2>&1
if errorlevel 1 (echo S243 DELIVER FAIL index 2 & exit /b 1)
"%~d0\NWGET243.EXE" 3 5a77857fff74b14ff80fbc50238012f32884b2336c32151f3653ebd48b04b731 "%T%\AppleAgxRenderAdmissionUmdX64.dll" 2>&1
if errorlevel 1 (echo S243 DELIVER FAIL index 3 & exit /b 1)
"%~d0\NWGET243.EXE" 4 9113297b0dc6040d4655578d46799f73a6c81898f58a0a9ea978b4c93d772e46 "%T%\AppleAgxRenderAdmissionUmd32.dll" 2>&1
if errorlevel 1 (echo S243 DELIVER FAIL index 4 & exit /b 1)
"%~d0\NWGET243.EXE" 5 152589c2fa111fee8ef75bb57d6d29dd594df7b6ba768d176232d03672fe5e95 "%T%\AppleAgxRenderAdmission.arm64xwow.inf" 2>&1
if errorlevel 1 (echo S243 DELIVER FAIL index 5 & exit /b 1)
"%~d0\NWGET243.EXE" 6 0d0c715d87abe693ab71e212da3a7ff49fdff62227ad5a21807927b1944e069d "%T%\appleagxrenderadmission.cat" 2>&1
if errorlevel 1 (echo S243 DELIVER FAIL index 6 & exit /b 1)
"%~d0\NWGET243.EXE" 7 39c7f801b46256699b45f5f3f349ce967b4db08d812950a4408d043fd9717da9 "%T%\AppleAgxOpenGL64.dll" 2>&1
if errorlevel 1 (echo S243 DELIVER FAIL index 7 & exit /b 1)
"%~d0\NWGET243.EXE" 8 cdcaba6330249d6ad4f155a09e8fc4f079d30d873cb773e86289f3636e04468d "%T%\nwd3d11_copy-arm64.exe" 2>&1
if errorlevel 1 (echo S243 DELIVER FAIL index 8 & exit /b 1)
"%SystemRoot%\System32\WindowsPowerShell\v1.0\powershell.exe" -NoProfile -NonInteractive -Command "$n=@('AppleAgxRenderAdmission.sys','AppleAgxRenderAdmissionUmd.dll','AppleAgxRenderAdmissionUmdArm64.dll','AppleAgxRenderAdmissionUmdX64.dll','AppleAgxRenderAdmissionUmd32.dll','AppleAgxRenderAdmission.arm64xwow.inf','appleagxrenderadmission.cat','AppleAgxOpenGL64.dll','nwd3d11_copy-arm64.exe'); $h=@('ce1717504e5015dbd2bdea1561f651a3c2400de6e71b1738e42b1641aea5d4eb','4a1b31fc243fb403fbe986b89c324ea3dd07cc0674b911b5712906344ce083fc','6256ddd6490607cfdc443dcee317c52b938f607e1dcbcb1edd76b65b1aaf7bfe','5a77857fff74b14ff80fbc50238012f32884b2336c32151f3653ebd48b04b731','9113297b0dc6040d4655578d46799f73a6c81898f58a0a9ea978b4c93d772e46','152589c2fa111fee8ef75bb57d6d29dd594df7b6ba768d176232d03672fe5e95','0d0c715d87abe693ab71e212da3a7ff49fdff62227ad5a21807927b1944e069d','39c7f801b46256699b45f5f3f349ce967b4db08d812950a4408d043fd9717da9','cdcaba6330249d6ad4f155a09e8fc4f079d30d873cb773e86289f3636e04468d'); $bad=0; for($i=0;$i -lt $n.Count;$i++){ $f=Join-Path $env:T $n[$i]; $g=(Get-FileHash -LiteralPath $f -Algorithm SHA256).Hash.ToLower(); $l=(Get-Item -LiteralPath $f).Length; if($g -eq $h[$i]){ 'S243 READBACK MATCH '+$n[$i]+' '+$l+' '+$g } else { 'S243 READBACK MISMATCH '+$n[$i]+' '+$l+' '+$g; $bad=1 } }; exit $bad" 2>&1
if errorlevel 1 (echo S243 DELIVER FAIL readback & exit /b 1)
echo S243 DELIVER COMPLETE
exit /b 0
