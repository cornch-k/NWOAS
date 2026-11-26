@echo off
echo APPS B17 BLENDER 5.0.1 GET: download blender-5.0.1-windows-arm64.zip from download.blender.org, sha256 check, extract
set T=C:\NWOAS\apps
set Z=%T%\blender-5.0.1-windows-arm64.zip
if not exist %Z% curl -s -S -L --max-time 1500 -o %Z% https://download.blender.org/release/Blender5.0/blender-5.0.1-windows-arm64.zip
echo CURL_RC %errorlevel%
for %%F in (%Z%) do echo SIZE %%~zF
curl -s -L --max-time 40 https://download.blender.org/release/Blender5.0/blender-5.0.1.sha256 | findstr arm64
certutil -hashfile %Z% SHA256 | findstr /v /i "hash certutil"
if not exist %T%\blender-5.0.1-windows-arm64\blender.exe tar -xf %Z% -C %T%
echo TAR_RC %errorlevel%
%T%\blender-5.0.1-windows-arm64\blender.exe --version
fsutil volume diskfree C: | findstr /n . | findstr /b "1:"
echo APPS B17 DONE
