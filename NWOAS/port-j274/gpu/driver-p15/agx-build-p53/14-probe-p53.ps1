# NWOAS P53 (copy of 14-probe-p51.ps1 for the P53 probe, nwoas-tests/p53-gl-probe): build the OpenGL probe (nwoas-tests/p53-gl-probe, ARM64) from the repository copy of this build and
# put it at the top of the out dir as nwgl_probe.exe (with its source and build log), then rewrite SHA256SUMS.txt
# (12w-package-p47.ps1 wrote it before the probe existed). The probe is not run here (builder VM: Parallels GL).
param([string]$Stamp)
$ErrorActionPreference='Continue'
$B='C:\agx'; $repo="$B\AD04-persistent-dwm-next"
$o="\\Mac\Home\Desktop\DEV\NWOAS\vm-share\media\nwoas\out\j274-full-$Stamp"
if(!(Test-Path "$o\package")){ "NO_OUT_DIR $o"; exit 2 }
$pb="$B\p53-gl-probe-$Stamp"
& powershell -NoProfile -ExecutionPolicy Bypass -File "$repo\nwoas-tests\p53-gl-probe\build.ps1" -Out $pb -NoRun
if(!(Test-Path "$pb\nwgl_probe.exe")){ 'PROBE_BUILD_FAIL'; exit 3 }
Copy-Item "$pb\nwgl_probe.exe" "$o\nwgl_probe.exe" -Force
New-Item -ItemType Directory -Force "$o\source\nwgl_probe" | Out-Null
Copy-Item "$repo\nwoas-tests\p53-gl-probe\*" "$o\source\nwgl_probe\" -Force
Get-Content "$pb\build.log" | Set-Content -Encoding UTF8 "$o\logs\build-nwgl-probe.log"
Get-ChildItem $o -Recurse -File | ? { $_.Name -ne 'SHA256SUMS.txt' } | % { (Get-FileHash $_.FullName).Hash.ToLower() + '  ' + $_.FullName.Substring($o.Length+1).Replace('\','/') } | Set-Content -Encoding ascii "$o\SHA256SUMS.txt"
Get-Content "$o\SHA256SUMS.txt" | Select-String 'nwgl_probe.exe'
'PROBE_DONE'
