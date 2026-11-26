@echo off
echo APPS C1 CINEBENCH 2026 SINGLE (20 s) + UMD REFUSAL TRACE (2780): where does Error 0x88990015 come from
set T=C:\NWOAS\apps
> %T%\c1.cmd echo @echo off
>> %T%\c1.cmd echo set APPLE_AGX_UMD_TRACE_FILE=%T%\c1-umd.log
>> %T%\c1.cmd echo set APPLE_AGX_UMD_REFUSALS_ONLY=1
>> %T%\c1.cmd echo set APPLE_AGX_UMD_TRACE_SYNC=1
>> %T%\c1.cmd echo cd /d C:\NWOAS\cb26\app
>> %T%\c1.cmd echo Cinebench.exe g_CinebenchCpu1Test=true g_CinebenchMinimumTestDuration=20 ^> %T%\c1-out.txt 2^>^&1
>> %T%\c1.cmd echo echo done^> %T%\c1-done.txt
del /q %T%\c1-done.txt %T%\c1-out.txt %T%\c1-umd.log 2>nul
powershell -NoProfile -ExecutionPolicy Bypass -File C:\NWOAS\gpucov\usersess.ps1 -Name NWOAS-C1 -Cmd %T%\c1.cmd -Done %T%\c1-done.txt -Timeout 420
powershell -NoProfile -Command "$o=Get-Content C:\NWOAS\apps\c1-out.txt -EA 0; 'C1 out lines='+@($o).Count+' d2derr='+@($o -match '88990015').Count; $o | ?{ $_ -match 'CB |Error|pts' } | select -First 8 | %%{ ('C1 OUT '+$_).Substring(0,[Math]::Min(150,$_.Length+7)) }; if(Test-Path C:\NWOAS\apps\c1-umd.log){ $l=Get-Content C:\NWOAS\apps\c1-umd.log; 'C1 umd lines='+$l.Count; $l | %%{ $p=($_ -split ' '); $p[0]+' '+$p[1] } | group | sort Count -desc | select -First 30 | %%{ 'C1 N '+$_.Count+' '+$_.Name }; $l | ?{ $_ -match '^reject|set-error|removed' } | select -First 12 | %%{ ('C1 R '+($_ -replace ' pid=\d+ tid=\d+ session=1 qpc=\d+','')).Substring(0,[Math]::Min(200,$_.Length)) } } else { 'C1 NO UMD TRACE' }"
taskkill /f /im Cinebench.exe >nul 2>&1 && echo C1 KILLED LEFTOVER CINEBENCH
echo APPS C1 DONE
