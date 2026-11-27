@echo off
echo S243 DELIVER BEGIN 9 file(s) to C:\NWOAS\drop\agx-j274-2791
set "T=C:\NWOAS\drop\agx-j274-2791"
"%SystemRoot%\System32\WindowsPowerShell\v1.0\powershell.exe" -NoProfile -NonInteractive -Command "$ErrorActionPreference='Stop'; $p=$env:T; while($p){ if(Test-Path -LiteralPath $p){ $x=Get-Item -LiteralPath $p -Force; if(-not $x.PSIsContainer -or ($x.Attributes -band [IO.FileAttributes]::ReparsePoint)){ throw ('unsafe path component '+$p) } }; $p=Split-Path -Parent $p }; New-Item -ItemType Directory -Force -Path $env:T | Out-Null; 'S243 DIR READY '+$env:T" 2>&1
if errorlevel 1 (echo S243 DELIVER FAIL dir & exit /b 1)
"%~d0\NWGET243.EXE" 0 450a53a6c6a86973efa6a442a5a00edc26d48634602b3be626be3c0941ee60bd "%T%\AppleAgxRenderAdmission.sys" 2>&1
if errorlevel 1 (echo S243 DELIVER FAIL index 0 & exit /b 1)
"%~d0\NWGET243.EXE" 1 6a3ef0d52fb386d555e97514a95f09e47e19075b765f9e67d8904b096e81accd "%T%\AppleAgxRenderAdmissionUmd.dll" 2>&1
if errorlevel 1 (echo S243 DELIVER FAIL index 1 & exit /b 1)
"%~d0\NWGET243.EXE" 2 1f1017e8cfd807c952c2c6077d336775176e88e577cf00b8525326bcf3d1b800 "%T%\AppleAgxRenderAdmissionUmdArm64.dll" 2>&1
if errorlevel 1 (echo S243 DELIVER FAIL index 2 & exit /b 1)
"%~d0\NWGET243.EXE" 3 2341ba231f63ff8bada0a0f7c016d590a3dd4c8dcfbdea4a5b8d6eeef0798e22 "%T%\AppleAgxRenderAdmissionUmdX64.dll" 2>&1
if errorlevel 1 (echo S243 DELIVER FAIL index 3 & exit /b 1)
"%~d0\NWGET243.EXE" 4 38a3864c7f7f33f17b04caf0443987a6da1420c7490c537f40141b9f0bc23940 "%T%\AppleAgxRenderAdmissionUmd32.dll" 2>&1
if errorlevel 1 (echo S243 DELIVER FAIL index 4 & exit /b 1)
"%~d0\NWGET243.EXE" 5 be8fbbf4b40201cd0b73536b4d6d497dfee3726ec5b1b2f64d61ed06f92240d1 "%T%\AppleAgxRenderAdmission.arm64xwow.inf" 2>&1
if errorlevel 1 (echo S243 DELIVER FAIL index 5 & exit /b 1)
"%~d0\NWGET243.EXE" 6 f98d46f56c375a8367d37557f2c13e837ae3d4c684dad8daf6aeed756b42808a "%T%\appleagxrenderadmission.cat" 2>&1
if errorlevel 1 (echo S243 DELIVER FAIL index 6 & exit /b 1)
"%~d0\NWGET243.EXE" 7 d7dbcd11c8c2276952af429a4fb78e48905ad3b4836e967299b17e595d673fe6 "%T%\AppleAgxOpenGL64.dll" 2>&1
if errorlevel 1 (echo S243 DELIVER FAIL index 7 & exit /b 1)
"%~d0\NWGET243.EXE" 8 b1e015968472fb8f3bbe0a17feaf09b2a02504cba5937b0977d2d119bee60f1d "%T%\nwd3d12_godotinit-arm64.exe" 2>&1
if errorlevel 1 (echo S243 DELIVER FAIL index 8 & exit /b 1)
"%SystemRoot%\System32\WindowsPowerShell\v1.0\powershell.exe" -NoProfile -NonInteractive -Command "$n=@('AppleAgxRenderAdmission.sys','AppleAgxRenderAdmissionUmd.dll','AppleAgxRenderAdmissionUmdArm64.dll','AppleAgxRenderAdmissionUmdX64.dll','AppleAgxRenderAdmissionUmd32.dll','AppleAgxRenderAdmission.arm64xwow.inf','appleagxrenderadmission.cat','AppleAgxOpenGL64.dll','nwd3d12_godotinit-arm64.exe'); $h=@('450a53a6c6a86973efa6a442a5a00edc26d48634602b3be626be3c0941ee60bd','6a3ef0d52fb386d555e97514a95f09e47e19075b765f9e67d8904b096e81accd','1f1017e8cfd807c952c2c6077d336775176e88e577cf00b8525326bcf3d1b800','2341ba231f63ff8bada0a0f7c016d590a3dd4c8dcfbdea4a5b8d6eeef0798e22','38a3864c7f7f33f17b04caf0443987a6da1420c7490c537f40141b9f0bc23940','be8fbbf4b40201cd0b73536b4d6d497dfee3726ec5b1b2f64d61ed06f92240d1','f98d46f56c375a8367d37557f2c13e837ae3d4c684dad8daf6aeed756b42808a','d7dbcd11c8c2276952af429a4fb78e48905ad3b4836e967299b17e595d673fe6','b1e015968472fb8f3bbe0a17feaf09b2a02504cba5937b0977d2d119bee60f1d'); $bad=0; for($i=0;$i -lt $n.Count;$i++){ $f=Join-Path $env:T $n[$i]; $g=(Get-FileHash -LiteralPath $f -Algorithm SHA256).Hash.ToLower(); $l=(Get-Item -LiteralPath $f).Length; if($g -eq $h[$i]){ 'S243 READBACK MATCH '+$n[$i]+' '+$l+' '+$g } else { 'S243 READBACK MISMATCH '+$n[$i]+' '+$l+' '+$g; $bad=1 } }; exit $bad" 2>&1
if errorlevel 1 (echo S243 DELIVER FAIL readback & exit /b 1)
echo S243 DELIVER COMPLETE
exit /b 0
