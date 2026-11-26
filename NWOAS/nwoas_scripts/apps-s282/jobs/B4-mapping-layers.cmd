@echo off
echo APPS B4 D3D MAPPING LAYERS (Microsoft OpenCLOn12 release v1.2404.1.0, arm64 appx): download, signature, install for the user
set T=C:\NWOAS\apps
set A=%T%\Universal_D3DMappingLayers_1.2404.1.0_arm64.appx
if not exist %A% curl -s -S -L --max-time 900 -o %A% https://github.com/microsoft/OpenCLOn12/releases/download/v1.2404.1.0/Universal_D3DMappingLayers_1.2404.1.0_arm64.appx
for %%F in (%A%) do echo SIZE %%~zF
powershell -NoProfile -Command "$s=Get-AuthenticodeSignature C:\NWOAS\apps\Universal_D3DMappingLayers_1.2404.1.0_arm64.appx; 'SIG '+$s.Status+' | '+$s.SignerCertificate.Subject"
> %T%\b4.cmd echo @echo off
>> %T%\b4.cmd echo powershell -NoProfile -Command "try{ Add-AppxPackage -Path %A% -ErrorAction Stop; 'ADD OK' } catch { 'ADD ERR '+$_.Exception.Message }; Get-AppxPackage *D3DMappingLayers* ^| %%%%{ 'PKG '+$_.PackageFullName+' ^| '+$_.InstallLocation }" ^> %T%\b4-out.txt 2^>^&1
>> %T%\b4.cmd echo echo done^> %T%\b4-done.txt
del /q %T%\b4-done.txt %T%\b4-out.txt 2>nul
powershell -NoProfile -ExecutionPolicy Bypass -File C:\NWOAS\gpucov\usersess.ps1 -Name NWOAS-B4 -Cmd %T%\b4.cmd -Done %T%\b4-done.txt -Timeout 240
type %T%\b4-out.txt
echo APPS B4 DONE
