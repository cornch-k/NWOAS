# NWOAS P47: the ARM64 OpenGL ICD (AppleAgxOpenGL64.dll) from the 08w closure and nir-arm64-wgl
# (drivers/apple-agx/windows/icd/build-icd-arm64.ps1), then its headers and exports for the record.
param([string]$Run='j274p47',[string]$Stamp)
$ErrorActionPreference='Continue'; $env:PYTHONUTF8='1'; $env:VSCMD_SKIP_SENDTELEMETRY='1'
$B='C:\agx'; $env:APPLE_AGX_BUILDER_ROOT=$B
$repo="$B\AD04-persistent-dwm-next"; $fc="$B\AD04-fullcompiler-001"
$o="$B\p47-icd-$Stamp"
$t0=Get-Date
& "$repo\drivers\apple-agx\windows\icd\build-icd-arm64.ps1" -Repository $repo -Closure "$fc\asahi-runtime-arm64wgl-$Run" -Out $o -MesaBuild "$fc\nir-arm64-wgl" *> "$B\icd-arm64-build-$Stamp.log"
"ICD_SCRIPT_OK=$? ELAPSED=$((Get-Date)-$t0)"
Get-Content "$B\icd-arm64-build-$Stamp.log" -Tail 25 | % { $_.Substring(0,[Math]::Min(300,$_.Length)) }
if(!(Select-String -Path "$B\icd-arm64-build-$Stamp.log" -Pattern 'LINK_PASS' -Quiet) -or !(Test-Path "$o\AppleAgxOpenGL64.dll")){ 'ICD_ARM64_FAIL'; exit 5 }
$d='C:\VS2022Community\VC\Tools\MSVC\14.44.35207\bin\Hostarm64\arm64\dumpbin.exe'
& $d /headers /dependents /exports "$o\AppleAgxOpenGL64.dll" *> "$o\dumpbin-AppleAgxOpenGL64.txt"
'PE ' + ((Select-String -Path "$o\dumpbin-AppleAgxOpenGL64.txt" -Pattern 'machine \(' | Select -First 1).Line.Trim())
$need='DrvCopyContext','DrvCreateContext','DrvCreateLayerContext','DrvDeleteContext','DrvDescribeLayerPlane','DrvDescribePixelFormat',
  'DrvGetLayerPaletteEntries','DrvGetProcAddress','DrvPresentBuffers','DrvRealizeLayerPalette','DrvReleaseContext','DrvSetCallbackProcs',
  'DrvSetContext','DrvSetLayerPaletteEntries','DrvSetPixelFormat','DrvShareLists','DrvSwapBuffers','DrvSwapLayerBuffers','DrvValidateVersion'
$txt=Get-Content "$o\dumpbin-AppleAgxOpenGL64.txt" -Raw
$miss=@($need | ? { $txt -notmatch ('\s' + $_ + '(\s|$)') })
'EXPORTS_DRV ' + ($need.Count - $miss.Count) + '/' + $need.Count + $(if($miss.Count){' missing=' + ($miss -join ',')})
if($miss.Count){ exit 6 }
'ICD_ARM64_DONE'
