@echo off
echo APPS S12 save the frozen-taskbar state: explorer.exe minidump (comsvcs), dwm/explorer thread and module facts, D3D devices
set T=C:\NWOAS\apps\frozen-taskbar
if not exist %T% md %T%
powershell -NoProfile -Command "$p=Get-Process explorer | sort StartTime | select -First 1; 'EXPLORER pid='+$p.Id+' ws_mb='+[int]($p.WS/1MB)+' threads='+$p.Threads.Count+' handles='+$p.HandleCount; $w=$p.Threads | group WaitReason | sort Count -desc | %%{ $_.Name+'='+$_.Count }; 'WAIT '+($w -join ' '); $m=$p.Modules | ?{ $_.ModuleName -match 'AppleAgx|d3d1|dcomp|dxgi|Taskbar|twinui|Windows.UI.Xaml|CoreMessaging|dwmapi' } | %%{ $_.ModuleName }; 'MODS '+($m -join ' '); rundll32.exe C:\Windows\System32\comsvcs.dll, MiniDump $p.Id C:\NWOAS\apps\frozen-taskbar\explorer.dmp full; Start-Sleep 2; $f=Get-Item C:\NWOAS\apps\frozen-taskbar\explorer.dmp -EA 0; if($f){ 'DUMP bytes='+$f.Length } else { 'DUMP FAILED' }"
powershell -NoProfile -Command "$k='HKLM:\SYSTEM\CurrentControlSet\Enum\ACPI\APPL0002\0\Device Parameters'; $p=Get-ItemProperty $k; foreach($n in 'Wom1GpuFault','Wom1GpuReset','NwResetDisplay','Wom1StartStage'){ $v=$p.$n; if($v -is [byte[]]){ 'HEX '+$n+' '+(($v | %%{ $_.ToString('x2') }) -join '') } }" > %T%\receipts.txt
for %%F in (%T%\receipts.txt) do echo RECEIPTS %%~zF
echo APPS S12 DONE
