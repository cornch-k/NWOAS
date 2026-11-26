@echo off
echo APPS A5 D3D12 WORKLOADS (2780): nwgpuprobe18 arm64 + x64: tex ui interop present (no 16384 RT step), result lines only
set D=C:\NWOAS\gpucov
set T=C:\NWOAS\apps
> %T%\a5.cmd echo @echo off
>> %T%\a5.cmd echo %D%\nwgpuprobe18-arm64.exe tex ui interop present ^> %T%\a5-arm64.txt 2^>^&1
>> %T%\a5.cmd echo %D%\nwgpuprobe18-x64.exe tex ui interop present ^> %T%\a5-x64.txt 2^>^&1
>> %T%\a5.cmd echo echo done^> %T%\a5-done.txt
del /q %T%\a5-done.txt %T%\a5-arm64.txt %T%\a5-x64.txt 2>nul
powershell -NoProfile -ExecutionPolicy Bypass -File %D%\usersess.ps1 -Name NWOAS-A5 -Cmd %T%\a5.cmd -Done %T%\a5-done.txt -Timeout 400
powershell -NoProfile -Command "foreach($a in 'arm64','x64'){ $f='C:\NWOAS\apps\a5-'+$a+'.txt'; if(!(Test-Path $f)){ 'A5 '+$a+' NO OUTPUT'; continue }; $l=Get-Content $f; 'A5 '+$a+' lines='+$l.Count+' PASS='+@($l -match 'result=PASS').Count+' FAIL='+@($l -match 'result=FAIL').Count+' SKIP='+@($l -match 'result=SKIP').Count; $l | ?{ $_ -match 'FAIL|removed_reason| end|hr=0x8' } | select -First 45 | %%{ 'A5 '+$a+' '+$_ } }"
echo APPS A5 DONE
