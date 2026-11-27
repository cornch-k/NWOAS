#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
# NWOAS S286 step 2 probe (DRAFT, NOT RUN): does the external display coprocessor (dcpext) of the J274 start
# through its iBoot interface, does its DP port service take "connect to ATC1 DP PHY", and does it then report
# a monitor (HPD, timing modes)?  Adapted from m1n1_windows/proxyclient/experiments/dcpext_iboot.py (upstream m1n1,
# MIT; that file is for dcpext0/ATC0 of another machine and ends in an interactive shell): J274 node names
# (/arm-io/dcpext, dart-dcpext, dart-dispext0), ATC1 (= the USB-C port that is not the MacBook link), bounded
# waits, no mode set, no surface, no shell.
#
# ONLY at the idle proxy (Mac mini in m1n1 stage 1, NO hypervisor / Windows running), with the monitor plugged in
# the 0x3f port.  It starts a second RTKit coprocessor and touches nothing of the main display (dcp / HDMI).
# Afterwards reboot the Mac mini before starting Windows (the launcher's idle start does that).
#   M1N1DEVICE=/dev/cu.usbmodem... python3 -I -B dcpext_probe_s286.py
# HARDWARE-UNVERIFIED.  A step that waits forever = the answer "that service never appeared": stop with Ctrl-C.
import sys, pathlib, time
sys.path.append('/Users/angigyeom/Desktop/DEV/NWOAS/m1n1_windows/proxyclient')

from m1n1.setup import *
from m1n1.hw.dart import DART
from m1n1.fw.dcp.iboot import DCPIBootClient
from m1n1.fw.dcp.dcpav import *

T = "NWOAS-USBC S286 dcpext: "
node = u.adt["/arm-io/dcpext"]
nub = node[0]
print(T + "nub running=%s pre-loaded=%s segment-ranges=%d bytes" % (
    getattr(nub, "running", "?"), getattr(nub, "pre_loaded", "?"), len(bytes(getattr(nub, "segment_ranges", b"")))))
phy = u.adt["/arm-io/atc-phy1"].get_reg(0)[0]
def phyline(tag):
    print(T + "%s atc-phy1 LANE_MODE=%#x CROSSBAR=%#x POWER_STAT=%#x" % (
        tag, p.read32(phy + 0x48), p.read32(phy + 0x4c), p.read32(phy + 0x20004)))
phyline("before")

dart = DART.from_adt(u, "arm-io/dart-dcpext")
disp_dart = DART.from_adt(u, "arm-io/dart-dispext0")
dcp = DCPIBootClient(u, node.get_reg(0)[0], dart, disp_dart)
dcp.dva_offset = getattr(nub, "asc_dram_mask", 0)

dcp.start()
for ep in (0x20, 0x23, 0x24, 0x27, 0x2a):
    dcp.start_ep(ep)
print(T + "RTKit started, endpoints started")
dcp.system.wait_for("system")
dcp.iboot.wait_for("disp0")
print(T + "iBoot interface (disp0) is there")
dcp.dpport.wait_for("port0")
print(T + "DP port service port0 is there")
hpd, ntim, ncolor = dcp.iboot.disp0.getModeCount()
print(T + "before connect: hpd=%s timing=%s colour=%s" % (hpd, ntim, ncolor))

dcp.dpport.port0.open()
dcp.dpport.port0.displayRequest()
dcp.dpport.port0.connectTo(True, ATC1, DPPHY, 0)
print(T + "connectTo(ATC1, DPPHY) sent")
phyline("after connect")

t_end = time.time() + 20
last = None
while time.time() < t_end:
    cur = dcp.iboot.disp0.getModeCount()
    if cur != last:
        print(T + "t=%.1fs hpd=%s timing=%s colour=%s" % (20 - (t_end - time.time()), *cur))
        last = cur
    if cur[0]:
        break
    time.sleep(0.5)
phyline("end")
if last and last[0]:
    print(T + "RESULT monitor seen by dcpext: timing modes follow")
    print(dcp.iboot.disp0.getTimingModes())
else:
    print(T + "RESULT no HPD from dcpext in 20 s (expected while the ATC PHY is not in DP mode: README ch. 4)")
dcp.stop(1)
p.pmgr_reset(0, "DISPEXT_CPU0")
print(T + "stopped")
