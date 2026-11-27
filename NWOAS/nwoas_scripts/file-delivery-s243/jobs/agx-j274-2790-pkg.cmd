@echo off
echo S243 DELIVER BEGIN 9 file(s) to C:\NWOAS\drop\agx-j274-2790
set "T=C:\NWOAS\drop\agx-j274-2790"
"%SystemRoot%\System32\WindowsPowerShell\v1.0\powershell.exe" -NoProfile -NonInteractive -Command "$ErrorActionPreference='Stop'; $p=$env:T; while($p){ if(Test-Path -LiteralPath $p){ $x=Get-Item -LiteralPath $p -Force; if(-not $x.PSIsContainer -or ($x.Attributes -band [IO.FileAttributes]::ReparsePoint)){ throw ('unsafe path component '+$p) } }; $p=Split-Path -Parent $p }; New-Item -ItemType Directory -Force -Path $env:T | Out-Null; 'S243 DIR READY '+$env:T" 2>&1
if errorlevel 1 (echo S243 DELIVER FAIL dir & exit /b 1)
"%~d0\NWGET243.EXE" 0 1251d82733efe6dc5ff3608565a89be26e82b1a72f88890e5428e3aa70ad7499 "%T%\AppleAgxRenderAdmission.sys" 2>&1
if errorlevel 1 (echo S243 DELIVER FAIL index 0 & exit /b 1)
"%~d0\NWGET243.EXE" 1 91a1b7f205b44fdaea23ff5fd2ab775169349a815045502996fdac74ec9b7f5f "%T%\AppleAgxRenderAdmissionUmd.dll" 2>&1
if errorlevel 1 (echo S243 DELIVER FAIL index 1 & exit /b 1)
"%~d0\NWGET243.EXE" 2 917d7287b22e5f07384ef604cc3fa6d3f974ad0ac1232416c35df905691b83d3 "%T%\AppleAgxRenderAdmissionUmdArm64.dll" 2>&1
if errorlevel 1 (echo S243 DELIVER FAIL index 2 & exit /b 1)
"%~d0\NWGET243.EXE" 3 ccd983870a65e85f8cbead52e0316c0a2c6dcf566415c85f0323ccd0b6488cc0 "%T%\AppleAgxRenderAdmissionUmdX64.dll" 2>&1
if errorlevel 1 (echo S243 DELIVER FAIL index 3 & exit /b 1)
"%~d0\NWGET243.EXE" 4 8d67d411a3384f7acd0e046e20781a842c5c070b7b1b435a1161be4f2ca51fe4 "%T%\AppleAgxRenderAdmissionUmd32.dll" 2>&1
if errorlevel 1 (echo S243 DELIVER FAIL index 4 & exit /b 1)
"%~d0\NWGET243.EXE" 5 40e0a6a71a5bb3f99f454302ee2b38ecdef8519347cb245b0c2a7e688e2336e0 "%T%\AppleAgxRenderAdmission.arm64xwow.inf" 2>&1
if errorlevel 1 (echo S243 DELIVER FAIL index 5 & exit /b 1)
"%~d0\NWGET243.EXE" 6 c6f32ff197a876457d6913b31d579bee8703ee64377d77c0e6fe7dd45c284a4c "%T%\appleagxrenderadmission.cat" 2>&1
if errorlevel 1 (echo S243 DELIVER FAIL index 6 & exit /b 1)
"%~d0\NWGET243.EXE" 7 dc869383de5928367c4f9ea30bace790ddd61f1821797587afb36f549ebd8442 "%T%\AppleAgxOpenGL64.dll" 2>&1
if errorlevel 1 (echo S243 DELIVER FAIL index 7 & exit /b 1)
"%~d0\NWGET243.EXE" 8 508d76c0ce2175662f1968b998b0eff295369d8c60329d06579d36579544afcb "%T%\nwd3d12_godotinit-arm64.exe" 2>&1
if errorlevel 1 (echo S243 DELIVER FAIL index 8 & exit /b 1)
"%SystemRoot%\System32\WindowsPowerShell\v1.0\powershell.exe" -NoProfile -NonInteractive -Command "$n=@('AppleAgxRenderAdmission.sys','AppleAgxRenderAdmissionUmd.dll','AppleAgxRenderAdmissionUmdArm64.dll','AppleAgxRenderAdmissionUmdX64.dll','AppleAgxRenderAdmissionUmd32.dll','AppleAgxRenderAdmission.arm64xwow.inf','appleagxrenderadmission.cat','AppleAgxOpenGL64.dll','nwd3d12_godotinit-arm64.exe'); $h=@('1251d82733efe6dc5ff3608565a89be26e82b1a72f88890e5428e3aa70ad7499','91a1b7f205b44fdaea23ff5fd2ab775169349a815045502996fdac74ec9b7f5f','917d7287b22e5f07384ef604cc3fa6d3f974ad0ac1232416c35df905691b83d3','ccd983870a65e85f8cbead52e0316c0a2c6dcf566415c85f0323ccd0b6488cc0','8d67d411a3384f7acd0e046e20781a842c5c070b7b1b435a1161be4f2ca51fe4','40e0a6a71a5bb3f99f454302ee2b38ecdef8519347cb245b0c2a7e688e2336e0','c6f32ff197a876457d6913b31d579bee8703ee64377d77c0e6fe7dd45c284a4c','dc869383de5928367c4f9ea30bace790ddd61f1821797587afb36f549ebd8442','508d76c0ce2175662f1968b998b0eff295369d8c60329d06579d36579544afcb'); $bad=0; for($i=0;$i -lt $n.Count;$i++){ $f=Join-Path $env:T $n[$i]; $g=(Get-FileHash -LiteralPath $f -Algorithm SHA256).Hash.ToLower(); $l=(Get-Item -LiteralPath $f).Length; if($g -eq $h[$i]){ 'S243 READBACK MATCH '+$n[$i]+' '+$l+' '+$g } else { 'S243 READBACK MISMATCH '+$n[$i]+' '+$l+' '+$g; $bad=1 } }; exit $bad" 2>&1
if errorlevel 1 (echo S243 DELIVER FAIL readback & exit /b 1)
echo S243 DELIVER COMPLETE
exit /b 0
