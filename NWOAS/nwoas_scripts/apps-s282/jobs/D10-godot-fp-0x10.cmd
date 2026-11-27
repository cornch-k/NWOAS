@echo off
echo APPS D10 GODOT arm64 d3d12 forward_plus (2789) APPLE_AGX_D3D12_DIAG=0x10: 8 s run, frame size, state receipts
set T=C:\NWOAS\apps\godot
> %T%\d10.cmd echo @echo off
>> %T%\d10.cmd echo set APPLE_AGX_UMD_REFUSALS_ONLY=1
>> %T%\d10.cmd echo set APPLE_AGX_UMD_TRACE_FILE=%T%\d10-forward_plus-0x10.log
>> %T%\d10.cmd echo set APPLE_AGX_D3D12_DIAG=0x10
>> %T%\d10.cmd echo set NWGD_SHOT=%T%\d10-forward_plus-0x10.png
>> %T%\d10.cmd echo %T%\Godot_v4.7.2-stable_windows_arm64.exe --path %T%\proj --rendering-driver d3d12 --rendering-method forward_plus --resolution 1280x720 --disable-vsync ^> %T%\d10-out.txt 2^>^&1
>> %T%\d10.cmd echo echo done^> %T%\d10-done.txt
del /q %T%\d10-done.txt %T%\d10-forward_plus-0x10.png %T%\d10-forward_plus-0x10.log 2>nul
powershell -NoProfile -ExecutionPolicy Bypass -File C:\NWOAS\gpucov\usersess.ps1 -Name NWOAS-D10 -Cmd %T%\d10.cmd -Done %T%\d10-done.txt -Timeout 120
findstr /c:"NWGD frames" %T%\d10-out.txt
for %%F in (%T%\d10-forward_plus-0x10.png %T%\d10-forward_plus-0x10.log) do echo SIZE %%~nxF %%~zF
taskkill /f /im Godot_v4.7.2-stable_windows_arm64.exe >nul 2>&1 && echo D10 KILLED LEFTOVER
echo APPS D10 DONE
