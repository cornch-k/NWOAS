Add-Type @'
using System;using System.Runtime.InteropServices;
public static class W{
[DllImport("user32.dll",CharSet=CharSet.Unicode)]public static extern IntPtr FindWindow(string c,string n);
[DllImport("user32.dll",CharSet=CharSet.Unicode)]public static extern IntPtr FindWindowEx(IntPtr p,IntPtr a,string c,string n);
[DllImport("user32.dll")]public static extern uint GetWindowThreadProcessId(IntPtr h,out uint pid);
[DllImport("user32.dll")]public static extern bool IsHungAppWindow(IntPtr h);
[DllImport("user32.dll")]public static extern IntPtr SendMessageTimeout(IntPtr h,uint m,IntPtr w,IntPtr l,uint f,uint t,out IntPtr r);}
'@
$o=@();$tray=[W]::FindWindow('Shell_TrayWnd',$null);$xp=0;$ttid=[W]::GetWindowThreadProcessId($tray,[ref]$xp);$r=[IntPtr]::Zero
$ok=[W]::SendMessageTimeout($tray,0,[IntPtr]::Zero,[IntPtr]::Zero,2,3000,[ref]$r);$o+="TRAY tid=$ttid pid=$xp hung=$([W]::IsHungAppWindow($tray)) smto=$ok"
$br=[W]::FindWindowEx($tray,[IntPtr]::Zero,'Windows.UI.Composition.DesktopWindowContentBridge',$null);$x2=0;$btid=[W]::GetWindowThreadProcessId($br,[ref]$x2);$o+="BRIDGE hwnd=$br tid=$btid"
$p=Get-Process -Id $xp;$mods=@($p.Modules|%{,@($_.ModuleName,[int64]$_.BaseAddress,[int64]$_.ModuleMemorySize)})
function M($a){$a=[int64]$a;foreach($m in $mods){if($a -ge $m[1] -and $a -lt $m[1]+$m[2]){return $m[0]}};'?'}
$t1=@{};$p.Threads|%{$t1[$_.Id]=$_.TotalProcessorTime.TotalMilliseconds};Start-Sleep 5;$p=Get-Process -Id $xp
$rows=$p.Threads|%{[pscustomobject]@{id=$_.Id;d=[int]($_.TotalProcessorTime.TotalMilliseconds-$t1[$_.Id]);tot=[int]$_.TotalProcessorTime.TotalSeconds;st="$($_.ThreadState)/$(try{$_.WaitReason}catch{''})";m=(M $_.StartAddress)}}
$rows|sort d -desc|select -First 10|%{$o+="THR $($_.id) d5s_ms=$($_.d) tot_s=$($_.tot) $($_.st) start=$($_.m)"}
$rows|?{$_.id -eq $ttid -or $_.id -eq $btid}|%{$o+="KEY $($_.id) d5s_ms=$($_.d) $($_.st) start=$($_.m)"}
$rows|group m|%{$o+="BYMOD $($_.Name) n=$($_.Count) tot_s=$(($_.Group|measure tot -Sum).Sum)"}
$o|Out-File C:\NWOAS\apps\frozen-taskbar\t1.txt -Encoding ascii
'done'|Out-File C:\NWOAS\apps\frozen-taskbar\t1-done.txt
