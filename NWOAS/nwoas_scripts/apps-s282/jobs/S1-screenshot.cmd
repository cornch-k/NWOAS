@echo off
echo APPS S1 SCREENSHOT of the user's desktop (CopyFromScreen in the user session) -> C:\NWOAS\apps\screen.png
set T=C:\NWOAS\apps
> %T%\s1.ps1 echo Add-Type -AssemblyName System.Drawing,System.Windows.Forms
>> %T%\s1.ps1 echo $b=[Windows.Forms.SystemInformation]::VirtualScreen
>> %T%\s1.ps1 echo $bmp=New-Object Drawing.Bitmap $b.Width,$b.Height
>> %T%\s1.ps1 echo $g=[Drawing.Graphics]::FromImage($bmp); $g.CopyFromScreen($b.X,$b.Y,0,0,$bmp.Size)
>> %T%\s1.ps1 echo $bmp.Save('C:\NWOAS\apps\screen.png'); 'done' ^| Out-File C:\NWOAS\apps\s1-done.txt
> %T%\s1.cmd echo powershell -NoProfile -ExecutionPolicy Bypass -File %T%\s1.ps1
del /q %T%\screen.png %T%\s1-done.txt 2>nul
powershell -NoProfile -ExecutionPolicy Bypass -File C:\NWOAS\gpucov\usersess.ps1 -Name NWOAS-S1 -Cmd %T%\s1.cmd -Done %T%\s1-done.txt -Timeout 60
for %%F in (%T%\screen.png) do echo SHOT %%~zF
tasklist /fi "imagename eq Cinebench.exe" | findstr /i cinebench
echo APPS S1 DONE
