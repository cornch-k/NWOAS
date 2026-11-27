@echo off
echo S243 DELIVER BEGIN 9 file(s) to C:\NWOAS\drop\agx-j274-2787
set "T=C:\NWOAS\drop\agx-j274-2787"
"%SystemRoot%\System32\WindowsPowerShell\v1.0\powershell.exe" -NoProfile -NonInteractive -Command "$ErrorActionPreference='Stop'; $p=$env:T; while($p){ if(Test-Path -LiteralPath $p){ $x=Get-Item -LiteralPath $p -Force; if(-not $x.PSIsContainer -or ($x.Attributes -band [IO.FileAttributes]::ReparsePoint)){ throw ('unsafe path component '+$p) } }; $p=Split-Path -Parent $p }; New-Item -ItemType Directory -Force -Path $env:T | Out-Null; 'S243 DIR READY '+$env:T" 2>&1
if errorlevel 1 (echo S243 DELIVER FAIL dir & exit /b 1)
"%~d0\NWGET243.EXE" 0 a6ab1fe33ec2cc6f202fbf596130ce241ba4a3d53e5e97f2b34630f75bfda4d9 "%T%\AppleAgxRenderAdmission.sys" 2>&1
if errorlevel 1 (echo S243 DELIVER FAIL index 0 & exit /b 1)
"%~d0\NWGET243.EXE" 1 24d7a14f0c63d8d3636c1903e48e61f5c5cd0438cceefe4d06ba58bf89a68346 "%T%\AppleAgxRenderAdmissionUmd.dll" 2>&1
if errorlevel 1 (echo S243 DELIVER FAIL index 1 & exit /b 1)
"%~d0\NWGET243.EXE" 2 aea3ee20cbcfd401ba3fbc8555600ea9e2d3abb5d69ccd77f94ee5de7fe7d67f "%T%\AppleAgxRenderAdmissionUmdArm64.dll" 2>&1
if errorlevel 1 (echo S243 DELIVER FAIL index 2 & exit /b 1)
"%~d0\NWGET243.EXE" 3 64a0aacce6cf7a7c838865e4177beabd9a5beaf202c3db5f23c9516dae1763d7 "%T%\AppleAgxRenderAdmissionUmdX64.dll" 2>&1
if errorlevel 1 (echo S243 DELIVER FAIL index 3 & exit /b 1)
"%~d0\NWGET243.EXE" 4 29ebfda3b2c169f03861513931b62e297d1f6f6605f3b77d81eff1354bfd42c6 "%T%\AppleAgxRenderAdmissionUmd32.dll" 2>&1
if errorlevel 1 (echo S243 DELIVER FAIL index 4 & exit /b 1)
"%~d0\NWGET243.EXE" 5 d7b4871e37cd5a9b6c68405a944bf7597ba5492d7fec868b271b239ee7e89217 "%T%\AppleAgxRenderAdmission.arm64xwow.inf" 2>&1
if errorlevel 1 (echo S243 DELIVER FAIL index 5 & exit /b 1)
"%~d0\NWGET243.EXE" 6 69ae48a92eaeabd99841b12d6dfd6f011f1450c664258a2552afcf53b50e047a "%T%\appleagxrenderadmission.cat" 2>&1
if errorlevel 1 (echo S243 DELIVER FAIL index 6 & exit /b 1)
"%~d0\NWGET243.EXE" 7 9570897a92d8a10d5fe4fc7105c6ffe636e32fbd25aeac5efa98597423f6ac7b "%T%\AppleAgxOpenGL64.dll" 2>&1
if errorlevel 1 (echo S243 DELIVER FAIL index 7 & exit /b 1)
"%~d0\NWGET243.EXE" 8 8c3d83b7118cdcf156d174094b37a96145519c1f3e54f392a30b530878ba5bb6 "%T%\nwgl_probe.exe" 2>&1
if errorlevel 1 (echo S243 DELIVER FAIL index 8 & exit /b 1)
"%SystemRoot%\System32\WindowsPowerShell\v1.0\powershell.exe" -NoProfile -NonInteractive -Command "$n=@('AppleAgxRenderAdmission.sys','AppleAgxRenderAdmissionUmd.dll','AppleAgxRenderAdmissionUmdArm64.dll','AppleAgxRenderAdmissionUmdX64.dll','AppleAgxRenderAdmissionUmd32.dll','AppleAgxRenderAdmission.arm64xwow.inf','appleagxrenderadmission.cat','AppleAgxOpenGL64.dll','nwgl_probe.exe'); $h=@('a6ab1fe33ec2cc6f202fbf596130ce241ba4a3d53e5e97f2b34630f75bfda4d9','24d7a14f0c63d8d3636c1903e48e61f5c5cd0438cceefe4d06ba58bf89a68346','aea3ee20cbcfd401ba3fbc8555600ea9e2d3abb5d69ccd77f94ee5de7fe7d67f','64a0aacce6cf7a7c838865e4177beabd9a5beaf202c3db5f23c9516dae1763d7','29ebfda3b2c169f03861513931b62e297d1f6f6605f3b77d81eff1354bfd42c6','d7b4871e37cd5a9b6c68405a944bf7597ba5492d7fec868b271b239ee7e89217','69ae48a92eaeabd99841b12d6dfd6f011f1450c664258a2552afcf53b50e047a','9570897a92d8a10d5fe4fc7105c6ffe636e32fbd25aeac5efa98597423f6ac7b','8c3d83b7118cdcf156d174094b37a96145519c1f3e54f392a30b530878ba5bb6'); $bad=0; for($i=0;$i -lt $n.Count;$i++){ $f=Join-Path $env:T $n[$i]; $g=(Get-FileHash -LiteralPath $f -Algorithm SHA256).Hash.ToLower(); $l=(Get-Item -LiteralPath $f).Length; if($g -eq $h[$i]){ 'S243 READBACK MATCH '+$n[$i]+' '+$l+' '+$g } else { 'S243 READBACK MISMATCH '+$n[$i]+' '+$l+' '+$g; $bad=1 } }; exit $bad" 2>&1
if errorlevel 1 (echo S243 DELIVER FAIL readback & exit /b 1)
echo S243 DELIVER COMPLETE
exit /b 0
