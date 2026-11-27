@echo off
echo APPS D27 G15p: nwd3d12_godotinit arm64 (2795) with DIAG=0x8000, asahi-draw receipts
set T=C:\NWOAS\apps\p54
> %T%\g15p.cmd echo @echo off
>> %T%\g15p.cmd echo set APPLE_AGX_UMD_REFUSALS_ONLY=1
>> %T%\g15p.cmd echo set APPLE_AGX_D3D12_DIAG=0x8000
>> %T%\g15p.cmd echo set APPLE_AGX_UMD_TRACE_FILE=%T%\g15p-trace.log
>> %T%\g15p.cmd echo %T%\nwd3d12_godotinit-arm64.exe --timeout 300 ^> %T%\g15p.txt 2^>^&1
>> %T%\g15p.cmd echo echo done^> %T%\g15p-done.txt
del /q %T%\g15p-done.txt %T%\g15p.txt %T%\g15p-trace.log 2>nul
powershell -NoProfile -ExecutionPolicy Bypass -File C:\NWOAS\gpucov\usersess.ps1 -Name NWOAS-D27 -Cmd %T%\g15p.cmd -Done %T%\g15p-done.txt -Timeout 360
findstr /c:"summary" %T%\g15p.txt
findstr /b /c:"measure-d3d12-asahi-draw" %T%\g15p-trace.log | powershell -NoProfile -Command "$h=@{}; $n=0; foreach($l in $input){ $n++; $t=($l -replace '^.* qpc=\d+ ',''); if(-not $h.ContainsKey($t)){ $h[$t]=1; if($h.Count -le 40){ 'AD '+$t } } }; 'ADLINES '+$n+' DISTINCT '+$h.Count"
echo APPS D27 DONE
