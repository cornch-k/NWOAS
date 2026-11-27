@echo off
echo APPS D23 G12: nwd3d12_godotinit arm64 (2794) NWGI_DIAG_SWAP=0x1045 DUMP_TAG=all
set T=C:\NWOAS\apps\p54
copy /y C:\NWOAS\drop\agx-j274-2794\nwd3d12_godotinit-arm64.exe %T%\ >nul
if not exist %T%\g12-dump md %T%\g12-dump
icacls %T% /grant *S-1-5-32-545:(OI)(CI)M /T >nul
> %T%\g12.cmd echo @echo off
>> %T%\g12.cmd echo set APPLE_AGX_UMD_REFUSALS_ONLY=1
>> %T%\g12.cmd echo set APPLE_AGX_D3D12_DUMP_TAG=all
>> %T%\g12.cmd echo set APPLE_AGX_D3D12_SHADER_DUMP_DIR=%T%\g12-dump
>> %T%\g12.cmd echo set NWGI_DIAG_SWAP=0x1045
>> %T%\g12.cmd echo set APPLE_AGX_UMD_TRACE_FILE=%T%\g12-trace.log
>> %T%\g12.cmd echo %T%\nwd3d12_godotinit-arm64.exe --timeout 120 ^> %T%\g12.txt 2^>^&1
>> %T%\g12.cmd echo echo done^> %T%\g12-done.txt
del /q %T%\g12-done.txt %T%\g12.txt %T%\g12-trace.log 2>nul
powershell -NoProfile -ExecutionPolicy Bypass -File C:\NWOAS\gpucov\usersess.ps1 -Name NWOAS-D23 -Cmd %T%\g12.cmd -Done %T%\g12-done.txt -Timeout 180
findstr /c:"diag-swap" /c:"summary" %T%\g12.txt
echo ---- TRACE
findstr /b /c:"reject-" /c:"measure-d3d12-translate-dump" %T%\g12-trace.log | powershell -NoProfile -Command "$n=0; foreach($l in $input){ $n++; if($n -le 16){ ($l -replace ' pid=\d+ tid=\d+ session=1 qpc=\d+','') } }; 'LINES '+$n"
powershell -NoProfile -Command "$f=Get-ChildItem C:\NWOAS\apps\p54\g12-dump; 'DUMP FILES '+$f.Count+' BYTES '+(($f|Measure-Object Length -Sum).Sum)"
echo APPS D23 DONE
