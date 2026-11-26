# NWOAS P47: the ARM64 native runtime closure for the OpenGL ICD, built on nir-arm64-wgl (05w), the way 08x/08y
# build theirs: compiler evidence of that Mesa build (build-full-asahi.py --mesa-build), GPUVA native projection,
# runtime closure. The ICD then links one copy of NIR/util (the closure's) and the WGL/GL archives of the same
# build, as the upstream x86 ICD (closure on nir-x86, platforms=windows). The D3D UMD closure (08b-runtime-p47,
# nir-arm64) is a different directory and is not touched.
param([string]$Run='j274p47',[string]$Name='nir-arm64-wgl')
$ErrorActionPreference='Continue'; $env:PYTHONUTF8='1'; $env:VSCMD_SKIP_SENDTELEMETRY='1'
$B='C:\agx'; $env:APPLE_AGX_BUILDER_ROOT=$B
$repo="$B\AD04-persistent-dwm-next"; $s="$repo\drivers\apple-agx\mesa\scripts"
$fc="$B\AD04-fullcompiler-001"; $py="$fc\venv\Scripts\python.exe"; $mb="$fc\$Name"
$t0=Get-Date
if(!(Test-Path "$mb\src\gallium\frontends\wgl\libwgl.a")){ "NO_WGL_BUILD $mb (run 05w-nir-arm64-wgl.ps1)"; exit 2 }
# 4. compiler evidence for nir-arm64-wgl
$before=@(Get-ChildItem $fc -Directory -Filter 'asahi-arm64-*' | % FullName)
& $py "$s\build-full-asahi.py" --architecture arm64 --mesa-build $mb *> "$B\logs-full-asahi-arm64wgl-$Run.log"
"FULL_ASAHI_RC=$LASTEXITCODE"; Get-Content "$B\logs-full-asahi-arm64wgl-$Run.log" -Tail 5 | % { $_.Substring(0,[Math]::Min(600,$_.Length)) }
$ev=Get-ChildItem $fc -Directory -Filter 'asahi-arm64-*' | ? { $before -notcontains $_.FullName } | Select -First 1
"EVIDENCE=$($ev.FullName)"
if(!$ev -or !(Test-Path "$($ev.FullName)\artifacts.json")){ 'NO_EVIDENCE'; exit 3 }
# 5. GPUVA native source projection (prepare-only) on the same Mesa build
$nat="$fc\asahi-native-arm64wgl-$Run"; $out="$fc\asahi-runtime-arm64wgl-$Run"
& $py "$s\build-native-asahi-state.py" --project $repo --architecture arm64 --mesa-build $mb --output $nat --windows-platform-declarations --native-batch-lifecycle --gpuva --prepare-only *> "$fc\asahi-native-arm64wgl-$Run.prepare.log"
"PREPARE_RC=$LASTEXITCODE"; Get-Content "$fc\asahi-native-arm64wgl-$Run.prepare.log" -Tail 3 | % { $_.Substring(0,[Math]::Min(400,$_.Length)) }
if($LASTEXITCODE){ exit 4 }
# 6. native runtime archive
& $py "$s\build-asahi-runtime-closure.py" --project $repo --architecture arm64 --native-source $nat --output $out --gpuva --mesa-build $mb --source-manifest "$B\source-manifest\source-manifest.json" --compiler-evidence $ev.FullName *> "$fc\asahi-runtime-arm64wgl-$Run.runner.log"
$rc=$LASTEXITCODE
"CLOSURE_RC=$rc"; Get-Content "$fc\asahi-runtime-arm64wgl-$Run.runner.log" -Tail 12 | % { $_.Substring(0,[Math]::Min(600,$_.Length)) }
"ELAPSED $((Get-Date)-$t0)"
if($rc -or !(Test-Path "$out\native_runtime.lib")){ 'CLOSURE_ARM64_WGL_FAIL'; exit 5 }
'CLOSURE_ARM64_WGL_DONE'
