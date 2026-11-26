@echo off
echo APPS M1 margin experiment ON: Wom1PoolAdmitMarginMiB=64 (default 256); effective after the Windows restart
reg add "HKLM\SYSTEM\CurrentControlSet\Enum\ACPI\APPL0002\0\Device Parameters" /v Wom1PoolAdmitMarginMiB /t REG_DWORD /d 64 /f
echo APPS M1 DONE
