@echo off
echo APPS G2 OPENGL ICD (2781) with MESA_GL_VERSION_OVERRIDE=4.6 MESA_GLSL_VERSION_OVERRIDE=460: nwgl_smoke.exe in the user session, UMD refusal trace, loaded GL modules
set T=C:\NWOAS\apps
> %T%\g1.cmd echo @echo off
>> %T%\g1.cmd echo set APPLE_AGX_UMD_TRACE_FILE=%T%\g1-umd.log
>> %T%\g1.cmd echo set APPLE_AGX_UMD_REFUSALS_ONLY=1
>> %T%\g1.cmd echo set MESA_GL_VERSION_OVERRIDE=4.6
>> %T%\g1.cmd echo set MESA_GLSL_VERSION_OVERRIDE=460
>> %T%\g1.cmd echo set MESA_DEBUG=1
>> %T%\g1.cmd echo C:\NWOAS\drop\agx-j274-2781\nwgl_smoke.exe ^> %T%\g1-smoke.txt 2^>^&1
>> %T%\g1.cmd echo echo smoke_rc=%%errorlevel%%^>^> %T%\g1-smoke.txt
>> %T%\g1.cmd echo echo done^> %T%\g1-done.txt
del /q %T%\g1-done.txt %T%\g1-smoke.txt %T%\g1-info.txt %T%\g1-umd.log 2>nul
powershell -NoProfile -ExecutionPolicy Bypass -File C:\NWOAS\gpucov\usersess.ps1 -Name NWOAS-G2 -Cmd %T%\g1.cmd -Done %T%\g1-done.txt -Timeout 240
echo ---- SMOKE
type %T%\g1-smoke.txt
powershell -NoProfile -Command "if(Test-Path C:\NWOAS\apps\g1-umd.log){ $l=Get-Content C:\NWOAS\apps\g1-umd.log; 'G1 umd lines='+$l.Count; $l | ?{ $_ -match '^reject|set-error' } | select -First 10 | %%{ 'G1 R '+($_ -replace ' pid=\d+ tid=\d+ session=1 qpc=\d+','') } } else { 'G1 NO UMD TRACE' }; "
echo APPS G2 DONE
