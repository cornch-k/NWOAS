@echo off
echo S243 DELIVER BEGIN 9 file(s) to C:\NWOAS\drop\agx-j274-2786
set "T=C:\NWOAS\drop\agx-j274-2786"
"%SystemRoot%\System32\WindowsPowerShell\v1.0\powershell.exe" -NoProfile -NonInteractive -Command "$ErrorActionPreference='Stop'; $p=$env:T; while($p){ if(Test-Path -LiteralPath $p){ $x=Get-Item -LiteralPath $p -Force; if(-not $x.PSIsContainer -or ($x.Attributes -band [IO.FileAttributes]::ReparsePoint)){ throw ('unsafe path component '+$p) } }; $p=Split-Path -Parent $p }; New-Item -ItemType Directory -Force -Path $env:T | Out-Null; 'S243 DIR READY '+$env:T" 2>&1
if errorlevel 1 (echo S243 DELIVER FAIL dir & exit /b 1)
"%~d0\NWGET243.EXE" 0 0f2c1e1bc87c061e0daf32679b61fe46c3a285212190a628c961ee5627ef3be1 "%T%\AppleAgxRenderAdmission.sys" 2>&1
if errorlevel 1 (echo S243 DELIVER FAIL index 0 & exit /b 1)
"%~d0\NWGET243.EXE" 1 03e92fd41eb6caf43533144d15a6b84d3abbddcc8d8207a070bf9ab263dd6d48 "%T%\AppleAgxRenderAdmissionUmd.dll" 2>&1
if errorlevel 1 (echo S243 DELIVER FAIL index 1 & exit /b 1)
"%~d0\NWGET243.EXE" 2 4ffa2623e1c65b3b72469e402e8054b9b102ffcaf1bfb95b7d9ff17973b662b2 "%T%\AppleAgxRenderAdmissionUmdArm64.dll" 2>&1
if errorlevel 1 (echo S243 DELIVER FAIL index 2 & exit /b 1)
"%~d0\NWGET243.EXE" 3 7882fa010d600c3f154adf60ec754e892fd5c5f17f0415251d90401208f6e012 "%T%\AppleAgxRenderAdmissionUmdX64.dll" 2>&1
if errorlevel 1 (echo S243 DELIVER FAIL index 3 & exit /b 1)
"%~d0\NWGET243.EXE" 4 51303f6fc4f31aa9e61b740a5b58be37ab13e067b284e2bcbbd9370621485f34 "%T%\AppleAgxRenderAdmissionUmd32.dll" 2>&1
if errorlevel 1 (echo S243 DELIVER FAIL index 4 & exit /b 1)
"%~d0\NWGET243.EXE" 5 a19208980b30afdbe6301aa01a9616fced8c3becb3a41538c57b08950bf7bd4f "%T%\AppleAgxRenderAdmission.arm64xwow.inf" 2>&1
if errorlevel 1 (echo S243 DELIVER FAIL index 5 & exit /b 1)
"%~d0\NWGET243.EXE" 6 5c9007c6d2851723fc42bdec1fc7c4abe2f3a457c7e2fa985444ece8b3bf5fa5 "%T%\appleagxrenderadmission.cat" 2>&1
if errorlevel 1 (echo S243 DELIVER FAIL index 6 & exit /b 1)
"%~d0\NWGET243.EXE" 7 e0931308ec7c19f4238dc5ad433ef1f0e86106c711fe1a5c725945ce99825b84 "%T%\AppleAgxOpenGL64.dll" 2>&1
if errorlevel 1 (echo S243 DELIVER FAIL index 7 & exit /b 1)
"%~d0\NWGET243.EXE" 8 48df1ca9cef6ee0f47598901613db15a63e57ae5bb4ba0aa0f6920086c14f5e2 "%T%\nwgl_probe.exe" 2>&1
if errorlevel 1 (echo S243 DELIVER FAIL index 8 & exit /b 1)
"%SystemRoot%\System32\WindowsPowerShell\v1.0\powershell.exe" -NoProfile -NonInteractive -Command "$n=@('AppleAgxRenderAdmission.sys','AppleAgxRenderAdmissionUmd.dll','AppleAgxRenderAdmissionUmdArm64.dll','AppleAgxRenderAdmissionUmdX64.dll','AppleAgxRenderAdmissionUmd32.dll','AppleAgxRenderAdmission.arm64xwow.inf','appleagxrenderadmission.cat','AppleAgxOpenGL64.dll','nwgl_probe.exe'); $h=@('0f2c1e1bc87c061e0daf32679b61fe46c3a285212190a628c961ee5627ef3be1','03e92fd41eb6caf43533144d15a6b84d3abbddcc8d8207a070bf9ab263dd6d48','4ffa2623e1c65b3b72469e402e8054b9b102ffcaf1bfb95b7d9ff17973b662b2','7882fa010d600c3f154adf60ec754e892fd5c5f17f0415251d90401208f6e012','51303f6fc4f31aa9e61b740a5b58be37ab13e067b284e2bcbbd9370621485f34','a19208980b30afdbe6301aa01a9616fced8c3becb3a41538c57b08950bf7bd4f','5c9007c6d2851723fc42bdec1fc7c4abe2f3a457c7e2fa985444ece8b3bf5fa5','e0931308ec7c19f4238dc5ad433ef1f0e86106c711fe1a5c725945ce99825b84','48df1ca9cef6ee0f47598901613db15a63e57ae5bb4ba0aa0f6920086c14f5e2'); $bad=0; for($i=0;$i -lt $n.Count;$i++){ $f=Join-Path $env:T $n[$i]; $g=(Get-FileHash -LiteralPath $f -Algorithm SHA256).Hash.ToLower(); $l=(Get-Item -LiteralPath $f).Length; if($g -eq $h[$i]){ 'S243 READBACK MATCH '+$n[$i]+' '+$l+' '+$g } else { 'S243 READBACK MISMATCH '+$n[$i]+' '+$l+' '+$g; $bad=1 } }; exit $bad" 2>&1
if errorlevel 1 (echo S243 DELIVER FAIL readback & exit /b 1)
echo S243 DELIVER COMPLETE
exit /b 0
