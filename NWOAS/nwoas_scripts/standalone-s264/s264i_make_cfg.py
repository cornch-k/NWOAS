#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""NWOAS S264I: write a 192-byte m1n1/nwoas-s264.cfg for the 4-2 auto-start (no MacBook).

Without this file the auto-start uses s264_default_config() (s264I: GPU pool on, power WFI + tick 100 Hz).
A pool-off boot (driver installs, RESULT-2775 / bt-s268 rule) needs the file:
    python3 -I s264i_make_cfg.py --no-pool <out file>
payload_ptr / payload_size are written as 0 / 33669120: the auto-start replaces both with the ESP payload it
read and adds the FATAL exception policy (nwoas_s264_auto.c s264_auto_compose).  Writes only <out file>.
"""
import argparse
import sys
from pathlib import Path

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE))
import s264i as I  # noqa: E402


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("out", type=Path)
    ap.add_argument("--no-pool", action="store_true", help="agx_pool_ipa 0 (pool window off)")
    ap.add_argument("--pwr0", action="store_true", help="pwr 0 (every NWOAS_PWR_* off)")
    a = ap.parse_args()
    if a.out.exists():
        raise SystemExit(f"STOP: {a.out} exists")
    cfg = I.pack_config_i(pwr=0 if a.pwr0 else I.PWR_DAILY, pool_ipa=0 if a.no_pool else I.POOL_IPA_DAILY)
    a.out.write_bytes(cfg)
    print(f"{a.out}: {len(cfg)} B (pool {'off' if a.no_pool else 'on'}, pwr {0 if a.pwr0 else I.PWR_DAILY:#x})")


if __name__ == "__main__":
    sys.exit(main())
