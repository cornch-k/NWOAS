@echo off
echo APPS M2 margin experiment OFF: delete Wom1PoolAdmitMarginMiB (back to the default 256); effective after the Windows restart
reg delete "HKLM\SYSTEM\CurrentControlSet\Enum\ACPI\APPL0002\0\Device Parameters" /v Wom1PoolAdmitMarginMiB /f
reg query "HKLM\SYSTEM\CurrentControlSet\Enum\ACPI\APPL0002\0\Device Parameters" /v Wom1PoolAdmitMarginMiB
echo APPS M2 DONE
