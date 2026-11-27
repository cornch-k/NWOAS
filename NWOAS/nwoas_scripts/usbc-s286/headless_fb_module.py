# NWOAS S286 (g286B): when the Mac mini was started without an HDMI monitor, iBoot hands over a 640x1136
# placeholder framebuffer.  With NWOAS_DISPLAY_HEADLESS=1 the hypervisor's display service stands with a virtual
# 1920x1080 panel, so the guest must be told the same size: this module rewrites the guest's (and the launcher's)
# video boot arguments to 1920x1080, stride 7680, at the SAME base (/vram is 21 MiB; 1920x1080x4 needs 7.9 MiB)
# and clears that memory.  run_guest.py -m module; must run BEFORE every module that reads u.ba.video
# (layout, AGX config).  It changes nothing unless ALL of these hold: NWOAS_DISPLAY_HEADLESS=1, the video
# arguments are exactly the 640x1136 placeholder, video.base is the start of /vram and /vram is large enough.
# It never raises.  NOT RUN BY THE AGENT THAT WROTE IT.  HARDWARE-UNVERIFIED.
import os

def _s286_headless_fb():
    T = "HVLOG: NWOAS-FB S286 "
    if (os.environ.get("NWOAS_DISPLAY_HEADLESS", "0") or "0") != "1":
        hv.log(T + "off (NWOAS_DISPLAY_HEADLESS is not 1)")
        return
    v = u.ba.video
    W, H = 1920, 1080
    need = W * 4 * H
    vram_addr, vram_size = u.adt["/vram"].get_reg(0)
    hv.log(T + "video base=%#x %dx%d stride=%d depth=%#x; /vram %#x size %#x" % (
        v.base, v.width, v.height, v.stride, v.depth, vram_addr, vram_size))
    if (v.width, v.height) != (640, 1136):
        hv.log(T + "unchanged: not the 640x1136 placeholder (a monitor was there at boot)")
        return
    if v.base != vram_addr or vram_size < need:
        hv.log(T + "unchanged: base is not /vram or /vram is smaller than %#x" % need)
        return
    # the guest's boot arguments were already written at load time: patch them in place, after checking that
    # the fields are where layout-s231/guest_module.py found them (mem_size at +24 -> video at +40..+80)
    gba = hv.guest_base + hv.bootargs_off
    cur = [p.read64(gba + o) for o in (40, 56, 64, 72)]
    if cur != [v.base, v.stride, 640, 1136]:
        hv.log(T + "unchanged: guest boot argument layout mismatch %r" % ([hex(x) for x in cur],))
        return
    p.memset32(v.base, 0, need)
    p.write64(gba + 56, W * 4)
    p.write64(gba + 64, W)
    p.write64(gba + 72, H)
    chk = [p.read64(gba + o) for o in (56, 64, 72)]
    hv.log(T + "guest boot arguments patched at %#x: stride/width/height = %r" % (gba, chk))
    for ba in (u.ba, hv.tba):
        ba.video.width = W
        ba.video.height = H
        ba.video.stride = W * 4
    hv.log(T + "guest framebuffer is now %dx%d stride %d at %#x (cleared %#x bytes); guest sees %dx%d" % (
        W, H, W * 4, v.base, need, hv.tba.video.width, hv.tba.video.height))

if "hv" in globals() and "u" in globals():
    try:
        _s286_headless_fb()
    except Exception as _e:
        try:
            hv.log("HVLOG: NWOAS-FB S286 FAILED %r (video arguments left as they were)" % (_e,))
        except Exception:
            pass
