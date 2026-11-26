@echo off
echo APPS B8 GL INFO + FULL UMD TRACE: which OpenGL answers in the user session (ARM64 PowerShell), strings and loaded modules
set T=C:\NWOAS\apps
> %T%\b7.cmd echo @echo off
>> %T%\b7.cmd echo set APPLE_AGX_UMD_TRACE_FILE=%T%\b8-umd.log
>> %T%\b7.cmd echo set APPLE_AGX_UMD_TRACE_SYNC=1
>> %T%\b7.cmd echo powershell -NoProfile -ExecutionPolicy Bypass -File %T%\glinfo.ps1 ^> %T%\b7-out.txt 2^>^&1
>> %T%\b7.cmd echo echo done^> %T%\b7-done.txt
del /q %T%\b8-umd.log %T%\b7-done.txt %T%\b7-out.txt 2>nul
powershell -NoProfile -ExecutionPolicy Bypass -File C:\NWOAS\gpucov\usersess.ps1 -Name NWOAS-B8 -Cmd %T%\b7.cmd -Done %T%\b7-done.txt -Timeout 120
type %T%\b7-out.txt
powershell -NoProfile -Command "$l=Get-Content C:\NWOAS\apps\b8-umd.log; 'B8 umd lines='+$l.Count; $l | %%{ ($_ -split ' ')[0] } | group | sort Count -desc | select -First 40 | %%{ 'B8 N '+$_.Count+' '+$_.Name }; $l | ?{ $_ -notmatch 'hr=0x0000000[01]' } | select -First 30 | %%{ ('B8 E '+$_).Substring(0,[Math]::Min(190,$_.Length+5)) }; $l | select -Last 14 | %%{ ('B8 T '+$_).Substring(0,[Math]::Min(190,$_.Length+5)) }"
echo APPS B8 DONE
