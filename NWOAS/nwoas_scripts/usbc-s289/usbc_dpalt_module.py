# NWOAS S289 (g289A): copy of usbc-s288/usbc_dpalt_module.py + the cable watch and "armed without a cable":
#   NWOAS_DISPLAY_USBC=1     USB-C output; with no cable (or the monitor off) dcpext and the PHY are still
#                            brought up, Windows starts without a monitor and the hypervisor's cable watch
#                            connects the monitor when it appears (needs NWOAS_DISPLAY_HEADLESS=1 for that)
#   NWOAS_DISPLAY_USBC=auto  the same, but only if no HDMI monitor was there at boot (HDMI wins)
#   NWOAS_DISPLAY_USBC_WATCH=0   no cable watch (g288A behaviour: output only if the cable is there at start)
# NWOAS S288 (g288A): bring the USB-C DisplayPort alt mode output up BEFORE the guest starts, so that the
# hypervisor's display service (and the guest's boot framebuffer) drive the USB-C monitor instead of HDMI.
# run_guest.py -m module.  Order: AFTER usbc-s286/usbc_module.py (its S286Bus class reads the CD3217),
# BEFORE usbc-s286/headless_fb_module.py (which then tells the guest the 1920x1080 framebuffer).
#   NWOAS_DISPLAY_USBC=0     (default) do nothing: g288A behaves as g286B
#   NWOAS_DISPLAY_USBC=1     always try
#   NWOAS_DISPLAY_USBC=auto  only if no HDMI monitor was there at boot (video boot arguments are the 640x1136
#                            placeholder) AND the CD3217 of the 0x3f port reports a DisplayPort connection
# What it does when on: P_HV_NWOAS_USBC (0xc3b) op 1, a0 = flipped | 2: the C side (src/display.c
# nwoas_usbc_proxy) powers ATC PHY 1 up in DP mode, selects the display crossbar, starts dcpext, connects the DP
# port service, asks for 1920x1080@60 and shows the framebuffer -- the sequence that passed on 2026-11-27 23:20
# (usbc-s287) -- and leaves dcpext running; the display service then takes that DCP over.
# The plug orientation comes from CD3217 Status bit 4 (read only).  Never raises; never touches port 0.
# NOT RUN BY THE AGENT THAT WROTE IT.  HARDWARE-UNVERIFIED (with a guest).
import os

def _s288_dpalt():
    T = "HVLOG: NWOAS-USBC S288 "
    sw = os.environ.get("NWOAS_DISPLAY_USBC", "0") or "0"
    if sw not in ("0", "1", "auto"):
        hv.log(T + "NWOAS_DISPLAY_USBC=%r is not 0, 1 or auto: off" % sw)
        return
    if sw == "0":
        hv.log(T + "off (NWOAS_DISPLAY_USBC=0)")
        return
    from m1n1.hw.i2c import I2CRegs
    bus = S286Bus(I2CRegs(u, u.adt["/arm-io/i2c0"].get_reg(0)[0]), False)   # read only
    bus.begin()
    try:
        st = int.from_bytes(bus.read(0x3f, 0x1a, 4)[1], "little")
        ds = int.from_bytes(bus.read(0x3f, 0x5f, 4)[1], "little")
    finally:
        bus.end()
    plug, flipped, dp_conn, hpd = st & 1, (st >> 4) & 1, (ds >> 8) & 1, (ds >> 15) & 1
    pin = (((ds >> 10) & 3) << 1) | ((ds >> 5) & 1)        # 2 = C (4 lanes), 3 = D (2 lanes + USB3)
    placeholder = (u.ba.video.width, u.ba.video.height) == (640, 1136)
    hv.log(T + "CD3217 0x3f status=%#x data=%#x: plug=%d flipped=%d dp_conn=%d hpd=%d pin=%d; boot video %dx%d" % (
        st, ds, plug, flipped, dp_conn, hpd, pin, u.ba.video.width, u.ba.video.height))
    watch = (os.environ.get("NWOAS_DISPLAY_USBC_WATCH", "1") or "1") == "1"
    headless = (os.environ.get("NWOAS_DISPLAY_HEADLESS", "0") or "0") == "1"
    if sw == "auto" and not placeholder:
        hv.log(T + "not started (auto): an HDMI monitor was there at boot, HDMI is used")
        return
    if dp_conn and pin != 2:
        hv.log(T + "not started: pin assignment %d is not C (only 4-lane DP is implemented)" % pin)
        return
    cable = bool(plug and dp_conn and hpd)
    if not cable:
        if not (watch and headless):
            hv.log(T + "not started: no DisplayPort monitor on the 0x3f port (and no cable watch / headless switch)")
            return
        old = iface.dev.timeout
        iface.dev.timeout = 120
        try:
            r = p.request(0xc3b, 1, 2 | 4)          # 1080p window, no cable: no HPD, no 10 s wait
        finally:
            iface.dev.timeout = old
        if r >> 63:
            hv.log(T + "FAILED: dcpext did not start without a cable (%#x); USB-C output off" % r)
            p.request(0xc3b, 2, 0)
            return
        w = p.request(0xc3b, 4, 2)
        hv.log(T + "USB-C output ARMED WITHOUT A CABLE (dcpext up, cable watch ret=%#x): Windows starts without a "
                   "monitor; plug the monitor in any time" % w)
        return
    old = iface.dev.timeout
    iface.dev.timeout = 120
    try:
        r = p.request(0xc3b, 1, flipped | 2)
    finally:
        iface.dev.timeout = old
    if r >> 63:
        hv.log(T + "FAILED: C side returned %#x; USB-C output is off, Windows starts as with g286B" % r)
        p.request(0xc3b, 2, 0)
        return
    h, tcnt, ccnt = (r >> 32) & 1, (r >> 16) & 0xffff, r & 0xffff
    if not (h and tcnt):
        hv.log(T + "FAILED: dcpext saw no monitor (hpd=%d modes=%d); turning the USB-C output off again" % (h, tcnt))
        p.request(0xc3b, 2, 0)
        return
    hv.log(T + "USB-C output UP: hpd=1 timing modes=%d colour modes=%d; the display service will take dcpext over" % (tcnt, ccnt))
    if watch:
        w = p.request(0xc3b, 4, 1 | 2)
        hv.log(T + "cable watch armed (ret=%#x): unplug / replug / monitor power is followed" % w)

if "hv" in globals() and "u" in globals():
    try:
        _s288_dpalt()
    except Exception as _e:
        try:
            hv.log("HVLOG: NWOAS-USBC S288 FAILED %r (Windows starts without the USB-C output)" % (_e,))
        except Exception:
            pass
