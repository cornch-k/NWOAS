@rem NWOAS P47: 07-manifest.cmd with the share path that opens now.
@echo off
setlocal
set B=C:\agx
set R=%B%\AD04-persistent-dwm-next
set GIT=%B%\tools\git\cmd\git.exe
set PY=%B%\AD04-fullcompiler-001\venv\Scripts\python.exe
set M=%B%\source-manifest
set PATH=%B%\tools\git\cmd;%PATH%
cd /d %R% || exit /b 1
if not exist .git (
  "%GIT%" init -q || exit /b 2
  "%GIT%" config core.autocrlf false
  "%GIT%" config user.name nwoas-builder
  "%GIT%" config user.email builder@localhost
)
"%GIT%" add -A drivers || exit /b 3
"%GIT%" commit -q -m "NWOAS J274 build input (paulsmir 6c65673 + P1..P11)" 
"%GIT%" rev-parse HEAD
if exist %M% rmdir /s /q %M%
mkdir %M%
"%PY%" \\Mac\Home\Desktop\DEV\NWOAS\vm-share\media\nwoas\agx-build\tools\g3_build_source_manifest.py --root %R% --commit HEAD --manifest %M%\source-manifest.json --archive %M%\source.zip || exit /b 4
echo MANIFEST_DONE
