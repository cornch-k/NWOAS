@echo off
echo S243 DELIVER BEGIN 9 file(s) to C:\NWOAS\drop\agx-j274-2796
set "T=C:\NWOAS\drop\agx-j274-2796"
"%SystemRoot%\System32\WindowsPowerShell\v1.0\powershell.exe" -NoProfile -NonInteractive -Command "$ErrorActionPreference='Stop'; $p=$env:T; while($p){ if(Test-Path -LiteralPath $p){ $x=Get-Item -LiteralPath $p -Force; if(-not $x.PSIsContainer -or ($x.Attributes -band [IO.FileAttributes]::ReparsePoint)){ throw ('unsafe path component '+$p) } }; $p=Split-Path -Parent $p }; New-Item -ItemType Directory -Force -Path $env:T | Out-Null; 'S243 DIR READY '+$env:T" 2>&1
if errorlevel 1 (echo S243 DELIVER FAIL dir & exit /b 1)
"%~d0\NWGET243.EXE" 0 a0dc0c068d87cb8207dd633a637151f8f2e8813adb7ae84b50bd54d28b45a0b1 "%T%\AppleAgxRenderAdmission.sys" 2>&1
if errorlevel 1 (echo S243 DELIVER FAIL index 0 & exit /b 1)
"%~d0\NWGET243.EXE" 1 48c5529eabd3a1b54c6c53e69985df2c2a2aeb1904033625c6fff8513d4f05aa "%T%\AppleAgxRenderAdmissionUmd.dll" 2>&1
if errorlevel 1 (echo S243 DELIVER FAIL index 1 & exit /b 1)
"%~d0\NWGET243.EXE" 2 e8d9908a142cb9e09d9e3e42a712bfde2d6b9541e874c719a179dde39d27b67b "%T%\AppleAgxRenderAdmissionUmdArm64.dll" 2>&1
if errorlevel 1 (echo S243 DELIVER FAIL index 2 & exit /b 1)
"%~d0\NWGET243.EXE" 3 1c2f2fe0c4aa31409d5271737a2c9087c7ffaceebb7d1057ac737769c276e904 "%T%\AppleAgxRenderAdmissionUmdX64.dll" 2>&1
if errorlevel 1 (echo S243 DELIVER FAIL index 3 & exit /b 1)
"%~d0\NWGET243.EXE" 4 014129c5242454b74eb3e75edaeb7488f2bd51bf3587440e38aad3115ad88b6d "%T%\AppleAgxRenderAdmissionUmd32.dll" 2>&1
if errorlevel 1 (echo S243 DELIVER FAIL index 4 & exit /b 1)
"%~d0\NWGET243.EXE" 5 104a39013e5d94e3b2feda9d82df2712bd49ac0ca53f64ceeef3b3de59e14163 "%T%\AppleAgxRenderAdmission.arm64xwow.inf" 2>&1
if errorlevel 1 (echo S243 DELIVER FAIL index 5 & exit /b 1)
"%~d0\NWGET243.EXE" 6 a2f7c8bf4bcbc0fc707f292fbc8a4ea2ada22c49d69c3af6969e7273eed5a66c "%T%\appleagxrenderadmission.cat" 2>&1
if errorlevel 1 (echo S243 DELIVER FAIL index 6 & exit /b 1)
"%~d0\NWGET243.EXE" 7 9fa49c6e53b9902591e7128ca4f29e0117845d84e8f6d40d78cb63c3bf51cf45 "%T%\AppleAgxOpenGL64.dll" 2>&1
if errorlevel 1 (echo S243 DELIVER FAIL index 7 & exit /b 1)
"%~d0\NWGET243.EXE" 8 d9fdee3f36bd69764239def768df841c44a66c0d020d3ce5a3ba834ec4d81d32 "%T%\nwd3d12_godotinit-arm64.exe" 2>&1
if errorlevel 1 (echo S243 DELIVER FAIL index 8 & exit /b 1)
"%SystemRoot%\System32\WindowsPowerShell\v1.0\powershell.exe" -NoProfile -NonInteractive -Command "$n=@('AppleAgxRenderAdmission.sys','AppleAgxRenderAdmissionUmd.dll','AppleAgxRenderAdmissionUmdArm64.dll','AppleAgxRenderAdmissionUmdX64.dll','AppleAgxRenderAdmissionUmd32.dll','AppleAgxRenderAdmission.arm64xwow.inf','appleagxrenderadmission.cat','AppleAgxOpenGL64.dll','nwd3d12_godotinit-arm64.exe'); $h=@('a0dc0c068d87cb8207dd633a637151f8f2e8813adb7ae84b50bd54d28b45a0b1','48c5529eabd3a1b54c6c53e69985df2c2a2aeb1904033625c6fff8513d4f05aa','e8d9908a142cb9e09d9e3e42a712bfde2d6b9541e874c719a179dde39d27b67b','1c2f2fe0c4aa31409d5271737a2c9087c7ffaceebb7d1057ac737769c276e904','014129c5242454b74eb3e75edaeb7488f2bd51bf3587440e38aad3115ad88b6d','104a39013e5d94e3b2feda9d82df2712bd49ac0ca53f64ceeef3b3de59e14163','a2f7c8bf4bcbc0fc707f292fbc8a4ea2ada22c49d69c3af6969e7273eed5a66c','9fa49c6e53b9902591e7128ca4f29e0117845d84e8f6d40d78cb63c3bf51cf45','d9fdee3f36bd69764239def768df841c44a66c0d020d3ce5a3ba834ec4d81d32'); $bad=0; for($i=0;$i -lt $n.Count;$i++){ $f=Join-Path $env:T $n[$i]; $g=(Get-FileHash -LiteralPath $f -Algorithm SHA256).Hash.ToLower(); $l=(Get-Item -LiteralPath $f).Length; if($g -eq $h[$i]){ 'S243 READBACK MATCH '+$n[$i]+' '+$l+' '+$g } else { 'S243 READBACK MISMATCH '+$n[$i]+' '+$l+' '+$g; $bad=1 } }; exit $bad" 2>&1
if errorlevel 1 (echo S243 DELIVER FAIL readback & exit /b 1)
echo S243 DELIVER COMPLETE
exit /b 0
