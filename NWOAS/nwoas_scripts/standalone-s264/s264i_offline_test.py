#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""NWOAS S264I offline test (build host only, no Mac mini).

s264I changes two C defaults (agx_pool_ipa 0xd00000000, pwr WFI|SEC_TICK 100 Hz) and adds the g262U
display latch fix (no planner code).  Items:
1. The whole s264G offline test (s264F chain + auto-start/ESP read) on the s264I source with the Python
   reference set to the daily S269 environment: NWOAS_AGX_POOL_IPA=0xd00000000 (agx_hv2_module.py packs it,
   audio_module.py and bt_module.py check every window against it) and the host config = pack_config_i
   (so "host pack == C s264_default_config bytes" checks the new defaults = what runs without the MacBook).
2. The s264F power test plus the daily case "WFI + SECTICK 100": the real power_module.py CONFIG arguments
   for that environment, encoded, must equal s264i.PWR_DAILY (= the C default).
3. Negative controls: the Python reference with the OLD pool value 0 against the s264I C default must DIFF;
   pack_config_i with pool 0 / pwr 0 must differ from the C default bytes.
usage: s264i_offline_test.py --src <s264I src dir> [--workdir DIR]
"""
import argparse
import os
import shutil
import subprocess
import sys
import tempfile
from pathlib import Path

HERE = Path(__file__).resolve().parent


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--src", type=Path, required=True)
    ap.add_argument("--workdir", type=Path)
    a = ap.parse_args()
    os.environ["S264_SRC"] = str(a.src)          # read by s264_common at import
    sys.path.insert(0, str(HERE))
    import s264_common as C
    import s264f as F
    import s264i as I
    import s264_pyref as R
    import s264_offline_test as T
    import s264c_offline_test as TC
    import s264g_offline_test as TG
    assert Path(C.SRC).resolve() == a.src.resolve(), (C.SRC, a.src)

    work = a.workdir or Path(tempfile.mkdtemp(prefix="s264i-offline-"))
    work.mkdir(parents=True, exist_ok=True)
    rows, ok = [], True
    try:
        # 1. s264G chain with the daily S269 environment and the s264I config
        R.S259_ENV["NWOAS_AGX_POOL_IPA"] = hex(I.POOL_IPA_DAILY)
        F.pack_config_f = lambda **k: I.pack_config_i(**k)
        sys.argv = [sys.argv[0], "--workdir", str(work / "s264g")]
        rc = TG.main()
        rows.append(("s264G offline test on s264I, Python env pool 0xd00000000, config pack_config_i",
                     "SAME" if rc == 0 else "DIFF", f"rc {rc}"))
        ok &= rc == 0

        exe = T.build_host_tool(work)
        res = TC.c_plan(exe, work / "i-default", [])
        good = res["err"] == 0 and res["cfg"] == I.pack_config_i(payload_size=T.PAYLOAD)
        rows.append(("C s264_default_config bytes == pack_config_i (pool 0xd00000000, pwr 0x6403)",
                     "SAME" if good else "DIFF", f"pwr {I.PWR_DAILY:#x}"))
        ok &= good
        st = [s for s in F.E.D.steps_full(res) if s[0] == F.STEP_PWR]
        good = len(st) == 1 and st[0][1:] == (0x3, 100, 0, 0)
        rows.append(("default PWR step = CONFIG(0x3, 100, 0, 0)", "SAME" if good else "DIFF", str(st)))
        ok &= good

        # 2. power test + the daily case
        import s264f_pwr_test as PT
        PT.CASES.append(("daily S269: WFI + SECTICK 100", {"NWOAS_PWR_WFI": "1", "NWOAS_PWR_SECTICK": "100"}))
        pt, perr = PT.run_python({"NWOAS_PWR_WFI": "1", "NWOAS_PWR_SECTICK": "100"}, work)
        cfgs = [e for e in pt if e[0] == "req" and e[1] == PT.PL.OP_CONFIG]
        enc = F.pwr_field(*cfgs[0][2:6]) if (not perr and len(cfgs) == 1) else None
        good = enc == I.PWR_DAILY
        rows.append(("power_module.py CONFIG for WFI=1 SECTICK=100, encoded == s264i.PWR_DAILY",
                     "SAME" if good else "DIFF", f"{cfgs[0][1:] if cfgs else perr} -> {enc}"))
        ok &= good
        sys.argv = [sys.argv[0], "--src", str(a.src), "--workdir", str(work / "pwr")]
        rc = PT.main()
        rows.append(("C power step vs power_module.py (12 cases incl. daily, 3 refused, off, negative)",
                     "SAME" if rc == 0 else "DIFF", f"rc {rc}"))
        ok &= rc == 0

        # 3. negative controls
        R.S259_ENV["NWOAS_AGX_POOL_IPA"] = "0"
        try:
            neg_pool = not T.run_case("chainload, Python pool 0 (negative)", T.chainload_state(T.ADT.read_bytes()),
                                      exe, work / "neg-pool")
        except SystemExit as e:
            neg_pool, _ = True, e
        R.S259_ENV["NWOAS_AGX_POOL_IPA"] = hex(I.POOL_IPA_DAILY)
        neg = {"Python pool 0 vs C default pool 0xd00000000": neg_pool,
               "pack_config_i pool 0": I.pack_config_i(payload_size=T.PAYLOAD, pool_ipa=0) != res["cfg"],
               "pack_config_i pwr 0": I.pack_config_i(payload_size=T.PAYLOAD, pwr=0) != res["cfg"],
               "pack_config_i pwr 0x6402 (SEC_TICK only)": I.pack_config_i(payload_size=T.PAYLOAD, pwr=0x6402) != res["cfg"]}
        for k, v in neg.items():
            print(f"[s264I] negative control '{k}': {'detected' if v else 'NOT DETECTED'}")
        good = all(neg.values())
        rows.append(("negative controls (4)", "SAME" if good else "DIFF",
                     ", ".join(k for k, v in neg.items() if not v) or "all detected"))
        ok &= good

        print("| item | result | detail |\n|---|---|---|")
        for row in rows:
            print(f"| {row[0]} | {row[1]} | {row[2]} |")
        print(f"[s264I] {sum(1 for r in rows if r[1] == 'SAME')}/{len(rows)} SAME")
        print("S264I OFFLINE:", "PASS" if ok else "FAIL")
        return 0 if ok else 1
    finally:
        if not a.workdir:
            shutil.rmtree(work, ignore_errors=True)


if __name__ == "__main__":
    sys.exit(main())
