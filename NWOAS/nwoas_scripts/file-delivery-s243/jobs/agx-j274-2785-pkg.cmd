@echo off
echo S243 DELIVER BEGIN 9 file(s) to C:\NWOAS\drop\agx-j274-2785
set "T=C:\NWOAS\drop\agx-j274-2785"
"%SystemRoot%\System32\WindowsPowerShell\v1.0\powershell.exe" -NoProfile -NonInteractive -Command "$ErrorActionPreference='Stop'; $p=$env:T; while($p){ if(Test-Path -LiteralPath $p){ $x=Get-Item -LiteralPath $p -Force; if(-not $x.PSIsContainer -or ($x.Attributes -band [IO.FileAttributes]::ReparsePoint)){ throw ('unsafe path component '+$p) } }; $p=Split-Path -Parent $p }; New-Item -ItemType Directory -Force -Path $env:T | Out-Null; 'S243 DIR READY '+$env:T" 2>&1
if errorlevel 1 (echo S243 DELIVER FAIL dir & exit /b 1)
"%~d0\NWGET243.EXE" 0 50535a737f587ab38c466b72c18c7f1b3f8825a47acdb3a6cdf116f000e7cc08 "%T%\AppleAgxRenderAdmission.sys" 2>&1
if errorlevel 1 (echo S243 DELIVER FAIL index 0 & exit /b 1)
"%~d0\NWGET243.EXE" 1 9c538962799479c9ddd829f7726aaedc69656949e8dd0623ac5af8d7910379a6 "%T%\AppleAgxRenderAdmissionUmd.dll" 2>&1
if errorlevel 1 (echo S243 DELIVER FAIL index 1 & exit /b 1)
"%~d0\NWGET243.EXE" 2 649517f7f054d63851bbbba1fe80fcadae7d7c7655df579042294c0fdf648e10 "%T%\AppleAgxRenderAdmissionUmdArm64.dll" 2>&1
if errorlevel 1 (echo S243 DELIVER FAIL index 2 & exit /b 1)
"%~d0\NWGET243.EXE" 3 5ef2f4fee0db419fb3484e47e680584e3a7d45aa4d20d1d5f7486ccbbce1a62a "%T%\AppleAgxRenderAdmissionUmdX64.dll" 2>&1
if errorlevel 1 (echo S243 DELIVER FAIL index 3 & exit /b 1)
"%~d0\NWGET243.EXE" 4 86578f717ed12eb49183b3342e663981822f1484584de49e8765ec5b4e909239 "%T%\AppleAgxRenderAdmissionUmd32.dll" 2>&1
if errorlevel 1 (echo S243 DELIVER FAIL index 4 & exit /b 1)
"%~d0\NWGET243.EXE" 5 261d43dfd857034ad62ae9d786a747d16a35a67aad54b79c5f4475fd3550bbcf "%T%\AppleAgxRenderAdmission.arm64xwow.inf" 2>&1
if errorlevel 1 (echo S243 DELIVER FAIL index 5 & exit /b 1)
"%~d0\NWGET243.EXE" 6 be4bb92389e857fd8e4b47d19555175b0f63315daddb1707b764ee2bbc81d230 "%T%\appleagxrenderadmission.cat" 2>&1
if errorlevel 1 (echo S243 DELIVER FAIL index 6 & exit /b 1)
"%~d0\NWGET243.EXE" 7 189db4132dfe6df05cfb8be2dab34256ad1584bd2dea343bbfe318f450742599 "%T%\AppleAgxOpenGL64.dll" 2>&1
if errorlevel 1 (echo S243 DELIVER FAIL index 7 & exit /b 1)
"%~d0\NWGET243.EXE" 8 452b9ce5184c1bc511cb2a06343bf0e2578aa9f1922b1f0437cd4bbebf953731 "%T%\nwgl_probe.exe" 2>&1
if errorlevel 1 (echo S243 DELIVER FAIL index 8 & exit /b 1)
"%SystemRoot%\System32\WindowsPowerShell\v1.0\powershell.exe" -NoProfile -NonInteractive -Command "$n=@('AppleAgxRenderAdmission.sys','AppleAgxRenderAdmissionUmd.dll','AppleAgxRenderAdmissionUmdArm64.dll','AppleAgxRenderAdmissionUmdX64.dll','AppleAgxRenderAdmissionUmd32.dll','AppleAgxRenderAdmission.arm64xwow.inf','appleagxrenderadmission.cat','AppleAgxOpenGL64.dll','nwgl_probe.exe'); $h=@('50535a737f587ab38c466b72c18c7f1b3f8825a47acdb3a6cdf116f000e7cc08','9c538962799479c9ddd829f7726aaedc69656949e8dd0623ac5af8d7910379a6','649517f7f054d63851bbbba1fe80fcadae7d7c7655df579042294c0fdf648e10','5ef2f4fee0db419fb3484e47e680584e3a7d45aa4d20d1d5f7486ccbbce1a62a','86578f717ed12eb49183b3342e663981822f1484584de49e8765ec5b4e909239','261d43dfd857034ad62ae9d786a747d16a35a67aad54b79c5f4475fd3550bbcf','be4bb92389e857fd8e4b47d19555175b0f63315daddb1707b764ee2bbc81d230','189db4132dfe6df05cfb8be2dab34256ad1584bd2dea343bbfe318f450742599','452b9ce5184c1bc511cb2a06343bf0e2578aa9f1922b1f0437cd4bbebf953731'); $bad=0; for($i=0;$i -lt $n.Count;$i++){ $f=Join-Path $env:T $n[$i]; $g=(Get-FileHash -LiteralPath $f -Algorithm SHA256).Hash.ToLower(); $l=(Get-Item -LiteralPath $f).Length; if($g -eq $h[$i]){ 'S243 READBACK MATCH '+$n[$i]+' '+$l+' '+$g } else { 'S243 READBACK MISMATCH '+$n[$i]+' '+$l+' '+$g; $bad=1 } }; exit $bad" 2>&1
if errorlevel 1 (echo S243 DELIVER FAIL readback & exit /b 1)
echo S243 DELIVER COMPLETE
exit /b 0
