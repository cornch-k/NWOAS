@echo off
echo APPS D37 last godot out + processes
powershell -NoProfile -Command "Get-Content C:\NWOAS\apps\godot\d29-out.txt -TotalCount 30 | %%{ 'O '+$_ }; Get-Process Godot* -EA 0 | %%{ 'P '+$_.Name+' '+$_.Id+' cpu='+[int]$_.CPU }; Get-CimInstance Win32_VideoController | %%{ 'VC '+$_.DriverVersion+' '+$_.Status+' '+$_.CurrentHorizontalResolution+'x'+$_.CurrentVerticalResolution }"
echo APPS D37 DONE
