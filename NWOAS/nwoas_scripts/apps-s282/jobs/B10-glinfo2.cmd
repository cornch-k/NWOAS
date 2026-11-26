@echo off
echo APPS B10 GL INFO v2 (real window, core profiles, Blender extensions): which OpenGL answers in the user session (ARM64 PowerShell), strings and loaded modules
set T=C:\NWOAS\apps
> %T%\b7.cmd echo @echo off
>> %T%\b7.cmd echo powershell -NoProfile -ExecutionPolicy Bypass -File %T%\glinfo2.ps1 ^> %T%\b7-out.txt 2^>^&1
>> %T%\b7.cmd echo echo done^> %T%\b7-done.txt
del /q %T%\b7-done.txt %T%\b7-out.txt 2>nul
powershell -NoProfile -ExecutionPolicy Bypass -File C:\NWOAS\gpucov\usersess.ps1 -Name NWOAS-B10 -Cmd %T%\b7.cmd -Done %T%\b7-done.txt -Timeout 120
type %T%\b7-out.txt
echo APPS B10 DONE
