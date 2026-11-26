@echo off
echo S243 DELIVER BEGIN 9 file(s) to C:\NWOAS\drop\agx-j274-2783
set "T=C:\NWOAS\drop\agx-j274-2783"
"%SystemRoot%\System32\WindowsPowerShell\v1.0\powershell.exe" -NoProfile -NonInteractive -Command "$ErrorActionPreference='Stop'; $p=$env:T; while($p){ if(Test-Path -LiteralPath $p){ $x=Get-Item -LiteralPath $p -Force; if(-not $x.PSIsContainer -or ($x.Attributes -band [IO.FileAttributes]::ReparsePoint)){ throw ('unsafe path component '+$p) } }; $p=Split-Path -Parent $p }; New-Item -ItemType Directory -Force -Path $env:T | Out-Null; 'S243 DIR READY '+$env:T" 2>&1
if errorlevel 1 (echo S243 DELIVER FAIL dir & exit /b 1)
"%~d0\NWGET243.EXE" 0 8cfce4c27968c02bbc376d680438b2bd7e4c6514d035cffcb986ae6674160e43 "%T%\AppleAgxRenderAdmission.sys" 2>&1
if errorlevel 1 (echo S243 DELIVER FAIL index 0 & exit /b 1)
"%~d0\NWGET243.EXE" 1 7d8b310d0f405033e2fb06f4e742d201906c4c13d64234daca537ded923d4633 "%T%\AppleAgxRenderAdmissionUmd.dll" 2>&1
if errorlevel 1 (echo S243 DELIVER FAIL index 1 & exit /b 1)
"%~d0\NWGET243.EXE" 2 b31adc1f3a753fd001e96c99370bb1a0c2c960c89cdd6fd3cc1cba392d65f464 "%T%\AppleAgxRenderAdmissionUmdArm64.dll" 2>&1
if errorlevel 1 (echo S243 DELIVER FAIL index 2 & exit /b 1)
"%~d0\NWGET243.EXE" 3 77071b471a89a0f495eb21a8bf13912ddc6fc8cfde51366f445627601c01b911 "%T%\AppleAgxRenderAdmissionUmdX64.dll" 2>&1
if errorlevel 1 (echo S243 DELIVER FAIL index 3 & exit /b 1)
"%~d0\NWGET243.EXE" 4 cfdbd01ac31075a80aad5aa8bb43f805597d4c5d87d11fd7a717445a45be10bf "%T%\AppleAgxRenderAdmissionUmd32.dll" 2>&1
if errorlevel 1 (echo S243 DELIVER FAIL index 4 & exit /b 1)
"%~d0\NWGET243.EXE" 5 4bc352fa01794e66b4f83476d0b19bddab5b7017c83dfeb134f4e000cf926f1b "%T%\AppleAgxRenderAdmission.arm64xwow.inf" 2>&1
if errorlevel 1 (echo S243 DELIVER FAIL index 5 & exit /b 1)
"%~d0\NWGET243.EXE" 6 e06217bc365ffba26bcf92248593d4d20b0c4ea3ebf2d3a360222584ac9404dc "%T%\appleagxrenderadmission.cat" 2>&1
if errorlevel 1 (echo S243 DELIVER FAIL index 6 & exit /b 1)
"%~d0\NWGET243.EXE" 7 595a7b7a70f97be087c552c6da2e6578976e426a0aedea765dc900c4a49ffdb4 "%T%\AppleAgxOpenGL64.dll" 2>&1
if errorlevel 1 (echo S243 DELIVER FAIL index 7 & exit /b 1)
"%~d0\NWGET243.EXE" 8 cd92ca0c15401fafa9fd6fbf28d6c05d6486ff4bbe674377a1a0e73e8d3ff04f "%T%\nwgl_probe.exe" 2>&1
if errorlevel 1 (echo S243 DELIVER FAIL index 8 & exit /b 1)
"%SystemRoot%\System32\WindowsPowerShell\v1.0\powershell.exe" -NoProfile -NonInteractive -Command "$n=@('AppleAgxRenderAdmission.sys','AppleAgxRenderAdmissionUmd.dll','AppleAgxRenderAdmissionUmdArm64.dll','AppleAgxRenderAdmissionUmdX64.dll','AppleAgxRenderAdmissionUmd32.dll','AppleAgxRenderAdmission.arm64xwow.inf','appleagxrenderadmission.cat','AppleAgxOpenGL64.dll','nwgl_probe.exe'); $h=@('8cfce4c27968c02bbc376d680438b2bd7e4c6514d035cffcb986ae6674160e43','7d8b310d0f405033e2fb06f4e742d201906c4c13d64234daca537ded923d4633','b31adc1f3a753fd001e96c99370bb1a0c2c960c89cdd6fd3cc1cba392d65f464','77071b471a89a0f495eb21a8bf13912ddc6fc8cfde51366f445627601c01b911','cfdbd01ac31075a80aad5aa8bb43f805597d4c5d87d11fd7a717445a45be10bf','4bc352fa01794e66b4f83476d0b19bddab5b7017c83dfeb134f4e000cf926f1b','e06217bc365ffba26bcf92248593d4d20b0c4ea3ebf2d3a360222584ac9404dc','595a7b7a70f97be087c552c6da2e6578976e426a0aedea765dc900c4a49ffdb4','cd92ca0c15401fafa9fd6fbf28d6c05d6486ff4bbe674377a1a0e73e8d3ff04f'); $bad=0; for($i=0;$i -lt $n.Count;$i++){ $f=Join-Path $env:T $n[$i]; $g=(Get-FileHash -LiteralPath $f -Algorithm SHA256).Hash.ToLower(); $l=(Get-Item -LiteralPath $f).Length; if($g -eq $h[$i]){ 'S243 READBACK MATCH '+$n[$i]+' '+$l+' '+$g } else { 'S243 READBACK MISMATCH '+$n[$i]+' '+$l+' '+$g; $bad=1 } }; exit $bad" 2>&1
if errorlevel 1 (echo S243 DELIVER FAIL readback & exit /b 1)
echo S243 DELIVER COMPLETE
exit /b 0
