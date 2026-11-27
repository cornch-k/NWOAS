@echo off
echo S243 DELIVER BEGIN 9 file(s) to C:\NWOAS\drop\agx-j274-2788
set "T=C:\NWOAS\drop\agx-j274-2788"
"%SystemRoot%\System32\WindowsPowerShell\v1.0\powershell.exe" -NoProfile -NonInteractive -Command "$ErrorActionPreference='Stop'; $p=$env:T; while($p){ if(Test-Path -LiteralPath $p){ $x=Get-Item -LiteralPath $p -Force; if(-not $x.PSIsContainer -or ($x.Attributes -band [IO.FileAttributes]::ReparsePoint)){ throw ('unsafe path component '+$p) } }; $p=Split-Path -Parent $p }; New-Item -ItemType Directory -Force -Path $env:T | Out-Null; 'S243 DIR READY '+$env:T" 2>&1
if errorlevel 1 (echo S243 DELIVER FAIL dir & exit /b 1)
"%~d0\NWGET243.EXE" 0 028b6a396dbbe147708c86c7bffccdd40038e1a257a9d6a836aff973e8941a26 "%T%\AppleAgxRenderAdmission.sys" 2>&1
if errorlevel 1 (echo S243 DELIVER FAIL index 0 & exit /b 1)
"%~d0\NWGET243.EXE" 1 cc9f5c652e560f5b7cee55079dee7037e8815fe7300ce035e8a407d542fca5fd "%T%\AppleAgxRenderAdmissionUmd.dll" 2>&1
if errorlevel 1 (echo S243 DELIVER FAIL index 1 & exit /b 1)
"%~d0\NWGET243.EXE" 2 1d515a340a979d21745463f75fe6b4edea1c16a65e15310286496a4601e9b950 "%T%\AppleAgxRenderAdmissionUmdArm64.dll" 2>&1
if errorlevel 1 (echo S243 DELIVER FAIL index 2 & exit /b 1)
"%~d0\NWGET243.EXE" 3 d6c16ad3185dd6832ff4d39af0a02026a57a48bd673acde65623c50c59ca4986 "%T%\AppleAgxRenderAdmissionUmdX64.dll" 2>&1
if errorlevel 1 (echo S243 DELIVER FAIL index 3 & exit /b 1)
"%~d0\NWGET243.EXE" 4 60044af42ab868f6da55f3d91efd684bd6abef870a48490a70e194c1007c439d "%T%\AppleAgxRenderAdmissionUmd32.dll" 2>&1
if errorlevel 1 (echo S243 DELIVER FAIL index 4 & exit /b 1)
"%~d0\NWGET243.EXE" 5 9c390a0e81e5674c1ab55e07478b00663d816b1f13bd2bc263d4c4ae36e229aa "%T%\AppleAgxRenderAdmission.arm64xwow.inf" 2>&1
if errorlevel 1 (echo S243 DELIVER FAIL index 5 & exit /b 1)
"%~d0\NWGET243.EXE" 6 9e3b8b8aacb600dc67a87cf3b0da4835b0fb721d849a8e17ce0ce0e9a6ca2f68 "%T%\appleagxrenderadmission.cat" 2>&1
if errorlevel 1 (echo S243 DELIVER FAIL index 6 & exit /b 1)
"%~d0\NWGET243.EXE" 7 8bb0bbc72f2401402feba894df5bb2abdd25d4e21d380310bb668f149460bffd "%T%\AppleAgxOpenGL64.dll" 2>&1
if errorlevel 1 (echo S243 DELIVER FAIL index 7 & exit /b 1)
"%~d0\NWGET243.EXE" 8 0c1ad87e5e62ddd29531ed68d6cf618230c286c9bd4c60f931e444d14cc57e3f "%T%\nwd3d12_godotinit-arm64.exe" 2>&1
if errorlevel 1 (echo S243 DELIVER FAIL index 8 & exit /b 1)
"%SystemRoot%\System32\WindowsPowerShell\v1.0\powershell.exe" -NoProfile -NonInteractive -Command "$n=@('AppleAgxRenderAdmission.sys','AppleAgxRenderAdmissionUmd.dll','AppleAgxRenderAdmissionUmdArm64.dll','AppleAgxRenderAdmissionUmdX64.dll','AppleAgxRenderAdmissionUmd32.dll','AppleAgxRenderAdmission.arm64xwow.inf','appleagxrenderadmission.cat','AppleAgxOpenGL64.dll','nwd3d12_godotinit-arm64.exe'); $h=@('028b6a396dbbe147708c86c7bffccdd40038e1a257a9d6a836aff973e8941a26','cc9f5c652e560f5b7cee55079dee7037e8815fe7300ce035e8a407d542fca5fd','1d515a340a979d21745463f75fe6b4edea1c16a65e15310286496a4601e9b950','d6c16ad3185dd6832ff4d39af0a02026a57a48bd673acde65623c50c59ca4986','60044af42ab868f6da55f3d91efd684bd6abef870a48490a70e194c1007c439d','9c390a0e81e5674c1ab55e07478b00663d816b1f13bd2bc263d4c4ae36e229aa','9e3b8b8aacb600dc67a87cf3b0da4835b0fb721d849a8e17ce0ce0e9a6ca2f68','8bb0bbc72f2401402feba894df5bb2abdd25d4e21d380310bb668f149460bffd','0c1ad87e5e62ddd29531ed68d6cf618230c286c9bd4c60f931e444d14cc57e3f'); $bad=0; for($i=0;$i -lt $n.Count;$i++){ $f=Join-Path $env:T $n[$i]; $g=(Get-FileHash -LiteralPath $f -Algorithm SHA256).Hash.ToLower(); $l=(Get-Item -LiteralPath $f).Length; if($g -eq $h[$i]){ 'S243 READBACK MATCH '+$n[$i]+' '+$l+' '+$g } else { 'S243 READBACK MISMATCH '+$n[$i]+' '+$l+' '+$g; $bad=1 } }; exit $bad" 2>&1
if errorlevel 1 (echo S243 DELIVER FAIL readback & exit /b 1)
echo S243 DELIVER COMPLETE
exit /b 0
