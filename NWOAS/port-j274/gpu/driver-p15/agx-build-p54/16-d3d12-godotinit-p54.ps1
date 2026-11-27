# NWOAS P54: build the D3D12 Godot start-up probe (nwoas-tests/p54-d3d12-godotinit, ARM64 and x64) from the repository
# copy of this build and put it at the top of the out dir as nwd3d12_godotinit-arm64.exe / -x64.exe (with its source and
# build logs), then rewrite SHA256SUMS.txt (12w, 14 and 15 wrote it before this probe existed). A copy of
# agx-build-p49/15-d3d11-probe-p49.ps1 for the new probe. The probe is not run here (prlctl exec without --current-user);
# see P54-HW-REQUEST.md and PATCHES.md P54.
param([string]$Stamp)
$ErrorActionPreference='Continue'
$B='C:\agx'; $repo="$B\AD04-persistent-dwm-next"
$o="\\Mac\Home\Desktop\DEV\NWOAS\vm-share\media\nwoas\out\j274-full-$Stamp"
if(!(Test-Path "$o\package")){ "NO_OUT_DIR $o"; exit 2 }
$pb="$B\p54-d3d12-godotinit-$Stamp"
& powershell -NoProfile -ExecutionPolicy Bypass -File "$repo\nwoas-tests\p54-d3d12-godotinit\build.ps1" -Out $pb -NoRun
foreach($a in 'arm64','x64'){ if(!(Test-Path "$pb\nwd3d12_godotinit-$a.exe")){ "PROBE_BUILD_FAIL $a"; exit 3 } }
foreach($a in 'arm64','x64'){
  Copy-Item "$pb\nwd3d12_godotinit-$a.exe" "$o\nwd3d12_godotinit-$a.exe" -Force
  Get-Content "$pb\build-$a.log" | Set-Content -Encoding UTF8 "$o\logs\build-nwd3d12-godotinit-$a.log"
}
New-Item -ItemType Directory -Force "$o\source\nwd3d12_godotinit" | Out-Null
Copy-Item "$repo\nwoas-tests\p54-d3d12-godotinit\*" "$o\source\nwd3d12_godotinit\" -Force
Get-ChildItem $o -Recurse -File | ? { $_.Name -ne 'SHA256SUMS.txt' } | % { (Get-FileHash $_.FullName).Hash.ToLower() + '  ' + $_.FullName.Substring($o.Length+1).Replace('\','/') } | Set-Content -Encoding ascii "$o\SHA256SUMS.txt"
Get-Content "$o\SHA256SUMS.txt" | Select-String 'nwd3d12_godotinit-'
'PROBE_DONE'
