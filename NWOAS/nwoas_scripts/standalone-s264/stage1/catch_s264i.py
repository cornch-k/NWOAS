#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""NWOAS 4-2 (s264I, 2026-11-26): catch the s264I auto-start window from the MacBook.
Imports first (so no import time is spent inside the window), then: wait until the proxy device disappears
(the jump / reboot), wait until it reappears, then immediately open it and send one proxy nop (= host bytes:
s264I's auto-start is cancelled, uartproxy.c "host seen").  Prints one JSON line with the timings (s since start):
  {"gone": .., "appear": .., "first_try": .., "answered": .., "tries": n, "catch_ms": answered - appear}
Exit 0 answered, 3 device never disappeared, 4 never reappeared, 5 no answer within 10 s of reappearing.
Needs M1N1DEVICE and PYTHONPATH=<m1n1_windows>/proxyclient.  Writes nothing to the Mac mini memory.
"""
import json
import os
import signal
import sys
import time

from m1n1.proxy import UartInterface, M1N1Proxy


class _Late(Exception):
    pass


def _alarm(*_):
    raise _Late()


def main():
    dev = os.environ["M1N1DEVICE"]
    gone_wait = float(sys.argv[1]) if len(sys.argv) > 1 else 20.0
    t0 = time.monotonic()
    r = {"gone": None, "appear": None, "first_try": None, "answered": None, "tries": 0}
    while time.monotonic() - t0 < gone_wait:
        if not os.path.exists(dev):
            r["gone"] = round(time.monotonic() - t0, 3)
            break
        time.sleep(0.002)
    if r["gone"] is None:
        print(json.dumps(r)); return 3
    while time.monotonic() - t0 < gone_wait + 90:
        if os.path.exists(dev):
            r["appear"] = round(time.monotonic() - t0, 3)
            break
        time.sleep(0.002)
    if r["appear"] is None:
        print(json.dumps(r)); return 4
    signal.signal(signal.SIGALRM, _alarm)
    appear_abs = t0 + r["appear"]
    while time.monotonic() - appear_abs < 10.0:
        r["tries"] += 1
        if r["first_try"] is None:
            r["first_try"] = round(time.monotonic() - t0, 3)
        iface = None
        try:
            signal.setitimer(signal.ITIMER_REAL, 1.0)
            iface = UartInterface()
            M1N1Proxy(iface, debug=False).nop()
            signal.setitimer(signal.ITIMER_REAL, 0)
            r["answered"] = round(time.monotonic() - t0, 3)
            break
        except Exception:
            signal.setitimer(signal.ITIMER_REAL, 0)
            time.sleep(0.01)
        finally:
            try:
                if iface is not None:
                    iface.dev.close()
            except Exception:
                pass
    if r["answered"] is not None:
        r["catch_ms"] = int((r["answered"] - r["appear"]) * 1000)
    print(json.dumps(r))
    return 0 if r["answered"] is not None else 5


if __name__ == "__main__":
    sys.exit(main())
