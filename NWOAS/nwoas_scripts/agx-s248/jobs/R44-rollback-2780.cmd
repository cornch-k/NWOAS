@echo off
echo S282 R44 ROLLBACK 2781 -^> 2780: delete every appleagxrenderadmission.arm64x(wow).inf package with /uninstall, install 2780 from C:\NWOAS\dropgx-j274-2780
if not exist C:\NWOAS\dropgx-j274-2780\AppleAgxRenderAdmission.sys (echo S282 R44 ABORT 2780 files missing - nothing changed & exit /b 1)
powershell -NoProfile -Command "$o=(pnputil /enum-drivers) -join \"`n\"; foreach($b in ($o -split \"`n`n\")){ if($b -match 'appleagxrenderadmission\.arm64x(wow)?\.inf' -and $b -match '(oem\d+\.inf)'){ 'R44 DELETE '+$Matches[1]; pnputil /delete-driver $Matches[1] /uninstall /force } }"
reg delete "HKLM\SYSTEM\CurrentControlSet\Enum\ACPI\APPL0002\0\Device Parameters" /v Wom1PoolCpuVisibleTopDown /f >nul 2>&1
reg add "HKLM\SYSTEM\CurrentControlSet\Enum\ACPI\APPL0002\0\Device Parameters" /v NwSoftPoolCached /t REG_DWORD /d 1 /f
reg add "HKLM\SYSTEM\CurrentControlSet\Enum\ACPI\APPL0002\0\Device Parameters" /v NwSoftOverlay /t REG_DWORD /d 0 /f
reg add "HKLM\SYSTEM\CurrentControlSet\Enum\ACPI\APPL0002\0\Device Parameters" /v G3Armed /t REG_DWORD /d 1 /f
cd /d C:\NWOAS\drop\agx-j274-2780
pnputil /add-driver AppleAgxRenderAdmission.arm64xwow.inf /install
echo S282 R44 PNPUTIL EXIT %ERRORLEVEL%
ping -n 21 127.0.0.1 >nul
powershell -NoProfile -Command "$d=Get-PnpDevice -InstanceId 'ACPI\APPL0002\0'; 'DEV1 '+$d.Status+' '+$d.Problem; Get-CimInstance Win32_VideoController | ForEach-Object { 'VC '+$_.Name+' | '+$_.DriverVersion+' | '+$_.Status }; $f='C:\Windows\SysWOW64\AppleAgxRenderAdmissionUmd32.dll'; if(Test-Path $f){ 'R44 SYSWOW64 Umd32 '+(Get-FileHash $f).Hash.ToLower() } else { 'R44 SYSWOW64 Umd32 MISSING' }"
echo S282 R44 NOTE: VC must read 30.0.2780.0; restart Windows (W4) before judging - DWM keeps the old UMD mapped until then.
echo S282 R44 DONE
exit /b 0
