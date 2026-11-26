# NWOAS P53 (from the P51 script, same steps; P53: the KMD receipt header from the repository's
# drivers/apple-agx/render-admission/include, and dxgi/dxguid for the DXGI budget line): build nwgl_probe.exe (ARM64)
# in the Parallels builder VM with the builder's clang-cl + lld-link, then (unless -NoRun) run it once and keep its
# output beside the exe (nwgl_probe.txt).
# Run through prlctl exec --current-user (the logged-in user's session; see nwgl_probe.c). Mac side:
#   prlctl exec "Windows 11" --current-user powershell -NoProfile -ExecutionPolicy Bypass -File \\Mac\Home\Desktop\DEV\NWOAS\vm-share\media\nwoas\gpu-driver\nwoas-tests\p53-gl-probe\build.ps1
param([string]$Out = 'C:\agx\p53-gl-probe', [switch]$NoRun, [int]$Timeout = 300)
$ErrorActionPreference = 'Continue'
$here = Split-Path -Parent $MyInvocation.MyCommand.Path
$inc = Join-Path $here '..\..\drivers\apple-agx\render-admission\include'
if (!(Test-Path "$inc\render_pool_demand.h")) { "NO_RECEIPT_HEADER $inc"; exit 1 }
$clang = 'C:\agx\AD04-asahi-windows-compiler\llvm20\bin'
$tool = 'C:\VS2022Community\VC\Tools\MSVC\14.44.35207'; $kit = 'C:\Program Files (x86)\Windows Kits\10'
$env:INCLUDE = "$tool\include;$kit\Include\10.0.26100.0\ucrt;$kit\Include\10.0.26100.0\shared;$kit\Include\10.0.26100.0\um"
$env:LIB = "$tool\lib\arm64;$kit\Lib\10.0.26100.0\ucrt\arm64;$kit\Lib\10.0.26100.0\um\arm64"
New-Item -ItemType Directory -Force $Out | Out-Null
& "$clang\clang-cl.exe" --target=aarch64-pc-windows-msvc /nologo /O2 /W3 /MT /D_CRT_SECURE_NO_WARNINGS "/I$inc" "$here\nwgl_probe.c" "/Fo$Out\nwgl_probe.obj" "/Fe$Out\nwgl_probe.exe" -fuse-ld=lld /link /subsystem:console opengl32.lib gdi32.lib user32.lib advapi32.lib dxgi.lib dxguid.lib *> "$Out\build.log"
"BUILD_RC=$LASTEXITCODE"; Get-Content "$Out\build.log" -Tail 12
if (!(Test-Path "$Out\nwgl_probe.exe")) { 'NWGL_BUILD_FAIL'; exit 1 }
$b = [IO.File]::ReadAllBytes("$Out\nwgl_probe.exe"); $pe = [BitConverter]::ToInt32($b, 0x3c)
'MACHINE=0x{0:x4}' -f [BitConverter]::ToUInt16($b, $pe + 4)
if ($NoRun) { exit 0 }
& "$Out\nwgl_probe.exe" --timeout $Timeout *> "$Out\nwgl_probe.txt"
"RUN_RC=$LASTEXITCODE"; Get-Content "$Out\nwgl_probe.txt"
