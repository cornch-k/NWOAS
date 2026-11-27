# SPDX-License-Identifier: MIT
"""NWOAS S283 host test (no device): agx_hv2_module_s283.py vs the original agx_hv2_module.py.

Both modules are executed with fake hv/u/p/iface objects (the values of the 11-27 09:18 daily boot)
and the 512-byte struct nwoas_agx_config they send is compared.
  python3 -I test_module_blob.py
"""
import os
import struct
import sys
from pathlib import Path
from types import SimpleNamespace as NS

HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[2]
ORIG = ROOT / "port-j274/gpu/hv/tools-hv2/agx_hv2_module.py"
NEW = HERE.parent / "agx_hv2_module_s283.py"
DAILY = {"NWOAS_AGX_MODE": "mediate", "NWOAS_AGX_LOCAL_IPA": "0xa00000000", "NWOAS_AGX_BASE_PSTATE": "3",
         "NWOAS_AGX_POOL_IPA": "0xd00000000", "NWOAS_AGX_SCANOUT_INTID": "889", "NWOAS_AGX_DCP_SERVICE": "1"}
KEYS = [k for k in os.environ if k.startswith("NWOAS_AGX_")]

fails = total = 0


def check(cond, msg):
    global fails, total
    total += 1
    fails += 0 if cond else 1
    print(("ok   " if cond else "FAIL ") + msg)


def run(path, env):
    for k in KEYS + list(DAILY) + ["NWOAS_AGX_POOL_SIZE_MIB"]:
        os.environ.pop(k, None)
    os.environ.update(env)
    sent, logs = {}, []
    hv = NS(phys_base=0x83c0e8000, entry=0x83c0e8800, adt_base=0x83a000000, guest_base=0x83c0e8000,
            bootargs_off=0x4000, log=logs.append)
    u = NS(heap_base=0x80c0e8000, malloc=lambda n: 0x80c000000,
           ba=NS(phys_base=0x800000000, mem_size=0x400000000,
                 video=NS(base=0xbe3f60000, stride=0x2000, height=1080)))
    iface = NS(writemem=lambda a, b: sent.__setitem__("blob", bytes(b)))

    def request(cmd, buf, size):
        sent["cmd"], sent["size"] = cmd, size
        return 1
    g = {"hv": hv, "u": u, "p": NS(request=request), "iface": iface, "__name__": "agxmod"}
    exec(compile(path.read_text(), str(path), "exec"), g)
    return sent, logs


def raises(path, env):
    try:
        run(path, env)
    except AssertionError:
        return True
    return False


o, ol = run(ORIG, DAILY)
for v in (None, "4096", ""):
    env = dict(DAILY) if v is None else dict(DAILY, NWOAS_AGX_POOL_SIZE_MIB=v)
    n, nl = run(NEW, env)
    check(n == o and nl == ol and len(n["blob"]) == 512,
          f"daily env, NWOAS_AGX_POOL_SIZE_MIB={v!r}: blob and log line identical to the original module")
o0, _ = run(ORIG, dict(DAILY, NWOAS_AGX_POOL_IPA="0"))
n0, _ = run(NEW, dict(DAILY, NWOAS_AGX_POOL_IPA="0"))
check(o0 == n0, "pool off (NWOAS_AGX_POOL_IPA=0): identical")
ol_, _ = run(ORIG, {})
nl_, _ = run(NEW, {})
check(ol_ == nl_, "no environment (log mode): identical")

for mib, units in ((6144, 96), (8192, 128), (4160, 65)):
    n, nl = run(NEW, dict(DAILY, NWOAS_AGX_POOL_SIZE_MIB=str(mib)))
    flags = struct.unpack_from("<I", n["blob"], 44)[0]
    diff = [i for i in range(512) if n["blob"][i] != o["blob"][i]]
    check(flags == 0x2 | (units << 8) and diff == [45] and len(n["blob"]) == 512,
          f"{mib} MiB: flags {flags:#x} = 0x2 | {units} << 8, only byte 45 differs (bytes {diff})")
    check(flags & ~0x7 != 0, f"{mib} MiB: g262U's check (flags & ~0x7) would refuse it")
    check(any(f"pool window size {mib} MiB" in s for s in nl), f"{mib} MiB: extra HVLOG line")
    check(struct.unpack_from("<Q", n["blob"], 32)[0] == 0xd00000000, f"{mib} MiB: pool IPA field unchanged")

for bad in ("4000", "4095", "2048", "16384", "6100"):
    check(raises(NEW, dict(DAILY, NWOAS_AGX_POOL_SIZE_MIB=bad)), f"NWOAS_AGX_POOL_SIZE_MIB={bad} refused by the module")
check(raises(NEW, dict(DAILY, NWOAS_AGX_POOL_IPA="0", NWOAS_AGX_POOL_SIZE_MIB="6144")),
      "size without a pool IPA refused by the module")

print(f"MODULE BLOB TEST: {'FAIL' if fails else 'PASS'} ({total - fails}/{total})")
sys.exit(1 if fails else 0)
