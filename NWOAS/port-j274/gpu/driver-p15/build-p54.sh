#!/bin/bash
# P54 turn 11 (2798): the same steps; the sources give texture SRV views the shader's 2D form (a Texture2DArray read of
# a one-layer texture got a PIPE_TEXTURE_2D view and read only the clear colour on hardware: 2797 G1 x-sm6-tonemap-*-2da
# FAIL, Godot Mobile's tonemap), turn the queue GPU wait on by default, reuse draw sampler views within a submission,
# and add the probe's x-sm6-tonemap-godot-order / -array2-l1-2d / -2da and x-perf-400-draws stages. Turn 10 built 2797.
# P54 turn 10 (2797): the same steps; the sources clear partial rectangles (ClearDepthStencilView /
# ClearRenderTargetView with NumRects > 0, Godot's shadow atlas cells; 2796 refused them with E_NOTIMPL) and add the
# probe's r-clear-* stages, x-sm6-rgb10a2(-d24s8) and x-sm6-tonemap-* (Godot Mobile's R10G10B10A2 colour buffer read
# back with Texture2DArray.Load; godot_load.hlsl). Turn 9 built 2796.
# P54 turn 9 (2796): the same steps; the sources add the VS-halving NIR diagnostics DIAG 0x10000 / 0x20000 / 0x40000
# (a DIAG target VS's texture / buffer-texture / image, UBO / SSBO, or vertex-input reads zero) and the probe's
# x-sm6-vs-srv3/8/9/11/16 and x-sm6-attr-unorm16 stages. Turn 8 built 2795.
# P54 turn 8 (2795): the same steps; the sources add DIAG 0x8000 (measure-d3d12-asahi-draw: the values a DIAG target
# draw hands Asahi) and the probe's z-* stages (Godot 4.7.2's call order). Turn 7 built 2794.
# P54 turn 7 (2794): the same steps; the sources add the translation dump (APPLE_AGX_D3D12_DUMP_TAG: SPIR-V, frontend
# NIR, Asahi's preprocessed NIR, shader info and machine code per PSO tag), the NIR diagnostics DIAG 0x1000 (original
# VS, position from the vertex ID) and 0x2000 (original VS, other outputs zero), DIAG 0x4000 (depth average after
# depth-only passes) and the probe's x-sm6-godot-io stage. Turn 6 built 2793.
# P54 turn 6 (2793): the same steps; the sources add APPLE_AGX_D3D12_DIAG 0x800 (a DIAG target draw's arguments,
# its first 3 indices and their positions read GPU-side, the instance record, the scene matrices and an approximate
# clip position) and the probe's y-* stages (vertex fetch and VS inputs a few MB into large buffers). Turn 5 built 2792.
# P54 turn 5 (2792): the same steps; the sources fix the refused DIAG shader swap (ResolveRoot skips a replaced stage),
# add DIAG 0x200 (measure-d3d12-pass-submit: each render's command VA with the D3D12 draws and PS tags it carried) and
# 0x400 (measure-d3d12-bind-dump: the buffers bound to a DIAG target draw, address and first bytes), and the probe's
# x-sm6-diag-swap stage (NWGI_DIAG_SWAP / --diag-swap, runs alone). Turn 4 built 2791.
# P54 turn 4 (2791): the same steps; the sources add APPLE_AGX_D3D12_DIAG 0x40 / 0x80 (a DIAG target PSO's PS / VS
# replaced by DXBC solid-colour / full-viewport ones), 0x100 (RT0 of the scene pass read back, average colour receipt),
# APPLE_AGX_D3D12_DIAG_TAG, and the probe's x-sm6 face / cull-emulation / wave / half stages. After the build a
# delivery list (delivery-p54.json: the 8 package files and both probe exes, arm64 and x64, with sha256) is written
# into the out dir. Turn 3 built 2790.
# P54 turn 3 (2790): the same steps; the sources add APPLE_AGX_D3D12_DIAG 0x20 (dump each graphics PSO's shader
# code to files) and the probe's DXIL (SM 6, dxc at build time) and copy/swapchain stages. Turn 2 built 2789.
# P54 turn 2 (2789): the same steps; the sources add the turn-2 D3D12 changes (1D textures of every 4-byte format,
# accepted-draw receipts budgeted, measure-d3d12-draw-state / -pso-state receipts, APPLE_AGX_D3D12_DIAG switches) and
# the probe's Godot-state draw stages (godot_stages.inc). Turn 1 built 2788 with PACKAGE_BUILD=2788.
# P54 (2788): build-p53.sh (2787) with the P54 sources (D3D12 UMD: placed 1D/3D textures, render targets above
# 8192x8192 as ordinary owner textures, reject-d3d12-device-error / -ddi-failure / -create-resource receipts, owner
# E_OUTOFMEMORY reported through the owner's error callback during a creation returned as its HRESULT (other errors still
# remove the device); umd_runtime_device.c keeps the last runtime-set-error caller; see
# PATCHES.md P54) and a step 16 from agx-build-p54 (the D3D12 Godot start-up probe nwoas-tests/p54-d3d12-godotinit as
# nwd3d12_godotinit-arm64.exe / -x64.exe at the top of the out dir). Unchanged P47 steps run from agx-build/scripts-p47,
# step 14 (the P53 OpenGL probe, unchanged) from agx-build/scripts-p53, step 15 (the P49 D3D11 probe, unchanged) from
# agx-build/scripts-p49, step 16 from agx-build/scripts-p54. PACKAGE_BUILD (default 2788 here) sets the version; RUN
# (default j274p54-<time>) names the closures (must be new). Below: the P53 notes.
# P53 turn 2 (2787): the same steps; the sources add the P53 BO census receipt (winsys AgxWin32AsahiCensus,
# ICD measure-wgl-census*) and the probe's pool-bounds line. Turn 1 built 2786 with PACKAGE_BUILD=2786.
# P53 (2786): build-p51.sh (2785) with the P53 sources and step 14 from agx-build-p53 (the P53 OpenGL probe
# nwoas-tests/p53-gl-probe as nwgl_probe.exe at the top of the out dir: the P51 tests plus poolramp and
# --pool-receipt, see PATCHES.md P53). The driver sources are those of 2785 (P53 changes no driver source this
# turn; the version number alone differs). Unchanged P47 steps run from agx-build/scripts-p47, step 15 (the P49
# D3D11 probe, unchanged) from agx-build/scripts-p49, step 14 from agx-build/scripts-p53. PACKAGE_BUILD (default
# 2786 here) sets the version; RUN (default j274p53-<time>) names the closures (must be new). Below: the P51 notes.
# P51 (2785): build-p49.sh (2784) with the P51 sources (OpenGL ICD: a draw on a layered framebuffer replayed
# one layer at a time with gl_Layer shader variants, colour buffer 0 unbound while a later one is bound is drawn,
# submissions after more than 4096 live buffers no longer refused by the UMD; see PATCHES.md P51) and step 14
# from agx-build-p51 (the P51 OpenGL probe nwoas-tests/p51-gl-probe as nwgl_probe.exe at the top of the out dir).
# Unchanged P47 steps run from agx-build/scripts-p47, step 15 (the P49 D3D11 probe, unchanged) from
# agx-build/scripts-p49, step 14 from agx-build/scripts-p51. PACKAGE_BUILD (default 2785 here) sets the version;
# RUN (default j274p51-<time>) names the closures (must be new). Below: the P49 notes.
# P49 (2784): build-p50.sh (2783) with the P49 sources (D3D10/11 UMD: no memory barrier after Dispatch, buffer
# copies without a CPU wait, 40-character perf-reason receipt; switches D3d11DispatchKeepBatch and
# D3d11GpuBufferCopy; see PATCHES.md P49) and a step 15 from agx-build-p49 (the D3D11 probe
# nwoas-tests/p49-d3d11-copy as nwd3d11_copy-arm64.exe / -x64.exe at the top of the out dir). Unchanged P47 steps run
# from agx-build/scripts-p47, step 14 (the P50 OpenGL probe, unchanged) from agx-build/scripts-p50, step 15 from
# agx-build/scripts-p49. PACKAGE_BUILD (default 2784 here) sets the version; RUN (default j274p49-<time>) names the
# closures (must be new). Below: the P50 notes.
# P50 (2783): build-p48.sh (2782) with the P50 sources (OpenGL ICD: a layered framebuffer clear goes one layer at
# a time, a refused submission fails that batch only and a faulted GL context returns to service, 2^18 live native
# buffers instead of 4096; see PATCHES.md P50) and step 14 from agx-build-p50 (the P50 OpenGL probe
# nwoas-tests/p50-gl-probe as nwgl_probe.exe at the top of the out dir). Unchanged P47 steps run from
# agx-build/scripts-p47 (copied from agx-build-p47/ again, same content), the new step from agx-build/scripts-p50.
# PACKAGE_BUILD (default 2783 here) sets the version; RUN (default j274p50-<time>) names the closures (must be new).
# Below: the P48 notes.
# P48 (2782): build-p47.sh (2781) with the P48 sources (OpenGL ICD: real GL caps + multisampling, one driver
# lock for every GL context, see PATCHES.md P48) and step 14 (the OpenGL probe nwgl_probe.exe at the top of the out
# dir). Unchanged P47 steps run from agx-build/scripts-p47 (copied from agx-build-p47/ again, same content), the new
# step from agx-build/scripts-p48. Below: the P47 notes. Same steps as
# build-p45.sh plus 05w (ARM64 Mesa with platforms=windows, nir-arm64-wgl, once per builder), 08w (ARM64 closure on
# that build, for the ICD only), 13 (ICD link, windows/icd/build-icd-arm64.ps1) and 12w (package with the ICD, INF
# Admission.IcdCopyFiles) instead of 12y. The D3D UMD closure stays on nir-arm64 (08b-runtime-p47 picks the
# nir-arm64 compiler evidence explicitly, because 08w adds asahi-arm64-* evidence of another build).
# Paths: the share now opens as \\Mac\Home\Desktop\DEV\NWOAS\vm-share\media\nwoas (= ~/Desktop/DEV/NWOAS/vm-share/
# media/nwoas here); the scripts of this build are agx-build-p47/ (copied to agx-build/scripts-p47 on the share,
# the existing agx-build/scripts files are not overwritten). Unchanged steps run from agx-build/scripts.
# PACKAGE_BUILD (default 2782 here) sets the version; RUN (default j274p48-<time>) names the closures (must be new).
# Uses the Parallels "Windows 11" VM; one step at a time, each with a time limit (perl alarm).
set -u
cd /Users/angigyeom/Desktop/DEV/NWOAS
PB=${PACKAGE_BUILD:-2798}
MS=/Users/angigyeom/Desktop/DEV/NWOAS/vm-share/media/nwoas
rsync -a --delete --exclude out/ --exclude .git --exclude .baton port-j274/gpu/driver-p15/ $MS/gpu-driver/ || { echo "STOP rsync"; exit 1; }
mkdir -p $MS/agx-build/scripts-p47 $MS/agx-build/scripts-p53 $MS/agx-build/scripts-p49 $MS/agx-build/scripts-p54 $MS/build-logs || { echo "STOP mkdir"; exit 1; }
cp port-j274/gpu/driver-p15/agx-build-p47/* $MS/agx-build/scripts-p47/ || { echo "STOP copy scripts"; exit 1; }
cp port-j274/gpu/driver-p15/agx-build-p53/* $MS/agx-build/scripts-p53/ || { echo "STOP copy scripts p53"; exit 1; }
cp port-j274/gpu/driver-p15/agx-build-p49/* $MS/agx-build/scripts-p49/ || { echo "STOP copy scripts p49"; exit 1; }
cp port-j274/gpu/driver-p15/agx-build-p54/* $MS/agx-build/scripts-p54/ || { echo "STOP copy scripts p54"; exit 1; }
STAMP=$(date +%Y%m%d-%H%M)-p54
RUN=${RUN:-j274p54-$(date +%m%d%H%M)}
echo "stamp=$STAMP run=$RUN build=$PB"
SH='\\Mac\Home\Desktop\DEV\NWOAS\vm-share\media\nwoas\agx-build'
SC="$SH\\scripts-p47"; S8="$SH\\scripts-p53"; S9="$SH\\scripts-p49"; S4="$SH\\scripts-p54"; SO="$SH\\scripts"
PS=(powershell -NoProfile -ExecutionPolicy Bypass -File)
n=0
# P48: prlctl itself sometimes fails a job with rc=255 and only "PrlJob_GetRetCode/GetResult: Invalid argument"
# (twice on 2026-11-27, VM idle afterwards, tasklist empty); such a step is run once more (the steps are re-runnable).
run() { local limit=$1; shift; n=$((n+1)); local LOG=$MS/build-logs/p54-$STAMP-step$n.log; echo "== $(date +%T) step$n $*";
  perl -e 'alarm shift; exec @ARGV' $limit prlctl exec "Windows 11" "$@" > $LOG 2>&1; rc=$?
  if [ $rc = 255 ] && [ "$(grep -cv '^PrlJob_Get[A-Za-z]*: Invalid argument' $LOG)" = 0 ]; then
    echo "prlctl job error (rc=255), retry once"; mv $LOG $LOG.prljob; sleep 10
    perl -e 'alarm shift; exec @ARGV' $limit prlctl exec "Windows 11" "$@" > $LOG 2>&1; rc=$?; fi
  echo "rc=$rc"; tail -8 $LOG | cut -c1-300;
  [ $rc = 0 ] || { echo "STOP at $* (a time-out stops only prlctl; check the VM with tasklist before another build)"; tail -30 $LOG | cut -c1-300; exit 1; }; }
run 1800 "${PS[@]}" "$SC\\03-sources-p47.ps1"
run 1800 cmd /c "$SC\\07-manifest-p47.cmd"
run 3600 "${PS[@]}" "$SC\\05y-nir-x86-p47.ps1"
run 5400 "${PS[@]}" "$SC\\05w-nir-arm64-wgl.ps1"
run 3600 "${PS[@]}" "$SC\\08b-runtime-p47.ps1" -Run $RUN
run 3600 "${PS[@]}" "$SO\\08x-runtime-x64.ps1" -Run $RUN
run 3600 "${PS[@]}" "$SO\\08y-runtime-x86.ps1" -Run $RUN
run 3600 "${PS[@]}" "$SC\\08w-runtime-arm64-wgl.ps1" -Run $RUN
run 3600 "${PS[@]}" "$SO\\09-driver.ps1" -Run $RUN -PackageBuild $PB -Stamp $STAMP
run 3600 "${PS[@]}" "$SO\\11-x64-umd.ps1" -Run $RUN -PackageBuild $PB -Stamp $STAMP
run 3600 "${PS[@]}" "$SO\\11y-x86-umd.ps1" -Run $RUN -PackageBuild $PB -Stamp $STAMP
run 1800 "${PS[@]}" "$SC\\13-icd-arm64.ps1" -Run $RUN -Stamp $STAMP
run 1800 "${PS[@]}" "$SC\\12w-package-p47.ps1" -Run $RUN -Stamp $STAMP
run 900 "${PS[@]}" "$S8\\14-probe-p53.ps1" -Stamp $STAMP
run 900 "${PS[@]}" "$S9\\15-d3d11-probe-p49.ps1" -Stamp $STAMP
run 900 "${PS[@]}" "$S4\\16-d3d12-godotinit-p54.ps1" -Stamp $STAMP
echo "BUILD DONE stamp=$STAMP run=$RUN"; ls -la $MS/out/j274-full-$STAMP/ $MS/out/j274-full-$STAMP/package/
# P54 turn 4: the files to deliver, in the delivery manifests' schema (both probe exes: 2790 delivered arm64 only)
O=$MS/out/j274-full-$STAMP
{ echo '{'; echo ' "version": 1,'; echo ' "artifacts": ['; first=1
  for f in $O/package/* $O/nwd3d12_godotinit-arm64.exe $O/nwd3d12_godotinit-x64.exe; do
    [ -f "$f" ] || { echo "STOP missing $f" >&2; exit 1; }
    [ $first = 1 ] || echo '  ,'; first=0
    printf '  {"name": "%s", "path": "%s", "bytes": %s, "sha256": "%s"}\n' "$(basename $f)" "$f" "$(stat -f %z $f)" "$(shasum -a 256 $f | cut -d' ' -f1)"
  done; echo ' ]'; echo '}'; } > $O/delivery-p54.json || { echo "STOP delivery list"; exit 1; }
python3 -I -c "import json,sys; d=json.load(open(sys.argv[1])); print('delivery', len(d['artifacts']), 'files')" $O/delivery-p54.json
