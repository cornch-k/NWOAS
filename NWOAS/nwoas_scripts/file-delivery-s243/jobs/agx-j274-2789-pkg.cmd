@echo off
echo S243 DELIVER BEGIN 9 file(s) to C:\NWOAS\drop\agx-j274-2789
set "T=C:\NWOAS\drop\agx-j274-2789"
"%SystemRoot%\System32\WindowsPowerShell\v1.0\powershell.exe" -NoProfile -NonInteractive -Command "$ErrorActionPreference='Stop'; $p=$env:T; while($p){ if(Test-Path -LiteralPath $p){ $x=Get-Item -LiteralPath $p -Force; if(-not $x.PSIsContainer -or ($x.Attributes -band [IO.FileAttributes]::ReparsePoint)){ throw ('unsafe path component '+$p) } }; $p=Split-Path -Parent $p }; New-Item -ItemType Directory -Force -Path $env:T | Out-Null; 'S243 DIR READY '+$env:T" 2>&1
if errorlevel 1 (echo S243 DELIVER FAIL dir & exit /b 1)
"%~d0\NWGET243.EXE" 0 35cdf55ba2a81e5d311d82c97fc72328bbc0774641509b35c7ea3db1b8aab8fa "%T%\AppleAgxRenderAdmission.sys" 2>&1
if errorlevel 1 (echo S243 DELIVER FAIL index 0 & exit /b 1)
"%~d0\NWGET243.EXE" 1 1c39f3090bdf198df4d9367693477e31a4fa07098aad0f5f8728652426e6cfa9 "%T%\AppleAgxRenderAdmissionUmd.dll" 2>&1
if errorlevel 1 (echo S243 DELIVER FAIL index 1 & exit /b 1)
"%~d0\NWGET243.EXE" 2 a20915d40df5ff76079ad5138c5ee12f4d39da0b9f6ad328e4353c3effbc9bcf "%T%\AppleAgxRenderAdmissionUmdArm64.dll" 2>&1
if errorlevel 1 (echo S243 DELIVER FAIL index 2 & exit /b 1)
"%~d0\NWGET243.EXE" 3 b187092e213b820f551c989d2cba5349d16913b19a6e362e3ac8157433b2264c "%T%\AppleAgxRenderAdmissionUmdX64.dll" 2>&1
if errorlevel 1 (echo S243 DELIVER FAIL index 3 & exit /b 1)
"%~d0\NWGET243.EXE" 4 fe9f1df19bc83106ef85033d2b1c5640caf8f29009c1199d39294bb650a7ae57 "%T%\AppleAgxRenderAdmissionUmd32.dll" 2>&1
if errorlevel 1 (echo S243 DELIVER FAIL index 4 & exit /b 1)
"%~d0\NWGET243.EXE" 5 fe842690b165b93d4dbc353120483446cd73a41af9306559a493b20b0a9dcf57 "%T%\AppleAgxRenderAdmission.arm64xwow.inf" 2>&1
if errorlevel 1 (echo S243 DELIVER FAIL index 5 & exit /b 1)
"%~d0\NWGET243.EXE" 6 dc530a5236345f3f275bb5d35bdf09ebca978220ea871058cb72761626e91154 "%T%\appleagxrenderadmission.cat" 2>&1
if errorlevel 1 (echo S243 DELIVER FAIL index 6 & exit /b 1)
"%~d0\NWGET243.EXE" 7 ad57a6518fb7a1b2fab3d155ce9ab27807168b9f2316a0ce974d91a1a4eac656 "%T%\AppleAgxOpenGL64.dll" 2>&1
if errorlevel 1 (echo S243 DELIVER FAIL index 7 & exit /b 1)
"%~d0\NWGET243.EXE" 8 0cc588262475ef1c90746f31bf970a048dad529512f224be822bf7f7f949839b "%T%\nwd3d12_godotinit-arm64.exe" 2>&1
if errorlevel 1 (echo S243 DELIVER FAIL index 8 & exit /b 1)
"%SystemRoot%\System32\WindowsPowerShell\v1.0\powershell.exe" -NoProfile -NonInteractive -Command "$n=@('AppleAgxRenderAdmission.sys','AppleAgxRenderAdmissionUmd.dll','AppleAgxRenderAdmissionUmdArm64.dll','AppleAgxRenderAdmissionUmdX64.dll','AppleAgxRenderAdmissionUmd32.dll','AppleAgxRenderAdmission.arm64xwow.inf','appleagxrenderadmission.cat','AppleAgxOpenGL64.dll','nwd3d12_godotinit-arm64.exe'); $h=@('35cdf55ba2a81e5d311d82c97fc72328bbc0774641509b35c7ea3db1b8aab8fa','1c39f3090bdf198df4d9367693477e31a4fa07098aad0f5f8728652426e6cfa9','a20915d40df5ff76079ad5138c5ee12f4d39da0b9f6ad328e4353c3effbc9bcf','b187092e213b820f551c989d2cba5349d16913b19a6e362e3ac8157433b2264c','fe9f1df19bc83106ef85033d2b1c5640caf8f29009c1199d39294bb650a7ae57','fe842690b165b93d4dbc353120483446cd73a41af9306559a493b20b0a9dcf57','dc530a5236345f3f275bb5d35bdf09ebca978220ea871058cb72761626e91154','ad57a6518fb7a1b2fab3d155ce9ab27807168b9f2316a0ce974d91a1a4eac656','0cc588262475ef1c90746f31bf970a048dad529512f224be822bf7f7f949839b'); $bad=0; for($i=0;$i -lt $n.Count;$i++){ $f=Join-Path $env:T $n[$i]; $g=(Get-FileHash -LiteralPath $f -Algorithm SHA256).Hash.ToLower(); $l=(Get-Item -LiteralPath $f).Length; if($g -eq $h[$i]){ 'S243 READBACK MATCH '+$n[$i]+' '+$l+' '+$g } else { 'S243 READBACK MISMATCH '+$n[$i]+' '+$l+' '+$g; $bad=1 } }; exit $bad" 2>&1
if errorlevel 1 (echo S243 DELIVER FAIL readback & exit /b 1)
echo S243 DELIVER COMPLETE
exit /b 0
