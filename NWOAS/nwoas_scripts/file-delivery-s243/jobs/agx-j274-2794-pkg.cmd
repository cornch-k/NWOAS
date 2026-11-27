@echo off
echo S243 DELIVER BEGIN 9 file(s) to C:\NWOAS\drop\agx-j274-2794
set "T=C:\NWOAS\drop\agx-j274-2794"
"%SystemRoot%\System32\WindowsPowerShell\v1.0\powershell.exe" -NoProfile -NonInteractive -Command "$ErrorActionPreference='Stop'; $p=$env:T; while($p){ if(Test-Path -LiteralPath $p){ $x=Get-Item -LiteralPath $p -Force; if(-not $x.PSIsContainer -or ($x.Attributes -band [IO.FileAttributes]::ReparsePoint)){ throw ('unsafe path component '+$p) } }; $p=Split-Path -Parent $p }; New-Item -ItemType Directory -Force -Path $env:T | Out-Null; 'S243 DIR READY '+$env:T" 2>&1
if errorlevel 1 (echo S243 DELIVER FAIL dir & exit /b 1)
"%~d0\NWGET243.EXE" 0 236fe8d8ed4b6099c3428e41f63da503b12dd5c42d4a88f3b1d93801f4a69f77 "%T%\AppleAgxRenderAdmission.sys" 2>&1
if errorlevel 1 (echo S243 DELIVER FAIL index 0 & exit /b 1)
"%~d0\NWGET243.EXE" 1 51e0287f05169aaddd3826b2a1ccf53bfbffe8dcac5f4e84b9ef7631f86bbbae "%T%\AppleAgxRenderAdmissionUmd.dll" 2>&1
if errorlevel 1 (echo S243 DELIVER FAIL index 1 & exit /b 1)
"%~d0\NWGET243.EXE" 2 5aa7990219b4ced37d472f07481df88a99bd43b86df625759b1d3432f65d083a "%T%\AppleAgxRenderAdmissionUmdArm64.dll" 2>&1
if errorlevel 1 (echo S243 DELIVER FAIL index 2 & exit /b 1)
"%~d0\NWGET243.EXE" 3 cc892deab837805b94129b48860af4cb5d57c5d7a3b3f8d7fd4552728b60d148 "%T%\AppleAgxRenderAdmissionUmdX64.dll" 2>&1
if errorlevel 1 (echo S243 DELIVER FAIL index 3 & exit /b 1)
"%~d0\NWGET243.EXE" 4 3c77e0b5fbe859c9ceeebb266c3ab2d197d68edd18f2b583175fadce58187976 "%T%\AppleAgxRenderAdmissionUmd32.dll" 2>&1
if errorlevel 1 (echo S243 DELIVER FAIL index 4 & exit /b 1)
"%~d0\NWGET243.EXE" 5 745d0164f662fe1b4b24a6b724725e76d18f446f14256a37101da691ba44b9bb "%T%\AppleAgxRenderAdmission.arm64xwow.inf" 2>&1
if errorlevel 1 (echo S243 DELIVER FAIL index 5 & exit /b 1)
"%~d0\NWGET243.EXE" 6 42f5bf4c1e4d981f79e3c9929de2237b5003fac708bf7f9a22a1cd01d561c7ed "%T%\appleagxrenderadmission.cat" 2>&1
if errorlevel 1 (echo S243 DELIVER FAIL index 6 & exit /b 1)
"%~d0\NWGET243.EXE" 7 4da838a666ba06537dc03195a80c7222336df11a9eb6d8a0156a89f27333cf69 "%T%\AppleAgxOpenGL64.dll" 2>&1
if errorlevel 1 (echo S243 DELIVER FAIL index 7 & exit /b 1)
"%~d0\NWGET243.EXE" 8 c9cf04fc80c742f1ac8102ec2dddf61001561ca3f7518c5a7bcf5225e468ffc6 "%T%\nwd3d12_godotinit-arm64.exe" 2>&1
if errorlevel 1 (echo S243 DELIVER FAIL index 8 & exit /b 1)
"%SystemRoot%\System32\WindowsPowerShell\v1.0\powershell.exe" -NoProfile -NonInteractive -Command "$n=@('AppleAgxRenderAdmission.sys','AppleAgxRenderAdmissionUmd.dll','AppleAgxRenderAdmissionUmdArm64.dll','AppleAgxRenderAdmissionUmdX64.dll','AppleAgxRenderAdmissionUmd32.dll','AppleAgxRenderAdmission.arm64xwow.inf','appleagxrenderadmission.cat','AppleAgxOpenGL64.dll','nwd3d12_godotinit-arm64.exe'); $h=@('236fe8d8ed4b6099c3428e41f63da503b12dd5c42d4a88f3b1d93801f4a69f77','51e0287f05169aaddd3826b2a1ccf53bfbffe8dcac5f4e84b9ef7631f86bbbae','5aa7990219b4ced37d472f07481df88a99bd43b86df625759b1d3432f65d083a','cc892deab837805b94129b48860af4cb5d57c5d7a3b3f8d7fd4552728b60d148','3c77e0b5fbe859c9ceeebb266c3ab2d197d68edd18f2b583175fadce58187976','745d0164f662fe1b4b24a6b724725e76d18f446f14256a37101da691ba44b9bb','42f5bf4c1e4d981f79e3c9929de2237b5003fac708bf7f9a22a1cd01d561c7ed','4da838a666ba06537dc03195a80c7222336df11a9eb6d8a0156a89f27333cf69','c9cf04fc80c742f1ac8102ec2dddf61001561ca3f7518c5a7bcf5225e468ffc6'); $bad=0; for($i=0;$i -lt $n.Count;$i++){ $f=Join-Path $env:T $n[$i]; $g=(Get-FileHash -LiteralPath $f -Algorithm SHA256).Hash.ToLower(); $l=(Get-Item -LiteralPath $f).Length; if($g -eq $h[$i]){ 'S243 READBACK MATCH '+$n[$i]+' '+$l+' '+$g } else { 'S243 READBACK MISMATCH '+$n[$i]+' '+$l+' '+$g; $bad=1 } }; exit $bad" 2>&1
if errorlevel 1 (echo S243 DELIVER FAIL readback & exit /b 1)
echo S243 DELIVER COMPLETE
exit /b 0
