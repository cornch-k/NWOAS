@echo off
echo S243 DELIVER BEGIN 9 file(s) to C:\NWOAS\drop\agx-j274-2793
set "T=C:\NWOAS\drop\agx-j274-2793"
"%SystemRoot%\System32\WindowsPowerShell\v1.0\powershell.exe" -NoProfile -NonInteractive -Command "$ErrorActionPreference='Stop'; $p=$env:T; while($p){ if(Test-Path -LiteralPath $p){ $x=Get-Item -LiteralPath $p -Force; if(-not $x.PSIsContainer -or ($x.Attributes -band [IO.FileAttributes]::ReparsePoint)){ throw ('unsafe path component '+$p) } }; $p=Split-Path -Parent $p }; New-Item -ItemType Directory -Force -Path $env:T | Out-Null; 'S243 DIR READY '+$env:T" 2>&1
if errorlevel 1 (echo S243 DELIVER FAIL dir & exit /b 1)
"%~d0\NWGET243.EXE" 0 36df4c85617ecea31fc5089201eec00d6f6e41925704b74a630aa62d24fc7523 "%T%\AppleAgxRenderAdmission.sys" 2>&1
if errorlevel 1 (echo S243 DELIVER FAIL index 0 & exit /b 1)
"%~d0\NWGET243.EXE" 1 a8bcef53efd05dda2c53dbb451b97c638c99cc2310f2e63eaf437fbec5ebe33f "%T%\AppleAgxRenderAdmissionUmd.dll" 2>&1
if errorlevel 1 (echo S243 DELIVER FAIL index 1 & exit /b 1)
"%~d0\NWGET243.EXE" 2 b29619cb58d36e4162aa75f17eb8e3caa657ffbea63dd282bad358ee1e7b5f6c "%T%\AppleAgxRenderAdmissionUmdArm64.dll" 2>&1
if errorlevel 1 (echo S243 DELIVER FAIL index 2 & exit /b 1)
"%~d0\NWGET243.EXE" 3 be0f9bf6b8c5916b21fc84129dff7075d6609cb5a197737b269aa30df9fce39b "%T%\AppleAgxRenderAdmissionUmdX64.dll" 2>&1
if errorlevel 1 (echo S243 DELIVER FAIL index 3 & exit /b 1)
"%~d0\NWGET243.EXE" 4 f0f23cd254ebb1e108fa388d1c4c87233413d89da1f319f28d9ba3470d81cf09 "%T%\AppleAgxRenderAdmissionUmd32.dll" 2>&1
if errorlevel 1 (echo S243 DELIVER FAIL index 4 & exit /b 1)
"%~d0\NWGET243.EXE" 5 e825777edc13bb11824eef52312d2f51aa35e5c469f825a57c0e8af00342ee77 "%T%\AppleAgxRenderAdmission.arm64xwow.inf" 2>&1
if errorlevel 1 (echo S243 DELIVER FAIL index 5 & exit /b 1)
"%~d0\NWGET243.EXE" 6 7d412048c4702b0792efa281792bab61a3544e1d63cc0296468b463c877ce3ad "%T%\appleagxrenderadmission.cat" 2>&1
if errorlevel 1 (echo S243 DELIVER FAIL index 6 & exit /b 1)
"%~d0\NWGET243.EXE" 7 71577221501972ea32b9f199df591da5e66dea066838f04591363a89ab66962c "%T%\AppleAgxOpenGL64.dll" 2>&1
if errorlevel 1 (echo S243 DELIVER FAIL index 7 & exit /b 1)
"%~d0\NWGET243.EXE" 8 e1cdf9690aea7c6941c9b5543dccda1f0a3e80a7a0aa86452ebfa2440dcca207 "%T%\nwd3d12_godotinit-arm64.exe" 2>&1
if errorlevel 1 (echo S243 DELIVER FAIL index 8 & exit /b 1)
"%SystemRoot%\System32\WindowsPowerShell\v1.0\powershell.exe" -NoProfile -NonInteractive -Command "$n=@('AppleAgxRenderAdmission.sys','AppleAgxRenderAdmissionUmd.dll','AppleAgxRenderAdmissionUmdArm64.dll','AppleAgxRenderAdmissionUmdX64.dll','AppleAgxRenderAdmissionUmd32.dll','AppleAgxRenderAdmission.arm64xwow.inf','appleagxrenderadmission.cat','AppleAgxOpenGL64.dll','nwd3d12_godotinit-arm64.exe'); $h=@('36df4c85617ecea31fc5089201eec00d6f6e41925704b74a630aa62d24fc7523','a8bcef53efd05dda2c53dbb451b97c638c99cc2310f2e63eaf437fbec5ebe33f','b29619cb58d36e4162aa75f17eb8e3caa657ffbea63dd282bad358ee1e7b5f6c','be0f9bf6b8c5916b21fc84129dff7075d6609cb5a197737b269aa30df9fce39b','f0f23cd254ebb1e108fa388d1c4c87233413d89da1f319f28d9ba3470d81cf09','e825777edc13bb11824eef52312d2f51aa35e5c469f825a57c0e8af00342ee77','7d412048c4702b0792efa281792bab61a3544e1d63cc0296468b463c877ce3ad','71577221501972ea32b9f199df591da5e66dea066838f04591363a89ab66962c','e1cdf9690aea7c6941c9b5543dccda1f0a3e80a7a0aa86452ebfa2440dcca207'); $bad=0; for($i=0;$i -lt $n.Count;$i++){ $f=Join-Path $env:T $n[$i]; $g=(Get-FileHash -LiteralPath $f -Algorithm SHA256).Hash.ToLower(); $l=(Get-Item -LiteralPath $f).Length; if($g -eq $h[$i]){ 'S243 READBACK MATCH '+$n[$i]+' '+$l+' '+$g } else { 'S243 READBACK MISMATCH '+$n[$i]+' '+$l+' '+$g; $bad=1 } }; exit $bad" 2>&1
if errorlevel 1 (echo S243 DELIVER FAIL readback & exit /b 1)
echo S243 DELIVER COMPLETE
exit /b 0
