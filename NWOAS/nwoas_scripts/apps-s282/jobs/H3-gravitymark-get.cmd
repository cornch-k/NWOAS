@echo off
echo APPS H3 GRAVITYMARK 1.89 ARM64 GET: download msi from tellusim.com, signature, administrative extract (no system install), list scripts
set T=C:\NWOAS\apps
set Z=%T%\GravityMark_1.89_arm64.msi
if not exist %Z% curl -s -S -L --max-time 1500 -o %Z% https://tellusim.com/download/GravityMark_1.89_arm64.msi
echo CURL_RC %errorlevel%
for %%F in (%Z%) do echo SIZE %%~zF
powershell -NoProfile -Command "$s=Get-AuthenticodeSignature C:\NWOAS\apps\GravityMark_1.89_arm64.msi; 'SIG '+$s.Status+' | '+$s.SignerCertificate.Subject; 'SHA256 '+(Get-FileHash C:\NWOAS\apps\GravityMark_1.89_arm64.msi).Hash; if($s.Status -ne 'Valid'){ exit 3 }"
if errorlevel 3 (echo H3 STOP: not signed - not extracted & goto end)
if not exist %T%\gm msiexec /a %Z% /qn TARGETDIR=%T%\gm
echo MSI_RC %errorlevel%
powershell -NoProfile -Command "gci C:\NWOAS\apps\gm -Recurse -File | ?{ $_.Extension -in '.exe','.bat','.dll' } | select -First 40 | %%{ 'F '+$_.FullName.Substring(16)+' '+$_.Length }; gci C:\NWOAS\apps\gm -Recurse -Filter *.bat | select -First 3 | %%{ 'BAT '+$_.Name; Get-Content $_.FullName | select -First 12 | %%{ '  '+$_ } }"
:end
echo APPS H3 DONE
