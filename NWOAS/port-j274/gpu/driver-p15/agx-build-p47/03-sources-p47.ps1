# NWOAS P47: 03-sources.ps1 with the share path that opens now (Home\Desktop\DEV\NWOAS\vm-share\media\nwoas;
# the old media share no longer opens) and .baton excluded from the mirror.
$ErrorActionPreference='Continue'
$B='C:\agx'; $dl="$B\dl"
$py="$B\AD04-fullcompiler-001\venv\Scripts\python.exe"
# 1. repository copy of the patched J274 tree (git repo created in step 07)
$repo="$B\AD04-persistent-dwm-next"
robocopy \\Mac\Home\Desktop\DEV\NWOAS\vm-share\media\nwoas\gpu-driver $repo /MIR /NFL /NDL /NJH /NJS /NP /R:1 /W:1 /XD .git .baton out | Out-Null
if($LASTEXITCODE -ge 8){throw "robocopy $LASTEXITCODE"}
# 2. Mesa 9aa1215f pristine + upstream shader_info ABI projection
$fb="$B\AD04-d3d10-frontend-build"; $mesa="$fb\mesa"
if(!(Test-Path "$mesa\meson.build")){
  New-Item -ItemType Directory -Force $fb | Out-Null
  tar -xf "$dl\mesa-9aa1215f878b504f66159dd2ead4c7973142126e.tar.gz" -C $fb
  if($LASTEXITCODE){throw 'mesa extract'}
  Rename-Item "$fb\mesa-9aa1215f878b504f66159dd2ead4c7973142126e" 'mesa'
  $si="$mesa\src\compiler\shader_info.h"
  Move-Item $si "$fb\shader_info.pristine.h"
  & $py "$repo\drivers\apple-agx\mesa\scripts\project-shader-info-abi.py" "$fb\shader_info.pristine.h" $si
  if($LASTEXITCODE){throw 'shader_info projection'}
}
"shader_info " + (Get-FileHash "$mesa\src\compiler\shader_info.h").Hash
"agx_state " + (Get-FileHash "$mesa\src\gallium\drivers\asahi\agx_state.c").Hash
# 3. uatomic compat header beside the Mesa build root (configure-*-nir.ps1 /FI)
Copy-Item "$repo\drivers\apple-agx\mesa\windows-overlay\uatomic_clang_compat.h" "$B\AD04-fullcompiler-001\uatomic_clang_compat.h" -Force
# 4. dxil-spirv 8434b063 source with pinned gitlinks (EXP1388 layout) -> c49 patch (upstream script)
$exp="$B\EXP1388-dxil-runtime-build-only"; $src="$exp\source"
function X($archive,$dest){ $tmp="$B\tmp-x"; if(Test-Path $tmp){Remove-Item $tmp -Recurse -Force}; New-Item -ItemType Directory $tmp|Out-Null; tar -xf $archive -C $tmp; if($LASTEXITCODE){throw "extract $archive"}; $r=Get-ChildItem $tmp | Select -First 1; if(Test-Path $dest){Remove-Item $dest -Recurse -Force}; New-Item -ItemType Directory -Force (Split-Path $dest) | Out-Null; Move-Item $r.FullName $dest; Remove-Item $tmp -Recurse -Force }
if(!(Test-Path "$src\CMakeLists.txt")){
  X "$dl\dxil-spirv-8434b063.tar.gz" $src
  X "$dl\SPIRV-Headers-c63848ec.tar.gz" "$src\third_party\spirv-headers"
  X "$dl\dxbc-spirv-8dae2d85.tar.gz" "$src\subprojects\dxbc-spirv"
  X "$dl\SPIRV-Headers-c8ad050f.tar.gz" "$src\subprojects\dxbc-spirv\submodules\spirv_headers"
  X "$dl\SPIRV-Tools-199cb207.tar.gz" "$src\third_party\SPIRV-Tools"
  X "$dl\SPIRV-Cross-be71ee8c.tar.gz" "$src\third_party\SPIRV-Cross"
}
if(!(Test-Path "$B\c49-dxspv-source")){
  $env:APPLE_AGX_BUILDER_ROOT=$B
  & "$repo\drivers\apple-agx\mesa\dxil\patches\c49-dxspv-source.ps1"
}
# cmake (PyPI cmake wheel, data\bin layout expected by c49-build-dxspv.ps1)
if(!(Test-Path "$exp\cmake-tool\cmake\data\bin\cmake.exe")){
  & $py -m pip install --target "$exp\cmake-tool" 'cmake==3.31.6' *> "$exp\cmake-tool.log"
  if($LASTEXITCODE){Get-Content "$exp\cmake-tool.log" -Tail 10; throw 'cmake pip'}
}
& "$exp\cmake-tool\cmake\data\bin\cmake.exe" --version
'SOURCES_DONE'
