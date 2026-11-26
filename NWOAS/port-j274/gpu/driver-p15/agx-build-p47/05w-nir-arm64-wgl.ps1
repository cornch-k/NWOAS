# NWOAS P47: a second ARM64 Mesa build, nir-arm64-wgl, for the ARM64 OpenGL ICD only. Same pinned Mesa
# source, cross file, uatomic header and options as nir-arm64 (05-nir-dxspv.ps1: -NDebug) except
# -Platforms windows, which adds the WGL frontend (libwgl) the ICD links, as the upstream x86 ICD build
# (configure-x86-nir.ps1 default). nir-arm64 and the D3D UMD closure built on it are not touched.
# Once per builder: configure is skipped when the build directory exists; ninja is incremental.
param([string]$Name='nir-arm64-wgl')
$ErrorActionPreference='Continue'; $env:VSCMD_SKIP_SENDTELEMETRY='1'
$B='C:\agx'; $env:APPLE_AGX_BUILDER_ROOT=$B
$repo="$B\AD04-persistent-dwm-next"; $s="$repo\drivers\apple-agx\mesa\scripts"
$fc="$B\AD04-fullcompiler-001"
if(!(Test-Path "$fc\compiler-arm64.ini")){
  (Get-Content "$s\compiler-arm64.ini" -Raw).Replace("agx = 'C:/Users/pauls/APB12E~1/active'","agx = 'C:/agx'") | Set-Content -Encoding ascii "$fc\compiler-arm64.ini" }
$t0=Get-Date
# P47: C++ force-include for the ARM64 float16_t clash of glsl/ir.h with <arm_neon.h> (see the header).
Copy-Item "$repo\drivers\apple-agx\mesa\windows-overlay\arm64_glsl_float16_compat.h" "$fc\arm64_glsl_float16_compat.h" -Force
if(!(Test-Path "$fc\$Name\build.ninja")){ & "$s\configure-arm64-nir.ps1" -Name $Name -NDebug -Platforms windows -CppForceInclude "$fc\arm64_glsl_float16_compat.h"; "CONFIGURE_RC=$LASTEXITCODE" }
"CONFIGURE_DONE $((Get-Date)-$t0)"
if(!(Test-Path "$fc\$Name\build.ninja")){ 'NIR_ARM64_WGL_FAIL no build.ninja'; exit 2 }
$tool='C:\VS2022Community\VC\Tools\MSVC\14.44.35207'; $kit='C:\Program Files (x86)\Windows Kits\10'
$env:PATH="$fc\winflex;$fc\venv\Scripts;$B\AD04-asahi-windows-compiler\llvm20\bin;$tool\bin\HostX64\x64;"+$env:PATH
$env:INCLUDE="$tool\include;$kit\Include\10.0.26100.0\ucrt;$kit\Include\10.0.26100.0\shared;$kit\Include\10.0.26100.0\um"
$env:LIB="$tool\lib\arm64;$kit\Lib\10.0.26100.0\ucrt\arm64;$kit\Lib\10.0.26100.0\um\arm64"
# The static archives build-icd-arm64.ps1 links (the libgallium_wgl.dll link rule of this build minus
# softpipe, whose place the Asahi closure takes) + libvtn for the closure (build-asahi-runtime-closure.py).
$t=@('src/compiler/nir/libnir.a','src/compiler/libcompiler.a','src/util/libmesa_util.a','src/c11/impl/libmesa_util_c11.a',
  'src/util/blake3/libblake3.a','src/compiler/spirv/libvtn.a','src/gallium/auxiliary/libgallium.a',
  'src/compiler/glsl/libglsl.a','src/compiler/glsl/glcpp/libglcpp.a','src/mesa/libmesa.a',
  'src/mesa/glapi/glapi/libglapi_bridge.a','src/mesa/glapi/shared-glapi/libglapi.a',
  'src/gallium/auxiliary/libgalliumvl_stub.a','src/gallium/frontends/wgl/libwgl.a','src/util/libxmlconfig.a',
  'src/util/libmesa_util_simd.a')
& "$fc\venv\Scripts\ninja.exe" -C "$fc\$Name" -k 0 @t *> "$fc\$Name\ninja-targets.log"
"NINJA_RC=$LASTEXITCODE $((Get-Date)-$t0)"
Select-String -Path "$fc\$Name\ninja-targets.log" -Pattern 'FAILED:|error:' | Select -First 15 | % { $_.Line.Substring(0,[Math]::Min(300,$_.Line.Length)) }
foreach($l in $t){ "$l $(Test-Path (Join-Path "$fc\$Name" $l))" }
$cc=Get-Content "$fc\$Name\compile_commands.json" -Raw
"HAVE_NDEBUG $($cc.Contains('NDEBUG'))  HAVE_ARM64_TARGET $($cc.Contains('aarch64-pc-windows-msvc'))"
$miss=@($t | ? { !(Test-Path (Join-Path "$fc\$Name" $_)) })
if($miss.Count){ 'NIR_ARM64_WGL_FAIL missing='+($miss -join ','); exit 3 }
'NIR_ARM64_WGL_DONE'
