# NWOAS P49: build nwd3d11_copy.exe for ARM64 and x64 (Prism) in the Parallels builder VM with its MSVC
# (C:\VS2022Community, the same toolchain as nwoas_scripts/gpucov/probe/build-probe18.cmd), then (unless -NoRun)
# run both on WARP and on the VM's D3D11 adapter and keep the output beside the exes.
# Mac side (logged-in user's session, as the P50 probe):
#   prlctl exec "Windows 11" --current-user powershell -NoProfile -ExecutionPolicy Bypass -File \\Mac\Home\Desktop\DEV\NWOAS\vm-share\media\nwoas\gpu-driver\nwoas-tests\p49-d3d11-copy\build.ps1
param([string]$Out = 'C:\agx\p49-d3d11-copy', [switch]$NoRun, [int]$Frames = 300, [int]$Timeout = 300)
$ErrorActionPreference = 'Continue'
$here = Split-Path -Parent $MyInvocation.MyCommand.Path
$vc = 'C:\VS2022Community\VC\Auxiliary\Build'
New-Item -ItemType Directory -Force $Out | Out-Null
Copy-Item "$here\nwd3d11_copy.cpp" "$Out\nwd3d11_copy.cpp" -Force
$rc = @{}
foreach ($a in @(@('arm64', 'vcvarsarm64.bat'), @('x64', 'vcvarsarm64_amd64.bat'))) {
  $name = $a[0]; $bat = $a[1]
  $cmd = "call `"$vc\$bat`" >nul && cd /d `"$Out`" && cl /nologo /EHsc /O2 /W4 /WX /MT /Fo$Out\nwd3d11_copy-$name.obj /Fe:$Out\nwd3d11_copy-$name.exe nwd3d11_copy.cpp /link /SUBSYSTEM:CONSOLE"
  cmd /c $cmd *> "$Out\build-$name.log"
  $rc[$name] = $LASTEXITCODE
  "BUILD_$name=$($rc[$name])"; Get-Content "$Out\build-$name.log" -Tail 8
  $exe = "$Out\nwd3d11_copy-$name.exe"
  if (Test-Path $exe) {
    $b = [IO.File]::ReadAllBytes($exe); $pe = [BitConverter]::ToInt32($b, 0x3c)
    "MACHINE_$name=0x{0:x4}" -f [BitConverter]::ToUInt16($b, $pe + 4)
  }
}
Remove-Item "$Out\*.obj" -ErrorAction SilentlyContinue
if (!(Test-Path "$Out\nwd3d11_copy-arm64.exe") -or !(Test-Path "$Out\nwd3d11_copy-x64.exe")) { 'NWD3D11_BUILD_FAIL'; exit 1 }
if ($NoRun) { exit 0 }
foreach ($name in @('arm64', 'x64')) {
  foreach ($mode in @('warp', 'hw')) {
    $runArgs = @('--frames', "$Frames", '--timeout', "$Timeout")
    if ($mode -eq 'warp') { $runArgs = @('--warp') + $runArgs }
    & "$Out\nwd3d11_copy-$name.exe" @runArgs *> "$Out\run-$name-$mode.txt"
    "RUN_$name`_$mode=$LASTEXITCODE"
    Get-Content "$Out\run-$name-$mode.txt" | Select-String -Pattern 'device|frames|queries|summary|ok=0|hung' | Select -First 20 | % { $_.Line }
  }
}
