@echo off
echo APPS M3 display power cycle from the user session (monitor off 3 s, then on)
> C:\NWOAS\apps\m3.ps1 echo Add-Type 'using System;using System.Runtime.InteropServices;public class M3{[DllImport("user32.dll")]public static extern IntPtr SendMessageTimeout(IntPtr h,uint m,IntPtr w,IntPtr l,uint f,uint t,out IntPtr r);[DllImport("user32.dll")]public static extern void mouse_event(uint f,uint x,uint y,uint d,UIntPtr e);}'
>> C:\NWOAS\apps\m3.ps1 echo $r=[IntPtr]::Zero
>> C:\NWOAS\apps\m3.ps1 echo [void][M3]::SendMessageTimeout([IntPtr]0xffff,0x112,[IntPtr]0xF170,[IntPtr]2,2,2000,[ref]$r)
>> C:\NWOAS\apps\m3.ps1 echo Start-Sleep 4
>> C:\NWOAS\apps\m3.ps1 echo [void][M3]::SendMessageTimeout([IntPtr]0xffff,0x112,[IntPtr]0xF170,[IntPtr](-1),2,2000,[ref]$r)
>> C:\NWOAS\apps\m3.ps1 echo [M3]::mouse_event(1,2,2,0,[UIntPtr]::Zero); Start-Sleep -Milliseconds 300; [M3]::mouse_event(1,0,0,0,[UIntPtr]::Zero)
>> C:\NWOAS\apps\m3.ps1 echo 'done' ^| Out-File C:\NWOAS\apps\m3-done.txt
> C:\NWOAS\apps\m3.cmd echo powershell -NoProfile -ExecutionPolicy Bypass -File C:\NWOAS\apps\m3.ps1
del /q C:\NWOAS\apps\m3-done.txt 2>nul
powershell -NoProfile -ExecutionPolicy Bypass -File C:\NWOAS\gpucov\usersess.ps1 -Name NWOAS-M3 -Cmd C:\NWOAS\apps\m3.cmd -Done C:\NWOAS\apps\m3-done.txt -Timeout 40
echo APPS M3 DONE
