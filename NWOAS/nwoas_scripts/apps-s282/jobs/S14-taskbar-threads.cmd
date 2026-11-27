@echo off
echo APPS S14 T1: taskbar window thread state in the frozen explorer (user session); T3: which Device Parameters values change in 5 s
set T=C:\NWOAS\apps\frozen-taskbar
> %T%\t1.cmd echo powershell -NoProfile -ExecutionPolicy Bypass -File %T%\t1.ps1
del /q %T%\t1.txt %T%\t1-done.txt 2>nul
powershell -NoProfile -ExecutionPolicy Bypass -File C:\NWOAS\gpucov\usersess.ps1 -Name NWOAS-S14 -Cmd %T%\t1.cmd -Done %T%\t1-done.txt -Timeout 90
type %T%\t1.txt
echo ---- T3
powershell -NoProfile -Command "$k='HKLM:\SYSTEM\CurrentControlSet\Enum\ACPI\APPL0002\0\Device Parameters'; function H(){ $h=@{}; $p=Get-ItemProperty $k; foreach($n in $p.PSObject.Properties.Name){ if($n -like 'PS*'){continue}; $v=$p.$n; $s=if($v -is [byte[]]){ [BitConverter]::ToString($v) } else { [string]$v }; $h[$n]=$s.GetHashCode().ToString()+':'+$s.Length }; $h }; $a=H; Start-Sleep 5; $b=H; 'VALUES '+$a.Count; foreach($n in $b.Keys){ if($a[$n] -ne $b[$n]){ 'CHANGED '+$n } }; $a2=H; Start-Sleep 1; $b2=H; $c=0; foreach($n in $b2.Keys){ if($a2[$n] -ne $b2[$n]){ $c++ } }; 'CHANGED_IN_1S '+$c"
echo APPS S14 DONE
