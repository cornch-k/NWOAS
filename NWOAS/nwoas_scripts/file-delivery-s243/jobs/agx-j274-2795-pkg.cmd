@echo off
echo S243 DELIVER BEGIN 9 file(s) to C:\NWOAS\drop\agx-j274-2795
set "T=C:\NWOAS\drop\agx-j274-2795"
"%SystemRoot%\System32\WindowsPowerShell\v1.0\powershell.exe" -NoProfile -NonInteractive -Command "$ErrorActionPreference='Stop'; $p=$env:T; while($p){ if(Test-Path -LiteralPath $p){ $x=Get-Item -LiteralPath $p -Force; if(-not $x.PSIsContainer -or ($x.Attributes -band [IO.FileAttributes]::ReparsePoint)){ throw ('unsafe path component '+$p) } }; $p=Split-Path -Parent $p }; New-Item -ItemType Directory -Force -Path $env:T | Out-Null; 'S243 DIR READY '+$env:T" 2>&1
if errorlevel 1 (echo S243 DELIVER FAIL dir & exit /b 1)
"%~d0\NWGET243.EXE" 0 aa0725092de2eb8b93aea5d81ec921694e7271b9654fd9b5f0513dd755fd2760 "%T%\AppleAgxRenderAdmission.sys" 2>&1
if errorlevel 1 (echo S243 DELIVER FAIL index 0 & exit /b 1)
"%~d0\NWGET243.EXE" 1 c7a3235f39d973abf81c4696ca4f3b8f3189b8d5c534a930278a2bbf7bd41227 "%T%\AppleAgxRenderAdmissionUmd.dll" 2>&1
if errorlevel 1 (echo S243 DELIVER FAIL index 1 & exit /b 1)
"%~d0\NWGET243.EXE" 2 d07c3b0286fdab87b4921fd0bbf17b969f254bce165626b44b763c5b30198018 "%T%\AppleAgxRenderAdmissionUmdArm64.dll" 2>&1
if errorlevel 1 (echo S243 DELIVER FAIL index 2 & exit /b 1)
"%~d0\NWGET243.EXE" 3 a96c46c49325751ff3041c5f2460c6e60c6164b91a36db9d41c4943e5a21544f "%T%\AppleAgxRenderAdmissionUmdX64.dll" 2>&1
if errorlevel 1 (echo S243 DELIVER FAIL index 3 & exit /b 1)
"%~d0\NWGET243.EXE" 4 4d1b6205ea2fea789b046c54f2797ee7ad361a473ed37880fa979188024423e7 "%T%\AppleAgxRenderAdmissionUmd32.dll" 2>&1
if errorlevel 1 (echo S243 DELIVER FAIL index 4 & exit /b 1)
"%~d0\NWGET243.EXE" 5 b7db5b97f1705942b04e1908304c97c27eb16cd0fe415567216b0bb806c48594 "%T%\AppleAgxRenderAdmission.arm64xwow.inf" 2>&1
if errorlevel 1 (echo S243 DELIVER FAIL index 5 & exit /b 1)
"%~d0\NWGET243.EXE" 6 76922d533d4d906e5253a6561fbd97fefef3dd723abaa6ad36e70e1c2032a48f "%T%\appleagxrenderadmission.cat" 2>&1
if errorlevel 1 (echo S243 DELIVER FAIL index 6 & exit /b 1)
"%~d0\NWGET243.EXE" 7 efa63e31a5ce58c03a94649c1eeab3525654a5150049fbe058f7b2cefa11211a "%T%\AppleAgxOpenGL64.dll" 2>&1
if errorlevel 1 (echo S243 DELIVER FAIL index 7 & exit /b 1)
"%~d0\NWGET243.EXE" 8 84f8a6414d579d24c073229ee1669e64bde1af96e70ee9d975a92f1f70465af9 "%T%\nwd3d12_godotinit-arm64.exe" 2>&1
if errorlevel 1 (echo S243 DELIVER FAIL index 8 & exit /b 1)
"%SystemRoot%\System32\WindowsPowerShell\v1.0\powershell.exe" -NoProfile -NonInteractive -Command "$n=@('AppleAgxRenderAdmission.sys','AppleAgxRenderAdmissionUmd.dll','AppleAgxRenderAdmissionUmdArm64.dll','AppleAgxRenderAdmissionUmdX64.dll','AppleAgxRenderAdmissionUmd32.dll','AppleAgxRenderAdmission.arm64xwow.inf','appleagxrenderadmission.cat','AppleAgxOpenGL64.dll','nwd3d12_godotinit-arm64.exe'); $h=@('aa0725092de2eb8b93aea5d81ec921694e7271b9654fd9b5f0513dd755fd2760','c7a3235f39d973abf81c4696ca4f3b8f3189b8d5c534a930278a2bbf7bd41227','d07c3b0286fdab87b4921fd0bbf17b969f254bce165626b44b763c5b30198018','a96c46c49325751ff3041c5f2460c6e60c6164b91a36db9d41c4943e5a21544f','4d1b6205ea2fea789b046c54f2797ee7ad361a473ed37880fa979188024423e7','b7db5b97f1705942b04e1908304c97c27eb16cd0fe415567216b0bb806c48594','76922d533d4d906e5253a6561fbd97fefef3dd723abaa6ad36e70e1c2032a48f','efa63e31a5ce58c03a94649c1eeab3525654a5150049fbe058f7b2cefa11211a','84f8a6414d579d24c073229ee1669e64bde1af96e70ee9d975a92f1f70465af9'); $bad=0; for($i=0;$i -lt $n.Count;$i++){ $f=Join-Path $env:T $n[$i]; $g=(Get-FileHash -LiteralPath $f -Algorithm SHA256).Hash.ToLower(); $l=(Get-Item -LiteralPath $f).Length; if($g -eq $h[$i]){ 'S243 READBACK MATCH '+$n[$i]+' '+$l+' '+$g } else { 'S243 READBACK MISMATCH '+$n[$i]+' '+$l+' '+$g; $bad=1 } }; exit $bad" 2>&1
if errorlevel 1 (echo S243 DELIVER FAIL readback & exit /b 1)
echo S243 DELIVER COMPLETE
exit /b 0
