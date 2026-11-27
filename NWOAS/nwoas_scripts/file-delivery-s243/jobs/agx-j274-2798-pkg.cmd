@echo off
echo S243 DELIVER BEGIN 9 file(s) to C:\NWOAS\drop\agx-j274-2798
set "T=C:\NWOAS\drop\agx-j274-2798"
"%SystemRoot%\System32\WindowsPowerShell\v1.0\powershell.exe" -NoProfile -NonInteractive -Command "$ErrorActionPreference='Stop'; $p=$env:T; while($p){ if(Test-Path -LiteralPath $p){ $x=Get-Item -LiteralPath $p -Force; if(-not $x.PSIsContainer -or ($x.Attributes -band [IO.FileAttributes]::ReparsePoint)){ throw ('unsafe path component '+$p) } }; $p=Split-Path -Parent $p }; New-Item -ItemType Directory -Force -Path $env:T | Out-Null; 'S243 DIR READY '+$env:T" 2>&1
if errorlevel 1 (echo S243 DELIVER FAIL dir & exit /b 1)
"%~d0\NWGET243.EXE" 0 c2a679f42eb4d26aef2c2c00ea606304a8a3e81a5ceeaae87904b09417b8e99e "%T%\AppleAgxRenderAdmission.sys" 2>&1
if errorlevel 1 (echo S243 DELIVER FAIL index 0 & exit /b 1)
"%~d0\NWGET243.EXE" 1 28a698b94d141e1635c7915966f1098b11942a2380ab86d7147dab4c42d28035 "%T%\AppleAgxRenderAdmissionUmd.dll" 2>&1
if errorlevel 1 (echo S243 DELIVER FAIL index 1 & exit /b 1)
"%~d0\NWGET243.EXE" 2 2043a2dc89e2511db36b472254b9f8bbfae0dc712c748e25f0c7931aca1a0e53 "%T%\AppleAgxRenderAdmissionUmdArm64.dll" 2>&1
if errorlevel 1 (echo S243 DELIVER FAIL index 2 & exit /b 1)
"%~d0\NWGET243.EXE" 3 217cf2b65d6f5d4ceb1faad0dac4116462115118c65da1578446183dc8055f80 "%T%\AppleAgxRenderAdmissionUmdX64.dll" 2>&1
if errorlevel 1 (echo S243 DELIVER FAIL index 3 & exit /b 1)
"%~d0\NWGET243.EXE" 4 f4d10f368776ecc019deacdd4d516e11e26786f00302ee10326adb6d098e9bd3 "%T%\AppleAgxRenderAdmissionUmd32.dll" 2>&1
if errorlevel 1 (echo S243 DELIVER FAIL index 4 & exit /b 1)
"%~d0\NWGET243.EXE" 5 ea458b4eaa038d9023709cee8e451afb5aa1246c05f79dadeed8bce3bc9c1d4a "%T%\AppleAgxRenderAdmission.arm64xwow.inf" 2>&1
if errorlevel 1 (echo S243 DELIVER FAIL index 5 & exit /b 1)
"%~d0\NWGET243.EXE" 6 461bb7f6760496d3cba7af72de89578a766610d1032ba6546f76822c1e4dede0 "%T%\appleagxrenderadmission.cat" 2>&1
if errorlevel 1 (echo S243 DELIVER FAIL index 6 & exit /b 1)
"%~d0\NWGET243.EXE" 7 f724742d9d99561e8d66faf8e46d68a86eab98aed28d6845d9c3261814122f61 "%T%\AppleAgxOpenGL64.dll" 2>&1
if errorlevel 1 (echo S243 DELIVER FAIL index 7 & exit /b 1)
"%~d0\NWGET243.EXE" 8 0b3c99e3d828e27d5c321a4b7b7c9d8cbe7e55ae9ca324ee5dd680035725a1bf "%T%\nwd3d12_godotinit-arm64.exe" 2>&1
if errorlevel 1 (echo S243 DELIVER FAIL index 8 & exit /b 1)
"%SystemRoot%\System32\WindowsPowerShell\v1.0\powershell.exe" -NoProfile -NonInteractive -Command "$n=@('AppleAgxRenderAdmission.sys','AppleAgxRenderAdmissionUmd.dll','AppleAgxRenderAdmissionUmdArm64.dll','AppleAgxRenderAdmissionUmdX64.dll','AppleAgxRenderAdmissionUmd32.dll','AppleAgxRenderAdmission.arm64xwow.inf','appleagxrenderadmission.cat','AppleAgxOpenGL64.dll','nwd3d12_godotinit-arm64.exe'); $h=@('c2a679f42eb4d26aef2c2c00ea606304a8a3e81a5ceeaae87904b09417b8e99e','28a698b94d141e1635c7915966f1098b11942a2380ab86d7147dab4c42d28035','2043a2dc89e2511db36b472254b9f8bbfae0dc712c748e25f0c7931aca1a0e53','217cf2b65d6f5d4ceb1faad0dac4116462115118c65da1578446183dc8055f80','f4d10f368776ecc019deacdd4d516e11e26786f00302ee10326adb6d098e9bd3','ea458b4eaa038d9023709cee8e451afb5aa1246c05f79dadeed8bce3bc9c1d4a','461bb7f6760496d3cba7af72de89578a766610d1032ba6546f76822c1e4dede0','f724742d9d99561e8d66faf8e46d68a86eab98aed28d6845d9c3261814122f61','0b3c99e3d828e27d5c321a4b7b7c9d8cbe7e55ae9ca324ee5dd680035725a1bf'); $bad=0; for($i=0;$i -lt $n.Count;$i++){ $f=Join-Path $env:T $n[$i]; $g=(Get-FileHash -LiteralPath $f -Algorithm SHA256).Hash.ToLower(); $l=(Get-Item -LiteralPath $f).Length; if($g -eq $h[$i]){ 'S243 READBACK MATCH '+$n[$i]+' '+$l+' '+$g } else { 'S243 READBACK MISMATCH '+$n[$i]+' '+$l+' '+$g; $bad=1 } }; exit $bad" 2>&1
if errorlevel 1 (echo S243 DELIVER FAIL readback & exit /b 1)
echo S243 DELIVER COMPLETE
exit /b 0
