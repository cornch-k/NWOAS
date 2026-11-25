#!/bin/bash
# NWOAS 4-2 with s264I (2026-11-26): ESP bundles for the s264I standalone launcher (host only; nothing is sent or run).
# Same method as make-esp-bundles.sh (11-21), which is not changed:
#   esp-42i/   -> \m1n1\ : nwoas-s264i.bin (= s264I + "nwoas_autostart=$S264I_AUTOSTART", default 5), nwoas-payload.bin (= S280 payload).
#              Read only by rehearsal/stage1-42i.bin and by the auto-start; the registered stage1.bin still
#              chainloads m1n1/boot.bin (= D4).  The S261 nwoas-payload.bin already there is kept in before\.
#   esp-4-2i/  -> \m1n1\boot.bin (= s264I + "nwoas_autostart=3"), ONLY after the 42i rehearsal passed.
#              The D4 boot.bin already there is kept in before\ (C:\NWOAS\drop\esp-4-2i\before\boot.bin).
#   rehearsal/stage1-42i.bin (MacBook only) = rehearsal/stage1-42.bin with "m1n1/nwoas-s264g.bin" replaced by the
#              same-length "m1n1/nwoas-s264i.bin" (the first-stage code bytes are the registered stage1.bin's).
# Jobs: file-delivery-s243 deliver jobs + J-esp-42i-copy.cmd / J-esp-4-2i-copy.cmd (generator copied from
# make-esp-bundles.sh: before\ copy, copy, SHA-256 read-back on the ESP).
set -eu
AUTO="${S264I_AUTOSTART:-5}"   # 11-26 02:1x: 3 -> 5 s (window start vs USB not measured; real path never caught yet)
case "$AUTO" in [1-9]|[1-5][0-9]|60) ;; *) echo "STOP: autostart $AUTO"; exit 2;; esac
HERE="$(cd "$(dirname "$0")" && pwd)"
ROOT="$(cd "$HERE/../../.." && pwd)"
FD="$ROOT/nwoas_scripts/file-delivery-s243"
I="$ROOT/nwoas_scripts/standalone-s264/out-s264I/m1n1-s264I-agx-hv2-standalone.bin"
PAY="$ROOT/nwoas_scripts/fw-btmadt-s280/out/s280/m1n1-payload-s280-btmadt.bin"
[ "$(shasum -a 256 "$I" | awk '{print $1}')" = 35db01bfe1cc81e89a9474c578d1ec23645e063fd82a702ce637aecb274ce140 ] || { echo "STOP: s264I"; exit 2; }
[ "$(shasum -a 256 "$PAY" | awk '{print $1}')" = 8b0730fd6787306f4ada28bf858c5c60c846fe47b4777ccc05d318b5a84da158 ] || { echo "STOP: S280 payload"; exit 2; }
( cd "$HERE" && shasum -a 256 -c --quiet SHA256SUMS ) || { echo "STOP: 11-21 stage-1 files changed"; exit 2; }
for d in esp-42i esp-4-2i; do [ -e "$HERE/$d" ] && { echo "STOP: $HERE/$d exists"; exit 2; }; done
[ -e "$HERE/rehearsal/stage1-42i.bin" ] && { echo "STOP: stage1-42i.bin exists (remove it first; it only differs by name from stage1-42.bin)"; exit 2; }
mkdir -p "$HERE/esp-42i" "$HERE/esp-4-2i"
python3 -I - "$HERE/rehearsal/stage1-42.bin" "$HERE/out/stage1.bin" "$HERE/rehearsal/stage1-42i.bin" <<'EOPY'
import sys
a = open(sys.argv[1], "rb").read(); s1 = open(sys.argv[2], "rb").read()
old, new = b"m1n1/nwoas-s264g.bin", b"m1n1/nwoas-s264i.bin"
assert len(old) == len(new) and a.count(old) == 1, "name"
i = a.index(old)
k = a.rfind(b"chainload=", 0, i)
assert k > 0 and s1[:k] == a[:k], "code bytes before the variables differ from stage1.bin"
b = a.replace(old, new)
assert len(b) == len(a) == 2097152
open(sys.argv[3], "wb").write(b)
print("stage1-42i.bin: same code as stage1.bin up to 0x%x, variable %s" % (k, b[k:b.index(b"\n", k)].decode()))
EOPY
python3 -I - "$I" "$HERE/esp-42i/nwoas-s264i.bin" "$AUTO" <<'EOPY'
import sys
open(sys.argv[2], "wb").write(open(sys.argv[1], "rb").read() + b"nwoas_autostart=%d\n" % int(sys.argv[3]) + b"\0\0\0\0")
EOPY
cp "$HERE/esp-42i/nwoas-s264i.bin" "$HERE/esp-4-2i/boot.bin"
cp "$PAY" "$HERE/esp-42i/nwoas-payload.bin"
for b in esp-42i esp-4-2i; do
    [ -e "$FD/manifests/$b.json" ] && { echo "STOP: $FD/manifests/$b.json exists"; exit 2; }
    ( cd "$FD" && python3 -I s243_manifest.py "manifests/$b.json" "$HERE/$b" >/dev/null \
      && python3 -I make_job.py "manifests/$b.json" "C:\\NWOAS\\drop\\$b-a$AUTO" "jobs/$b-deliver.cmd" >/dev/null )
    python3 -I - "$FD/manifests/$b.json" "$b" "$HERE/J-$b-copy.cmd" "$b-a$AUTO" <<'EOPY'
