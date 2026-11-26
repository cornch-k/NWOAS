@echo off
echo S243 DELIVER BEGIN 9 file(s) to C:\NWOAS\drop\agx-j274-2782
set "T=C:\NWOAS\drop\agx-j274-2782"
"%SystemRoot%\System32\WindowsPowerShell\v1.0\powershell.exe" -NoProfile -NonInteractive -Command "$ErrorActionPreference='Stop'; $p=$env:T; while($p){ if(Test-Path -LiteralPath $p){ $x=Get-Item -LiteralPath $p -Force; if(-not $x.PSIsContainer -or ($x.Attributes -band [IO.FileAttributes]::ReparsePoint)){ throw ('unsafe path component '+$p) } }; $p=Split-Path -Parent $p }; New-Item -ItemType Directory -Force -Path $env:T | Out-Null; 'S243 DIR READY '+$env:T" 2>&1
if errorlevel 1 (echo S243 DELIVER FAIL dir & exit /b 1)
"%~d0\NWGET243.EXE" 0 fbb785ca449becf5ed1a19fe0bc9974162acdca7c98a82e04d82b51c5dd5efe4 "%T%\AppleAgxRenderAdmission.sys" 2>&1
if errorlevel 1 (echo S243 DELIVER FAIL index 0 & exit /b 1)
"%~d0\NWGET243.EXE" 1 e21955a4a85274bd735fa681d0fd124072a8a2c5c9f8ab60fe893e07ffafc183 "%T%\AppleAgxRenderAdmissionUmd.dll" 2>&1
if errorlevel 1 (echo S243 DELIVER FAIL index 1 & exit /b 1)
"%~d0\NWGET243.EXE" 2 f687bbe0ce78c7f8c62176e11d001999f492ec908db9cd9ca50e225a991ccd89 "%T%\AppleAgxRenderAdmissionUmdArm64.dll" 2>&1
if errorlevel 1 (echo S243 DELIVER FAIL index 2 & exit /b 1)
"%~d0\NWGET243.EXE" 3 9d774a3e91ed469298eb64eb0adf3f23b92ab956889670cb3c8979036cd6c5df "%T%\AppleAgxRenderAdmissionUmdX64.dll" 2>&1
if errorlevel 1 (echo S243 DELIVER FAIL index 3 & exit /b 1)
"%~d0\NWGET243.EXE" 4 27468028816d3ced00490b05d557e9e6959e8f458162aac56bc13c6d2f3c141a "%T%\AppleAgxRenderAdmissionUmd32.dll" 2>&1
if errorlevel 1 (echo S243 DELIVER FAIL index 4 & exit /b 1)
"%~d0\NWGET243.EXE" 5 440673b004001b1b90cea95a82134d68f6b35a586861bf18050d6c8a19c36071 "%T%\AppleAgxRenderAdmission.arm64xwow.inf" 2>&1
if errorlevel 1 (echo S243 DELIVER FAIL index 5 & exit /b 1)
"%~d0\NWGET243.EXE" 6 268098c03562d602cd7f9f1946841ab1773ebc288e8904d5fa18617cad1bd671 "%T%\appleagxrenderadmission.cat" 2>&1
if errorlevel 1 (echo S243 DELIVER FAIL index 6 & exit /b 1)
"%~d0\NWGET243.EXE" 7 fc5685a0d6b278638626b94d62957fb39636ce663c53153d0f0415d3dbb234f1 "%T%\AppleAgxOpenGL64.dll" 2>&1
if errorlevel 1 (echo S243 DELIVER FAIL index 7 & exit /b 1)
"%~d0\NWGET243.EXE" 8 551293c317e713a545709aa45b3db8167cf16da2f8706c976a910e8c2c363e70 "%T%\nwgl_probe.exe" 2>&1
if errorlevel 1 (echo S243 DELIVER FAIL index 8 & exit /b 1)
"%SystemRoot%\System32\WindowsPowerShell\v1.0\powershell.exe" -NoProfile -NonInteractive -Command "$n=@('AppleAgxRenderAdmission.sys','AppleAgxRenderAdmissionUmd.dll','AppleAgxRenderAdmissionUmdArm64.dll','AppleAgxRenderAdmissionUmdX64.dll','AppleAgxRenderAdmissionUmd32.dll','AppleAgxRenderAdmission.arm64xwow.inf','appleagxrenderadmission.cat','AppleAgxOpenGL64.dll','nwgl_probe.exe'); $h=@('fbb785ca449becf5ed1a19fe0bc9974162acdca7c98a82e04d82b51c5dd5efe4','e21955a4a85274bd735fa681d0fd124072a8a2c5c9f8ab60fe893e07ffafc183','f687bbe0ce78c7f8c62176e11d001999f492ec908db9cd9ca50e225a991ccd89','9d774a3e91ed469298eb64eb0adf3f23b92ab956889670cb3c8979036cd6c5df','27468028816d3ced00490b05d557e9e6959e8f458162aac56bc13c6d2f3c141a','440673b004001b1b90cea95a82134d68f6b35a586861bf18050d6c8a19c36071','268098c03562d602cd7f9f1946841ab1773ebc288e8904d5fa18617cad1bd671','fc5685a0d6b278638626b94d62957fb39636ce663c53153d0f0415d3dbb234f1','551293c317e713a545709aa45b3db8167cf16da2f8706c976a910e8c2c363e70'); $bad=0; for($i=0;$i -lt $n.Count;$i++){ $f=Join-Path $env:T $n[$i]; $g=(Get-FileHash -LiteralPath $f -Algorithm SHA256).Hash.ToLower(); $l=(Get-Item -LiteralPath $f).Length; if($g -eq $h[$i]){ 'S243 READBACK MATCH '+$n[$i]+' '+$l+' '+$g } else { 'S243 READBACK MISMATCH '+$n[$i]+' '+$l+' '+$g; $bad=1 } }; exit $bad" 2>&1
if errorlevel 1 (echo S243 DELIVER FAIL readback & exit /b 1)
echo S243 DELIVER COMPLETE
exit /b 0
