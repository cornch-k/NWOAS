# NWOAS P54: build nwd3d12_godotinit.exe for ARM64 and x64 (Prism) in the Parallels builder VM with its MSVC
# (C:\VS2022Community, the same toolchain as nwoas-tests/p49-d3d11-copy/build.ps1), then (unless -NoRun) run both on
# WARP (and, with -Hardware, on the VM's default adapter) and keep the output beside the exes.
# Mac side (logged-in user's session):
#   prlctl exec "Windows 11" --current-user powershell -NoProfile -ExecutionPolicy Bypass -File \\Mac\Home\Desktop\DEV\NWOAS\vm-share\media\nwoas\gpu-driver\nwoas-tests\p54-d3d12-godotinit\build.ps1 -Out C:\agx\p54-godotinit-dev
param([string]$Out = 'C:\agx\p54-d3d12-godotinit', [switch]$NoRun, [switch]$Hardware, [int]$Timeout = 120)
$ErrorActionPreference = 'Continue'
$here = Split-Path -Parent $MyInvocation.MyCommand.Path
$vc = 'C:\VS2022Community\VC\Auxiliary\Build'
New-Item -ItemType Directory -Force $Out | Out-Null
Copy-Item "$here\nwd3d12_godotinit.cpp" "$Out\nwd3d12_godotinit.cpp" -Force
$rc = @{}
foreach ($a in @(@('arm64', 'vcvarsarm64.bat'), @('x64', 'vcvarsarm64_amd64.bat'))) {
  $name = $a[0]; $bat = $a[1]
  $cmd = "call `"$vc\$bat`" >nul && cd /d `"$Out`" && cl /nologo /EHsc /O2 /W4 /WX /MT /Fo$Out\nwd3d12_godotinit-$name.obj /Fe:$Out\nwd3d12_godotinit-$name.exe nwd3d12_godotinit.cpp /link /SUBSYSTEM:CONSOLE"
  cmd /c $cmd *> "$Out\build-$name.log"
  $rc[$name] = $LASTEXITCODE
  "BUILD_$name=$($rc[$name])"; Get-Content "$Out\build-$name.log" -Tail 8
  $exe = "$Out\nwd3d12_godotinit-$name.exe"
  if (Test-Path $exe) {
    $b = [IO.File]::ReadAllBytes($exe); $pe = [BitConverter]::ToInt32($b, 0x3c)
    "MACHINE_$name=0x{0:x4}" -f [BitConverter]::ToUInt16($b, $pe + 4)
  }
}
Remove-Item "$Out\*.obj" -ErrorAction SilentlyContinue
if (!(Test-Path "$Out\nwd3d12_godotinit-arm64.exe") -or !(Test-Path "$Out\nwd3d12_godotinit-x64.exe")) { 'NWGI_BUILD_FAIL'; exit 1 }
if ($NoRun) { exit 0 }
$modes = @('warp'); if ($Hardware) { $modes += 'hw' }
foreach ($name in @('arm64', 'x64')) {
  foreach ($mode in $modes) {
    $runArgs = @('--timeout', "$Timeout")
    if ($mode -eq 'warp') { $runArgs = @('--warp') + $runArgs }
    & "$Out\nwd3d12_godotinit-$name.exe" @runArgs *> "$Out\run-$name-$mode.txt"
    "RUN_$name`_$mode=$LASTEXITCODE"
    Get-Content "$Out\run-$name-$mode.txt" | Select-String -Pattern 'FAIL|summary|adapter|caps' | Select -First 30 | % { $_.Line }
  }
}
