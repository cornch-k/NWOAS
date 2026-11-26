#!/bin/bash
# apps-s282/run-2782-install.sh <current launcher .out> <current .link>
# 2782 (P47 = 2780 + ARM64 OpenGL ICD): boot A (pool off, package delivery, D28) -> I45 install -> boot B = daily run-s269.sh.
# Rollback: agx-s248/jobs/R44-rollback-2780.cmd then W4.  Wrappers are never killed; completion = DONE lines.
set -u
ROOT=/Users/angigyeom/Desktop/DEV/NWOAS/nwoas_scripts; R=$ROOT/apps-s282/runs; RES=$R/install-2782-$(date +%Y%m%d-%H%M%S).txt
say() { echo "$(date '+%H:%M:%S') $*" | tee -a $RES; }
T=$R/bootA-$(date +%H%M%S).txt
export NWOAS_S262_HV=0; unset NWOAS_NVME_QD NWOAS_S260_HV
(NWOAS_S265_POOL=0 MAN=$ROOT/file-delivery-s243/manifests/agx-j274-2782.json DJOB=$ROOT/file-delivery-s243/jobs/agx-j274-2782-pkg.cmd nohup bash $ROOT/gpupool-s265/boot-s265.sh $1 $2 > $T 2>&1 &)
for i in $(seq 1 400); do grep -a -q -E "S265 BOOT DONE link=|ABORT" $T && break; sleep 5; done
BL=$(grep -a "S265 BOOT DONE link=" $T | tail -1); [ -n "$BL" ] || { say "BOOT A FAIL ($T)"; tail -5 $T | tee -a $RES; exit 1; }
L=$(echo "$BL" | sed -n 's/.*link=\([^ ]*\).*/\1/p'); OUT=$(echo "$BL" | sed -n 's/.* out=\([^ ]*\).*/\1/p')
say "boot A done link=$L"
NWOAS_LINK=$L Q_MAX=6000 bash $ROOT/apps-s282/q.sh $ROOT/agx-s248/jobs/I45-install-2782.cmd 600 | tee -a $RES
grep -a -q "30.0.2782.0" $RES || { say "INSTALL FAIL: VC is not 30.0.2782.0 (rollback: R44)"; exit 9; }
say "installed 2782; boot B (daily)"
unset NWOAS_S262_HV
W=$ROOT/bt-s268/runs/wrap-$(date +%Y%m%d-%H%M%S).txt
(nohup bash $ROOT/bt-s268/run-s269.sh $OUT $L > $W 2>&1 &)
for i in $(seq 1 400); do grep -a -q -E "S269 DONE|ABORT" $W && break; sleep 5; done
grep -a -E "S269 DONE|ABORT|pool armed" $W | tee -a $RES
say "INSTALL-2782 CHAIN END"
