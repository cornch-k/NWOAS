@echo off
echo APPS H1 UNIGINE HEAVEN 4.0 GET: download from assets.unigine.com, signature, silent install to C:\NWOAS\apps\heaven
set T=C:\NWOAS\apps
set Z=%T%\Unigine_Heaven-4.0.exe
if not exist %Z% curl -s -S -L --max-time 1500 -o %Z% https://assets.unigine.com/d/Unigine_Heaven-4.0.exe
echo CURL_RC %errorlevel%
for %%F in (%Z%) do echo SIZE %%~zF
powershell -NoProfile -Command "$s=Get-AuthenticodeSignature C:\NWOAS\apps\Unigine_Heaven-4.0.exe; 'SIG '+$s.Status+' | '+$s.SignerCertificate.Subject; 'SHA256 '+(Get-FileHash C:\NWOAS\apps\Unigine_Heaven-4.0.exe).Hash"
echo APPS H1 DONE
