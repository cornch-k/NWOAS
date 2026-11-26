@echo off
echo APPS B2 BLENDER GET: download blender-4.5.9-windows-arm64.zip from download.blender.org, sha256 check, extract
set T=C:\NWOAS\apps
set Z=%T%\blender-4.5.9-windows-arm64.zip
if not exist %Z% curl -s -S -L --max-time 1500 -o %Z% https://download.blender.org/release/Blender4.5/blender-4.5.9-windows-arm64.zip
echo CURL_RC %errorlevel%
for %%F in (%Z%) do echo SIZE %%~zF
curl -s -L --max-time 40 https://download.blender.org/release/Blender4.5/blender-4.5.9.sha256 | findstr arm64
certutil -hashfile %Z% SHA256 | findstr /v /i "hash certutil"
if not exist %T%\blender-4.5.9-windows-arm64\blender.exe tar -xf %Z% -C %T%
echo TAR_RC %errorlevel%
dir /b %T%\blender-4.5.9-windows-arm64 | findstr /i "exe 4.5"
%T%\blender-4.5.9-windows-arm64\blender.exe --version
fsutil volume diskfree C: | findstr /n . | findstr /b "1:"
echo APPS B2 DONE