import json, sys
m = json.load(open(sys.argv[1]))
b = sys.argv[2]
drop = sys.argv[4]   # C:\NWOAS\drop\<bundle>-a<autostart> (a new folder per variant; deliveries never overwrite)
names = [a["name"] for a in m["artifacts"]]
hashes = [a["sha256"] for a in m["artifacts"]]
L = ["@echo off", f"echo NWOAS {b.upper()} COPY BEGIN: C:\\NWOAS\\drop\\{drop} -> ESP \\m1n1",
     f'set "T=C:\\NWOAS\\drop\\{drop}"',
     "mountvol S: /S", "if errorlevel 1 (echo NWOAS ESP MOUNT FAIL & exit /b 1)",
     "if not exist S:\\m1n1 mkdir S:\\m1n1",
     "if not exist \"%T%\\before\" mkdir \"%T%\\before\""]
for n in names:
    L.append(f'if exist "S:\\m1n1\\{n}" copy /Y "S:\\m1n1\\{n}" "%T%\\before\\{n}" >nul')
    L.append(f'copy /Y "%T%\\{n}" "S:\\m1n1\\{n}" >nul')
    L.append(f"if errorlevel 1 (echo NWOAS ESP COPY FAIL {n} & mountvol S: /D & exit /b 1)")
ps = ("$n=@(" + ",".join(f"'{n}'" for n in names) + "); $h=@(" + ",".join(f"'{h}'" for h in hashes) + "); $bad=0; "
      "for($i=0;$i -lt $n.Count;$i++){ $f='S:\\m1n1\\'+$n[$i]; $g=(Get-FileHash -LiteralPath $f -Algorithm SHA256).Hash.ToLower(); "
      "if($g -eq $h[$i]){ 'NWOAS ESP READBACK MATCH '+$n[$i]+' '+$g } else { 'NWOAS ESP READBACK MISMATCH '+$n[$i]+' '+$g; $bad=1 } }; exit $bad")
L.append(f'"%SystemRoot%\\System32\\WindowsPowerShell\\v1.0\\powershell.exe" -NoProfile -NonInteractive -Command "{ps}" 2>&1')
L.append("set RB=%errorlevel%")
L.append("dir S:\\m1n1")
L.append("mountvol S: /D")
L.append(f"if not \"%RB%\"==\"0\" (echo NWOAS {b.upper()} COPY FAIL readback & exit /b 1)")
L.append(f"echo NWOAS {b.upper()} COPY COMPLETE")
L.append("exit /b 0")
open(sys.argv[3], "w", newline="\r\n").write("\n".join(L) + "\n")
EOPY
done
( cd "$HERE" && shasum -a 256 esp-42i/* esp-4-2i/* rehearsal/stage1-42i.bin J-esp-42i-copy.cmd J-esp-4-2i-copy.cmd \
  "$FD/jobs/esp-42i-deliver.cmd" "$FD/jobs/esp-4-2i-deliver.cmd" "$FD/manifests/esp-42i.json" "$FD/manifests/esp-4-2i.json" \
  make-esp-s264i.sh ) | sed "s|  $FD/|  ../../file-delivery-s243/|" > "$HERE/SHA256SUMS-s264i"
cat "$HERE/SHA256SUMS-s264i"
