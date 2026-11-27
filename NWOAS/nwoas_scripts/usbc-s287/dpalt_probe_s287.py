#!/usr/bin/env python3
# NWOAS S287: USB-C DisplayPort alt mode probe at the IDLE proxy (no guest), hypervisor binary m1n1-g287A already
# chainloaded (probe-s287.sh does that).  Asks the C side (src/display.c nwoas_usbc_proxy) to bring up
# ATC PHY 1 in DP mode + dcpext + the DP port service and to show the m1n1 framebuffer on the USB-C monitor.
#   python3 -I -B dpalt_probe_s287.py [--flipped] [--dump-only] [--off]
# NOT RUN BY THE AGENT THAT WROTE IT.  HARDWARE-UNVERIFIED.  Never touches ATC PHY 0 / the 0x38 port.
import sys
sys.path.append('/Users/angigyeom/Desktop/DEV/NWOAS/m1n1_windows/proxyclient')
from m1n1.setup import *

P_HV_NWOAS_USBC = 0xc3b
T = "NWOAS-USBC S287 py: "
iface.dev.timeout = 120          # the C side waits up to 10 s for HPD and trains the link inside one request
flipped = 1 if '--flipped' in sys.argv else 0
print(T + "ATC PHY state before:")
p.request(P_HV_NWOAS_USBC, 0, 0)
if '--dump-only' in sys.argv:
    sys.exit(0)
if '--off' in sys.argv:
    r = p.request(P_HV_NWOAS_USBC, 2, 0)
    print(T + "off -> %#x" % r)
    sys.exit(0)
r = p.request(P_HV_NWOAS_USBC, 1, flipped)
if r >> 63:
    print(T + "RESULT FAIL (C side returned %#x)" % r)
    sys.exit(1)
hpd, tcnt, ccnt = (r >> 32) & 1, (r >> 16) & 0xffff, r & 0xffff
print(T + "RESULT %s hpd=%d timing modes=%d colour modes=%d (flipped=%d)" % (
    "PASS" if hpd and tcnt else "FAIL", hpd, tcnt, ccnt, flipped))
print(T + "look at the USB-C monitor: the m1n1 console / logo should be there if the mode set and the swap worked")
sys.exit(0 if hpd and tcnt else 1)
