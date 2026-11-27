# SPDX-License-Identifier: MIT
"""NWOAS S284 host test (no device): agx_hv2_module_s284.py vs gpupool-s283/agx_hv2_module_s283.py
(itself byte-identical to the original module at its defaults, gpupool-s283/hosttest).
Both run with the fake hv/u/p/iface of the S283 test (11-27 09:18 daily boot values).
  python3 -I test_module_blob_s284.py
"""
import importlib.util
import struct
import sys
from pathlib import Path

HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[2]
S283 = ROOT / "nwoas_scripts/gpupool-s283/agx_hv2_module_s283.py"
NEW = HERE.parent / "agx_hv2_module_s284.py"
spec = importlib.util.spec_from_file_location("blob283", ROOT / "nwoas_scripts/gpupool-s283/hosttest/test_module_blob.py")
# reuse run()/raises() of the S283 test without executing its checks: copy the two functions
src = spec.origin and Path(spec.origin).read_text()
head = src.split("o, ol = run(ORIG, DAILY)")[0]
g = {"__name__": "blob283", "__file__": spec.origin}
exec(compile(head, spec.origin, "exec"), g)
run, raises, DAILY = g["run"], g["raises"], g["DAILY"]
EXTRA = ("NWOAS_DISPLAY_MODES", "NWOAS_DISPLAY_SIZE_CM", "NWOAS_DISPLAY_NATIVE")

fails = total = 0


def check(cond, msg):
    global fails, total
    total += 1
    fails += 0 if cond else 1
    print(("ok   " if cond else "FAIL ") + msg)


def run2(path, env):
    import os
    for k in EXTRA:
        os.environ.pop(k, None)
    return run(path, env)


def raises2(path, env):
    import os
    for k in EXTRA:
        os.environ.pop(k, None)
    return raises(path, env)


o, ol = run2(S283, DAILY)
for env in (DAILY, dict(DAILY, NWOAS_DISPLAY_MODES="0"), dict(DAILY, NWOAS_DISPLAY_MODES=""),
            dict(DAILY, NWOAS_AGX_POOL_SIZE_MIB="6144")):
    oo, ool = run2(S283, env)
    n, nl = run2(NEW, env)
    check(n == oo and nl == ool, f"{sorted(set(env) - set(DAILY)) or 'daily'}: blob and log identical to S283")
check(run2(NEW, {}) == run2(S283, {}), "no environment (log mode): identical")

n, nl = run2(NEW, dict(DAILY, NWOAS_DISPLAY_MODES="1"))
flags = struct.unpack_from("<I", n["blob"], 44)[0]
diff = [i for i in range(512) if n["blob"][i] != o["blob"][i]]
check(flags == 0x2 | 0x8 and diff == [44], f"modes on: flags {flags:#x} = 0xa, only byte 44 differs ({diff})")
check(flags & ~(0x7 | 0xff00) != 0, "modes on: g283A's check (flags & ~(0x7 | 0xff00)) would refuse it")
check(any("S284 display modes flags=0xa size_cm=0x0" in s for s in nl), "modes on: HVLOG line")

n, nl = run2(NEW, dict(DAILY, NWOAS_DISPLAY_MODES="1", NWOAS_DISPLAY_SIZE_CM="71x40"))
flags = struct.unpack_from("<I", n["blob"], 44)[0]
diff = [i for i in range(512) if n["blob"][i] != o["blob"][i]]
check(flags == 0x2 | 0x8 | 71 << 16 | 40 << 24 and diff == [44, 46, 47],
      f"71x40 cm: flags {flags:#x}, bytes {diff}")
check(any("size_cm=71x40" in s for s in nl), "71x40 cm: HVLOG line")
n, _ = run2(NEW, dict(DAILY, NWOAS_DISPLAY_MODES="1", NWOAS_DISPLAY_SIZE_CM="71X40", NWOAS_AGX_POOL_SIZE_MIB="6144"))
flags = struct.unpack_from("<I", n["blob"], 44)[0]
check(flags == 0x2 | 0x8 | 96 << 8 | 71 << 16 | 40 << 24, f"with pool 6144: flags {flags:#x}")

n, nl = run2(NEW, dict(DAILY, NWOAS_DISPLAY_MODES="1", NWOAS_DISPLAY_NATIVE="largest"))
flags = struct.unpack_from("<I", n["blob"], 44)[0]
check(flags == 0x2 | 0x8 | 0x10 and any("native=largest" in s for s in nl), f"native=largest: flags {flags:#x}")
n2, _ = run2(NEW, dict(DAILY, NWOAS_DISPLAY_MODES="1", NWOAS_DISPLAY_NATIVE="1080"))
n3, _ = run2(NEW, dict(DAILY, NWOAS_DISPLAY_MODES="1"))
check(n2 == n3, "native=1080 = default")

for bad in (dict(NWOAS_DISPLAY_MODES="2"), dict(NWOAS_DISPLAY_NATIVE="largest"),
            dict(NWOAS_DISPLAY_MODES="1", NWOAS_DISPLAY_NATIVE="4k"), dict(NWOAS_DISPLAY_MODES="yes"),
            dict(NWOAS_DISPLAY_SIZE_CM="71x40"),
            dict(NWOAS_DISPLAY_MODES="1", NWOAS_DISPLAY_SIZE_CM="0x40"),
            dict(NWOAS_DISPLAY_MODES="1", NWOAS_DISPLAY_SIZE_CM="256x40"),
            dict(NWOAS_DISPLAY_MODES="1", NWOAS_DISPLAY_SIZE_CM="71"),
            dict(NWOAS_DISPLAY_MODES="1", NWOAS_DISPLAY_SIZE_CM="71.5x40"),
            dict(NWOAS_DISPLAY_MODES="1", NWOAS_AGX_DCP_SERVICE="0")):
    check(raises2(NEW, dict(DAILY, **bad)), f"{bad} refused by the module")

print(f"MODULE BLOB S284 TEST: {'FAIL' if fails else 'PASS'} ({total - fails}/{total})")
sys.exit(1 if fails else 0)
