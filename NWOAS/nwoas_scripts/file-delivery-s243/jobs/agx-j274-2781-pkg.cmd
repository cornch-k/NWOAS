@echo off
echo S243 DELIVER BEGIN 9 file(s) to C:\NWOAS\drop\agx-j274-2781
set "T=C:\NWOAS\drop\agx-j274-2781"
"%SystemRoot%\System32\WindowsPowerShell\v1.0\powershell.exe" -NoProfile -NonInteractive -Command "$ErrorActionPreference='Stop'; $p=$env:T; while($p){ if(Test-Path -LiteralPath $p){ $x=Get-Item -LiteralPath $p -Force; if(-not $x.PSIsContainer -or ($x.Attributes -band [IO.FileAttributes]::ReparsePoint)){ throw ('unsafe path component '+$p) } }; $p=Split-Path -Parent $p }; New-Item -ItemType Directory -Force -Path $env:T | Out-Null; 'S243 DIR READY '+$env:T" 2>&1
if errorlevel 1 (echo S243 DELIVER FAIL dir & exit /b 1)
"%~d0\NWGET243.EXE" 0 861b78f0c48f8ad677bb38b582eb579b42f5dec2f870a89847c115635911815e "%T%\AppleAgxRenderAdmission.sys" 2>&1
if errorlevel 1 (echo S243 DELIVER FAIL index 0 & exit /b 1)
"%~d0\NWGET243.EXE" 1 6edfe696ec44801f7085d85a23e048b1191492d605dce043bef3a2192d3ae2b4 "%T%\AppleAgxRenderAdmissionUmd.dll" 2>&1
if errorlevel 1 (echo S243 DELIVER FAIL index 1 & exit /b 1)
"%~d0\NWGET243.EXE" 2 e43c984646e3c914baeb633706a7d434d4ccedbc4426f423cfacf0f3a2907769 "%T%\AppleAgxRenderAdmissionUmdArm64.dll" 2>&1
if errorlevel 1 (echo S243 DELIVER FAIL index 2 & exit /b 1)
"%~d0\NWGET243.EXE" 3 7b9f0a4c5a7cd985006fdfd040c7c0fae9e3eaaa67c889f07273bb6a1a95c80d "%T%\AppleAgxRenderAdmissionUmdX64.dll" 2>&1
if errorlevel 1 (echo S243 DELIVER FAIL index 3 & exit /b 1)
"%~d0\NWGET243.EXE" 4 3c70eabbd6299b4bbd9c89b74f74d9ad55db870665a21b9fbfe014a9e0927b37 "%T%\AppleAgxRenderAdmissionUmd32.dll" 2>&1
if errorlevel 1 (echo S243 DELIVER FAIL index 4 & exit /b 1)
"%~d0\NWGET243.EXE" 5 289d0b45775972bba9a3a33bff6a1cb4e38cfce816bba8bbcb1f366357fd6e1f "%T%\AppleAgxRenderAdmission.arm64xwow.inf" 2>&1
if errorlevel 1 (echo S243 DELIVER FAIL index 5 & exit /b 1)
"%~d0\NWGET243.EXE" 6 55344c1ab4d4ff9763b3ff142ae96d3a573f83cf9f92d25f694696365b0bc976 "%T%\appleagxrenderadmission.cat" 2>&1
if errorlevel 1 (echo S243 DELIVER FAIL index 6 & exit /b 1)
"%~d0\NWGET243.EXE" 7 8c087a52d6ebc9be97445a854fafe0fc862848d6f66fb979c241efb5609f1573 "%T%\AppleAgxOpenGL64.dll" 2>&1
if errorlevel 1 (echo S243 DELIVER FAIL index 7 & exit /b 1)
"%~d0\NWGET243.EXE" 8 e970d9386cd249767a8aaa3e4f05ed3e945d06daf03be8dfea77a43f969e326b "%T%\nwgl_smoke.exe" 2>&1
if errorlevel 1 (echo S243 DELIVER FAIL index 8 & exit /b 1)
"%SystemRoot%\System32\WindowsPowerShell\v1.0\powershell.exe" -NoProfile -NonInteractive -Command "$n=@('AppleAgxRenderAdmission.sys','AppleAgxRenderAdmissionUmd.dll','AppleAgxRenderAdmissionUmdArm64.dll','AppleAgxRenderAdmissionUmdX64.dll','AppleAgxRenderAdmissionUmd32.dll','AppleAgxRenderAdmission.arm64xwow.inf','appleagxrenderadmission.cat','AppleAgxOpenGL64.dll','nwgl_smoke.exe'); $h=@('861b78f0c48f8ad677bb38b582eb579b42f5dec2f870a89847c115635911815e','6edfe696ec44801f7085d85a23e048b1191492d605dce043bef3a2192d3ae2b4','e43c984646e3c914baeb633706a7d434d4ccedbc4426f423cfacf0f3a2907769','7b9f0a4c5a7cd985006fdfd040c7c0fae9e3eaaa67c889f07273bb6a1a95c80d','3c70eabbd6299b4bbd9c89b74f74d9ad55db870665a21b9fbfe014a9e0927b37','289d0b45775972bba9a3a33bff6a1cb4e38cfce816bba8bbcb1f366357fd6e1f','55344c1ab4d4ff9763b3ff142ae96d3a573f83cf9f92d25f694696365b0bc976','8c087a52d6ebc9be97445a854fafe0fc862848d6f66fb979c241efb5609f1573','e970d9386cd249767a8aaa3e4f05ed3e945d06daf03be8dfea77a43f969e326b'); $bad=0; for($i=0;$i -lt $n.Count;$i++){ $f=Join-Path $env:T $n[$i]; $g=(Get-FileHash -LiteralPath $f -Algorithm SHA256).Hash.ToLower(); $l=(Get-Item -LiteralPath $f).Length; if($g -eq $h[$i]){ 'S243 READBACK MATCH '+$n[$i]+' '+$l+' '+$g } else { 'S243 READBACK MISMATCH '+$n[$i]+' '+$l+' '+$g; $bad=1 } }; exit $bad" 2>&1
if errorlevel 1 (echo S243 DELIVER FAIL readback & exit /b 1)
echo S243 DELIVER COMPLETE
exit /b 0
