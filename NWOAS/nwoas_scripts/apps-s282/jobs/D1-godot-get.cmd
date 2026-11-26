@echo off
echo APPS D1 GODOT 4.7.2 GET: arm64 and win64 zips from the official GitHub release, sha512 check, signature, extract
set T=C:\NWOAS\apps\godot
if not exist %T% md %T%
cd /d %T%
for %%N in (Godot_v4.7.2-stable_windows_arm64.exe.zip Godot_v4.7.2-stable_win64.exe.zip) do if not exist %%N curl -s -S -L --max-time 900 -o %%N https://github.com/godotengine/godot/releases/download/4.7.2-stable/%%N
curl -s -S -L --max-time 60 -o SHA512-SUMS.txt https://github.com/godotengine/godot/releases/download/4.7.2-stable/SHA512-SUMS.txt
powershell -NoProfile -Command "foreach($n in 'Godot_v4.7.2-stable_windows_arm64.exe.zip','Godot_v4.7.2-stable_win64.exe.zip'){ $h=(Get-FileHash ('C:\NWOAS\apps\godot\'+$n) -Algorithm SHA512).Hash.ToLower(); $w=(Select-String -Path C:\NWOAS\apps\godot\SHA512-SUMS.txt -Pattern ([regex]::Escape($n)+'$')).Line; 'SHA512 '+$n+' match='+($w -and $w.StartsWith($h)) }"
for %%N in (Godot_v4.7.2-stable_windows_arm64.exe.zip Godot_v4.7.2-stable_win64.exe.zip) do tar -xf %%N
powershell -NoProfile -Command "gci C:\NWOAS\apps\godot\*.exe | %%{ $s=Get-AuthenticodeSignature $_.FullName; 'EXE '+$_.Name+' '+$_.Length+' sig='+$s.Status+' | '+$s.SignerCertificate.Subject }"
echo APPS D1 DONE
