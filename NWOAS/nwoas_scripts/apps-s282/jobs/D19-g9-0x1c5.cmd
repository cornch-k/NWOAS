@echo off
echo APPS D19 G9: nwd3d12_godotinit arm64 (2792) NWGI_DIAG_SWAP=0x1c5
set T=C:\NWOAS\apps\p54
copy /y C:\NWOAS\drop\agx-j274-2792\nwd3d12_godotinit-arm64.exe %T%\ >nul
> %T%\g9.cmd echo @echo off
>> %T%\g9.cmd echo set APPLE_AGX_UMD_REFUSALS_ONLY=1
>> %T%\g9.cmd echo set NWGI_DIAG_SWAP=0x1c5
>> %T%\g9.cmd echo set APPLE_AGX_UMD_TRACE_FILE=%T%\g9-trace.log
>> %T%\g9.cmd echo %T%\nwd3d12_godotinit-arm64.exe --timeout 120 ^> %T%\g9.txt 2^>^&1
>> %T%\g9.cmd echo echo done^> %T%\g9-done.txt
del /q %T%\g9-done.txt %T%\g9.txt %T%\g9-trace.log 2>nul
powershell -NoProfile -ExecutionPolicy Bypass -File C:\NWOAS\gpucov\usersess.ps1 -Name NWOAS-D19 -Cmd %T%\g9.cmd -Done %T%\g9-done.txt -Timeout 180
type %T%\g9.txt
echo ---- TRACE
findstr /b /c:"reject-" /c:"measure-d3d12-pso-state" /c:"measure-d3d12-draw hr=0x80004001" /c:"measure-d3d12-graphics-shader hr=0x80004001" /c:"measure-d3d12-graphics-shader-slots hr=0x80004001" %T%\g9-trace.log | powershell -NoProfile -Command "$n=0; foreach($l in $input){ $n++; if($n -le 24){ ($l -replace ' pid=\d+ tid=\d+ session=1 qpc=\d+','') } }; 'LINES '+$n"
echo APPS D19 DONE
