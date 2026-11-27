# SPDX-License-Identifier: MIT
"""NWOAS S285 host test (no device): agx_hv2_module_s285.py vs display-s284/agx_hv2_module_s284.py
(itself identical to the S283 module at its defaults, display-s284/hosttest/test_module_blob_s284.py).
Both run with the fake hv/u/p/iface of the S283 test (11-27 09:18 daily boot values).
  python3 -I test_module_blob_s285.py
"""
import importlib.util
import struct
import sys
from pathlib import Path

HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[2]
S284 = ROOT / "nwoas_scripts/display-s284/agx_hv2_module_s284.py"
NEW = HERE.parent / "agx_hv2_module_s285.py"
spec = importlib.util.spec_from_file_location("blob283", ROOT / "nwoas_scripts/gpupool-s283/hosttest/test_module_blob.py")
src = spec.origin and Path(spec.origin).read_text()
head = src.split("o, ol = run(ORIG, DAILY)")[0]
g = {"__name__": "blob283", "__file__": spec.origin}
exec(compile(head, spec.origin, "exec"), g)
run, raises, DAILY = g["run"], g["raises"], g["DAILY"]
EXTRA = ("NWOAS_DISPLAY_MODES", "NWOAS_DISPLAY_SIZE_CM", "NWOAS_DISPLAY_NATIVE",
         "NWOAS_DISPLAY_WATCH_CCNT", "NWOAS_DISPLAY_WATCH_DEFER")

fails = total = 0


def check(cond, msg):
    global fails, total
    total += 1
    fails += 0 if cond else 1
    print(("ok   " if cond else "FAIL ") + msg)


def clean():
    import os
    for k in EXTRA:
        os.environ.pop(k, None)


def run2(path, env):
    clean()
    return run(path, env)


def raises2(path, env):
    clean()
    return raises(path, env)


o, _ = run2(S284, DAILY)
for env in (DAILY, dict(DAILY, NWOAS_DISPLAY_WATCH_CCNT="0", NWOAS_DISPLAY_WATCH_DEFER="0"),
            dict(DAILY, NWOAS_DISPLAY_WATCH_CCNT="", NWOAS_DISPLAY_WATCH_DEFER=""),
            dict(DAILY, NWOAS_DISPLAY_MODES="1", NWOAS_DISPLAY_SIZE_CM="71x40"),
            dict(DAILY, NWOAS_AGX_POOL_SIZE_MIB="6144")):
    oo, ool = run2(S284, env)
    n, nl = run2(NEW, env)
    check(n == oo and nl == ool, f"{sorted(set(env) - set(DAILY)) or 'daily'}: blob and log identical to S284")
check(run2(NEW, {}) == run2(S284, {}), "no environment (log mode): identical")

for name, bit in (("NWOAS_DISPLAY_WATCH_CCNT", 0x20), ("NWOAS_DISPLAY_WATCH_DEFER", 0x40)):
    n, nl = run2(NEW, dict(DAILY, **{name: "1"}))
    flags = struct.unpack_from("<I", n["blob"], 44)[0]
    diff = [i for i in range(512) if n["blob"][i] != o["blob"][i]]
    check(flags == 0x2 | bit and diff == [44], f"{name}=1: flags {flags:#x}, only byte 44 differs ({diff})")
    # g284A's check: flags & ~(KNOWN 0x7 | pool 0xff00 | modes 0x8 | largest 0x10 | size 0xffff0000)
    check(flags & ~(0x7 | 0xff00 | 0x8 | 0x10 | 0xffff0000) != 0, f"{name}=1: g284A would refuse it")
    check(any("S285 watch switches" in s for s in nl), f"{name}=1: HVLOG line")
n, _ = run2(NEW, dict(DAILY, NWOAS_DISPLAY_WATCH_CCNT="1", NWOAS_DISPLAY_WATCH_DEFER="1",
                      NWOAS_DISPLAY_MODES="1", NWOAS_DISPLAY_SIZE_CM="71x40"))
flags = struct.unpack_from("<I", n["blob"], 44)[0]
check(flags == 0x2 | 0x8 | 0x20 | 0x40 | 71 << 16 | 40 << 24, f"both + modes 71x40: flags {flags:#x}")

for bad in (dict(NWOAS_DISPLAY_WATCH_CCNT="2"), dict(NWOAS_DISPLAY_WATCH_DEFER="yes"),
            dict(NWOAS_DISPLAY_WATCH_CCNT="1", NWOAS_AGX_DCP_SERVICE="0"),
            dict(NWOAS_DISPLAY_WATCH_DEFER="1", NWOAS_AGX_DCP_SERVICE="0")):
    check(raises2(NEW, dict(DAILY, **bad)), f"{bad} refused by the module")

print(f"MODULE BLOB S285 TEST: {'FAIL' if fails else 'PASS'} ({total - fails}/{total})")
sys.exit(1 if fails else 0)
