# NWOAS P47: 08b-runtime.ps1 with the compiler evidence chosen by its Mesa build (nir-arm64).
param([string]$Run='j274g3')
$ErrorActionPreference='Continue'; $env:PYTHONUTF8='1'
$B='C:\agx'; $env:APPLE_AGX_BUILDER_ROOT=$B
$repo="$B\AD04-persistent-dwm-next"; $s="$repo\drivers\apple-agx\mesa\scripts"
$fc="$B\AD04-fullcompiler-001"; $py="$fc\venv\Scripts\python.exe"
$G="$B\mesa-gen\build"; $GEN="$B\AD04-asahi-windows-compiler\b5\generated"; $OWN="$B\AD04-umd-owner-004-generated"
$mesa="$B\AD04-d3d10-frontend-build\mesa"
$t0=Get-Date
# P47: 08w adds compiler evidence for nir-arm64-wgl (also named asahi-arm64-*), so take the newest evidence whose
# pinned libraries are the nir-arm64 ones (08b took the newest asahi-arm64-* of any build).
$ev=Get-ChildItem $fc -Directory -Filter 'asahi-arm64-*' | ? { (Test-Path "$($_.FullName)\artifacts.json") -and
  @((Get-Content "$($_.FullName)\artifacts.json" -Raw | ConvertFrom-Json).PSObject.Properties.Name | ? { $_ -like "$fc\nir-arm64\src\*" }).Count } |
  Sort-Object LastWriteTime | Select -Last 1
if(!$ev){ 'NO_NIR_ARM64_EVIDENCE'; exit 3 }
"EVIDENCE=$($ev.FullName)"
# 5. GPUVA native source projection (prepare-only)
$nat="$fc\asahi-native-arm64-$Run"; $out="$fc\asahi-runtime-arm64-$Run"
& $py "$s\build-native-asahi-state.py" --project $repo --architecture arm64 --output $nat --windows-platform-declarations --native-batch-lifecycle --gpuva --prepare-only *> "$fc\asahi-native-arm64-$Run.prepare.log"
"PREPARE_RC=$LASTEXITCODE"; Get-Content "$fc\asahi-native-arm64-$Run.prepare.log" -Tail 3 | % { $_.Substring(0,[Math]::Min(400,$_.Length)) }
if($LASTEXITCODE){ exit 4 }
# 6. native runtime archive + NativeRuntime.props
& $py "$s\build-asahi-runtime-closure.py" --project $repo --architecture arm64 --native-source $nat --output $out --gpuva --source-manifest "$B\source-manifest\source-manifest.json" --compiler-evidence $ev.FullName *> "$fc\asahi-runtime-arm64-$Run.runner.log"
"CLOSURE_RC=$LASTEXITCODE"; Get-Content "$fc\asahi-runtime-arm64-$Run.runner.log" -Tail 12 | % { $_.Substring(0,[Math]::Min(600,$_.Length)) }
"ELAPSED $((Get-Date)-$t0)"
