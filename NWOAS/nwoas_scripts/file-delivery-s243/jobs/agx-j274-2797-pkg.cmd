@echo off
echo S243 DELIVER BEGIN 9 file(s) to C:\NWOAS\drop\agx-j274-2797
set "T=C:\NWOAS\drop\agx-j274-2797"
"%SystemRoot%\System32\WindowsPowerShell\v1.0\powershell.exe" -NoProfile -NonInteractive -Command "$ErrorActionPreference='Stop'; $p=$env:T; while($p){ if(Test-Path -LiteralPath $p){ $x=Get-Item -LiteralPath $p -Force; if(-not $x.PSIsContainer -or ($x.Attributes -band [IO.FileAttributes]::ReparsePoint)){ throw ('unsafe path component '+$p) } }; $p=Split-Path -Parent $p }; New-Item -ItemType Directory -Force -Path $env:T | Out-Null; 'S243 DIR READY '+$env:T" 2>&1
if errorlevel 1 (echo S243 DELIVER FAIL dir & exit /b 1)
"%~d0\NWGET243.EXE" 0 1e9e34f68f4967c7af3111d0e04006230141fd0252a66869d4429d4ee5d1a098 "%T%\AppleAgxRenderAdmission.sys" 2>&1
if errorlevel 1 (echo S243 DELIVER FAIL index 0 & exit /b 1)
"%~d0\NWGET243.EXE" 1 764d2ddd8a9bd72e105646032dba9614b39fd8e0c5bdc39d93ed83e7fcf1cf4f "%T%\AppleAgxRenderAdmissionUmd.dll" 2>&1
if errorlevel 1 (echo S243 DELIVER FAIL index 1 & exit /b 1)
"%~d0\NWGET243.EXE" 2 9f5c4f66bfa6bde11cbc3f2ecc2e60221402e392eb236271a855f38ee5783d89 "%T%\AppleAgxRenderAdmissionUmdArm64.dll" 2>&1
if errorlevel 1 (echo S243 DELIVER FAIL index 2 & exit /b 1)
"%~d0\NWGET243.EXE" 3 ec8f41a8364373760cfd58fc2bdc318b8e8a3ace99c2a7a35e2f253506867367 "%T%\AppleAgxRenderAdmissionUmdX64.dll" 2>&1
if errorlevel 1 (echo S243 DELIVER FAIL index 3 & exit /b 1)
"%~d0\NWGET243.EXE" 4 6cc53acc8276ac3f6eaa1b56036f03d4898ac963d7aa9216771b2e74dcdd771a "%T%\AppleAgxRenderAdmissionUmd32.dll" 2>&1
if errorlevel 1 (echo S243 DELIVER FAIL index 4 & exit /b 1)
"%~d0\NWGET243.EXE" 5 079db028572ad1502a861eeeb93c16ca2cec2c11ef002f4dafbec2ebb7365bad "%T%\AppleAgxRenderAdmission.arm64xwow.inf" 2>&1
if errorlevel 1 (echo S243 DELIVER FAIL index 5 & exit /b 1)
"%~d0\NWGET243.EXE" 6 8addf2f04f46d21940c467afe9bdef8c9a02c6c0e6a6a2dec887c07efbbfa850 "%T%\appleagxrenderadmission.cat" 2>&1
if errorlevel 1 (echo S243 DELIVER FAIL index 6 & exit /b 1)
"%~d0\NWGET243.EXE" 7 f18f5f0ce44b5114e3261aa59fb387491b5d3c1af6bcc4514273e3250b88a539 "%T%\AppleAgxOpenGL64.dll" 2>&1
if errorlevel 1 (echo S243 DELIVER FAIL index 7 & exit /b 1)
"%~d0\NWGET243.EXE" 8 f83a689405c9c75dfdd12d568148808db2564cca8087481e9bf7457d5675fd35 "%T%\nwd3d12_godotinit-arm64.exe" 2>&1
if errorlevel 1 (echo S243 DELIVER FAIL index 8 & exit /b 1)
"%SystemRoot%\System32\WindowsPowerShell\v1.0\powershell.exe" -NoProfile -NonInteractive -Command "$n=@('AppleAgxRenderAdmission.sys','AppleAgxRenderAdmissionUmd.dll','AppleAgxRenderAdmissionUmdArm64.dll','AppleAgxRenderAdmissionUmdX64.dll','AppleAgxRenderAdmissionUmd32.dll','AppleAgxRenderAdmission.arm64xwow.inf','appleagxrenderadmission.cat','AppleAgxOpenGL64.dll','nwd3d12_godotinit-arm64.exe'); $h=@('1e9e34f68f4967c7af3111d0e04006230141fd0252a66869d4429d4ee5d1a098','764d2ddd8a9bd72e105646032dba9614b39fd8e0c5bdc39d93ed83e7fcf1cf4f','9f5c4f66bfa6bde11cbc3f2ecc2e60221402e392eb236271a855f38ee5783d89','ec8f41a8364373760cfd58fc2bdc318b8e8a3ace99c2a7a35e2f253506867367','6cc53acc8276ac3f6eaa1b56036f03d4898ac963d7aa9216771b2e74dcdd771a','079db028572ad1502a861eeeb93c16ca2cec2c11ef002f4dafbec2ebb7365bad','8addf2f04f46d21940c467afe9bdef8c9a02c6c0e6a6a2dec887c07efbbfa850','f18f5f0ce44b5114e3261aa59fb387491b5d3c1af6bcc4514273e3250b88a539','f83a689405c9c75dfdd12d568148808db2564cca8087481e9bf7457d5675fd35'); $bad=0; for($i=0;$i -lt $n.Count;$i++){ $f=Join-Path $env:T $n[$i]; $g=(Get-FileHash -LiteralPath $f -Algorithm SHA256).Hash.ToLower(); $l=(Get-Item -LiteralPath $f).Length; if($g -eq $h[$i]){ 'S243 READBACK MATCH '+$n[$i]+' '+$l+' '+$g } else { 'S243 READBACK MISMATCH '+$n[$i]+' '+$l+' '+$g; $bad=1 } }; exit $bad" 2>&1
if errorlevel 1 (echo S243 DELIVER FAIL readback & exit /b 1)
echo S243 DELIVER COMPLETE
exit /b 0
