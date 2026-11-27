# NWOAS S286: copy of display-s285/agx_hv2_module_s285.py (sha256 79860440f95e0ad25c1c18a0975bddd55ae03c17713c461fe34a18f9c86f2f53)
# + NWOAS_DISPLAY_HEADLESS (m1n1-g286A, usbc-s286/README.md).
#   Unset or 0: config bytes and log lines identical to the S285 module (any hypervisor).
#   NWOAS_DISPLAY_HEADLESS=1        flags bit 7 (needs NWOAS_AGX_DCP_SERVICE=1): without a monitor the
#                                   scanout service stands with a virtual 1920x1080 panel instead of
#                                   failing closed, presents retire without DCP while no monitor
#                                   answers, and the S254 watch sets the mode when one appears.
#                                   Only m1n1-g286A or later accepts bit 7; g285A refuses the config
#                                   and this module then stops on its assert.
# NWOAS S285: copy of display-s284/agx_hv2_module_s284.py (sha256 47b794aefa19a168d515f78a4396dda1fa4200ab301f510435b4474aa13139a8)
# + NWOAS_DISPLAY_WATCH_CCNT / NWOAS_DISPLAY_WATCH_DEFER (m1n1-g285A, display-s285/README.md).
#   Both unset or 0: config bytes and log lines identical to the S284 module (any hypervisor).
#   NWOAS_DISPLAY_WATCH_CCNT=1      flags bit 5 (needs NWOAS_AGX_DCP_SERVICE=1): the HDMI reconnect
#                                   watch also treats a changed nonzero colour-mode count as a
#                                   reconnect (g284A: timing-mode count only).
#   NWOAS_DISPLAY_WATCH_DEFER=1     flags bit 6 (needs NWOAS_AGX_DCP_SERVICE=1): a changed GET_HPD
#                                   answer read while another request waited for the watch is kept
#                                   for the next answer (g284A drops a timing-count change there).
#                                   Only m1n1-g285A or later accepts bits 5/6; g284A refuses the
#                                   config and this module then stops on its assert.
# NWOAS S284: copy of gpupool-s283/agx_hv2_module_s283.py (sha256 74e249afdff9b24a210de8af38e72f15b3599dda15719f98e6008b16c5d8fc0e)
# + NWOAS_DISPLAY_MODES / NWOAS_DISPLAY_SIZE_CM (m1n1-g284A, display-s284/README.md).
#   NWOAS_DISPLAY_MODES unset or 0 and NWOAS_DISPLAY_SIZE_CM unset: config bytes and log lines
#                                   identical to the S283 module (any hypervisor).
#   NWOAS_DISPLAY_MODES=1           flags bit 3 (needs NWOAS_AGX_DCP_SERVICE=1): the scanout service
#                                   advertises CAP_DISPLAY_MODES (mode table, CMD_SET_MODE, EDID).
#   NWOAS_DISPLAY_SIZE_CM=WxH       monitor size in whole cm for the synthesized EDID (1..255 each,
#                                   e.g. 71x40 for a 32-inch 16:9), flags bits 16..23 / 24..31;
#                                   needs NWOAS_DISPLAY_MODES=1.  User-supplied, never read from the
#                                   monitor.  Only m1n1-g284A or later accepts bit 3 / bits 16..31;
#                                   g283A refuses the config and this module stops on its assert.
#   NWOAS_DISPLAY_NATIVE=largest    flags bit 4 (needs NWOAS_DISPLAY_MODES=1): the synthesized EDID
#                                   declares the largest settable mode native, so Windows switches
#                                   to it on its own.  Unset / 1080: 1920x1080@60 is native.
# NWOAS S283: copy of port-j274/gpu/hv/tools-hv2/agx_hv2_module.py
# (sha256 7af920a668e0c9459017707951f049362649ba284860f70ba2eebd4bd52dcdb9) + NWOAS_AGX_POOL_SIZE_MIB.
#   NWOAS_AGX_POOL_SIZE_MIB unset or 4096: config bytes and log line identical to the original module
#                                          (any hypervisor).
#   NWOAS_AGX_POOL_SIZE_MIB=<n>            n % 64 == 0, 4096 < n <= 16320, needs NWOAS_AGX_POOL_IPA; goes
#                                          in flags bits 8..15 (n / 64). Only m1n1-g283A or later accepts
#                                          it; g262U refuses the config (unknown flag bits) and this module
#                                          then stops on its assert (nothing started).
# NWOAS gpu-hv2 launcher module (DRAFT, NOT RUN ON HARDWARE).
# run_guest.py -m module; must come AFTER layout-s231/guest_module.py (which shrinks the
# guest mem_size for the low-window backing) and only with an m1n1-gpu-hv2 NWOAS_AGX=1 HV.
# Sends struct nwoas_agx_config (src/nwoas_agx.h, 512 bytes) with P_HV_NWOAS_AGX_CONFIG.
# The HV installs it in hv_start(); every value is re-validated there (fail closed).
#
# Environment:
#   NWOAS_AGX_MODE=log|mediate      (default log)
#   NWOAS_AGX_LOCAL_IPA=0x...       384 MiB local reserve, identity guest RAM (mediate only;
#                                   must match the Mu test payload's reservation)
#   NWOAS_AGX_POOL_IPA=0x...        4 GiB pool window IPA (default 0 = off; upstream J313 0xd00000000)
#   NWOAS_AGX_SCANOUT_INTID=889     synthetic vINTID of the ACPI AGX0 device
#   NWOAS_AGX_BASE_PSTATE=0         override only if the ADT lacks gpu-perf-base-pstate
#   NWOAS_AGX_DCP_SERVICE=1         S251 (mediate + m1n1-g251F or later only): the HV answers the
#                                   scanout window itself (DCP iBoot async swap, ABI v2, time-based
#                                   LATCHED, display power). Unset/0: config bytes identical to S249.
#   NWOAS_AGX_DCP_LATCH_US=17000    S251: LATCHED = APPLIED + this (0 = HV default 17000 us)
#   NWOAS_AGX_DCP_NO_CLEAN=1        S251: skip the HV's cache clean over each presented surface
# README: port-j274/gpu/hv/README-dcp-s251.md
import os, struct

P_HV_NWOAS_AGX_CONFIG = 0xc38
MAGIC, VERSION, SIZE = 0x4741574e, 1, 512
REGION = {"GUEST_RAM": 0, "HEAP": 1, "FIRMWARE": 2, "ADT": 3, "BOOT_ARGS": 4,
          "FRAMEBUFFER": 5, "LOW_MEMORY": 6, "DART_TABLES": 7, "RAMDISK": 8}

mode = {"log": 1, "mediate": 2}[os.environ.get("NWOAS_AGX_MODE", "log")]
local_ipa = int(os.environ.get("NWOAS_AGX_LOCAL_IPA", "0"), 0)
pool_ipa = int(os.environ.get("NWOAS_AGX_POOL_IPA", "0"), 0)
scanout = int(os.environ.get("NWOAS_AGX_SCANOUT_INTID", "889"), 0)
pstate = int(os.environ.get("NWOAS_AGX_BASE_PSTATE", "0"), 0)
assert mode == 1 or local_ipa, "mediate needs NWOAS_AGX_LOCAL_IPA"
# S251 opt-in (src/nwoas_agx.h NWOAS_AGX_CFG_FLAG_DCP_SERVICE / _DCP_NO_CLEAN, field dcp_latch_us)
dcp_service = os.environ.get("NWOAS_AGX_DCP_SERVICE", "0") == "1"
dcp_latch_us = int(os.environ.get("NWOAS_AGX_DCP_LATCH_US", "0"), 0)
dcp_no_clean = os.environ.get("NWOAS_AGX_DCP_NO_CLEAN", "0") == "1"
assert dcp_service or not (dcp_latch_us or dcp_no_clean), "DCP options need NWOAS_AGX_DCP_SERVICE=1"
assert not dcp_service or (mode == 2 and scanout), "DCP service needs mediate and a scanout vINTID"
assert 0 <= dcp_latch_us <= 100000, dcp_latch_us
cfg_flags = (0x2 if dcp_service else 0) | (0x4 if dcp_no_clean else 0)
# S283: pool window size (src/nwoas_agx_pool_size.h of m1n1-g283A)
pool_mib = int(os.environ.get("NWOAS_AGX_POOL_SIZE_MIB", "4096") or "4096", 0)
assert pool_mib % 64 == 0 and 4096 <= pool_mib <= 255 * 64, f"NWOAS_AGX_POOL_SIZE_MIB={pool_mib}"
assert pool_mib == 4096 or pool_ipa, "NWOAS_AGX_POOL_SIZE_MIB needs NWOAS_AGX_POOL_IPA"
if pool_mib != 4096:
    cfg_flags |= (pool_mib // 64) << 8
# S284: display modes (src/nwoas_agx.h NWOAS_AGX_CFG_FLAG_DISPLAY_MODES / _SIZE_CM_* of m1n1-g284A)
display_modes = os.environ.get("NWOAS_DISPLAY_MODES", "0") or "0"
assert display_modes in ("0", "1"), f"NWOAS_DISPLAY_MODES={display_modes}"
display_modes = display_modes == "1"
size_cm = os.environ.get("NWOAS_DISPLAY_SIZE_CM", "")
size_w = size_h = 0
if size_cm:
    assert display_modes, "NWOAS_DISPLAY_SIZE_CM needs NWOAS_DISPLAY_MODES=1"
    parts = size_cm.lower().split("x")
    assert len(parts) == 2 and all(x.isdigit() for x in parts), f"NWOAS_DISPLAY_SIZE_CM={size_cm}"
    size_w, size_h = int(parts[0]), int(parts[1])
    assert 1 <= size_w <= 255 and 1 <= size_h <= 255, f"NWOAS_DISPLAY_SIZE_CM={size_cm}"
assert not display_modes or dcp_service, "NWOAS_DISPLAY_MODES needs NWOAS_AGX_DCP_SERVICE=1"
display_native = os.environ.get("NWOAS_DISPLAY_NATIVE", "") or "1080"
assert display_native in ("1080", "largest"), f"NWOAS_DISPLAY_NATIVE={display_native}"
assert display_modes or display_native == "1080", "NWOAS_DISPLAY_NATIVE needs NWOAS_DISPLAY_MODES=1"
if display_modes:
    cfg_flags |= 0x8 | (0x10 if display_native == "largest" else 0) | (size_w << 16) | (size_h << 24)
# S285: HDMI reconnect watch switches (src/nwoas_agx.h NWOAS_AGX_CFG_FLAG_WATCH_* of m1n1-g285A)
watch_sw = {}
for name in ("NWOAS_DISPLAY_WATCH_CCNT", "NWOAS_DISPLAY_WATCH_DEFER"):
    v = os.environ.get(name, "0") or "0"
    assert v in ("0", "1"), f"{name}={v}"
    watch_sw[name] = v == "1"
assert dcp_service or not any(watch_sw.values()), "NWOAS_DISPLAY_WATCH_* needs NWOAS_AGX_DCP_SERVICE=1"
cfg_flags |= (0x20 if watch_sw["NWOAS_DISPLAY_WATCH_CCNT"] else 0) | \
             (0x40 if watch_sw["NWOAS_DISPLAY_WATCH_DEFER"] else 0)
# S286: headless switch (src/nwoas_agx.h NWOAS_AGX_CFG_FLAG_HEADLESS of m1n1-g286A)
headless = os.environ.get("NWOAS_DISPLAY_HEADLESS", "0") or "0"
assert headless in ("0", "1"), f"NWOAS_DISPLAY_HEADLESS={headless}"
headless = headless == "1"
assert dcp_service or not headless, "NWOAS_DISPLAY_HEADLESS needs NWOAS_AGX_DCP_SERVICE=1"
cfg_flags |= 0x80 if headless else 0

ram_base = hv.phys_base
ram_end = u.ba.phys_base + u.ba.mem_size          # host RAM end; includes the low-window backing
low_backing = ram_end - 0x100000000 - 0x34000      # layout-s231/guest_module.py LOW_BACKING
regions = [("GUEST_RAM", ram_base, ram_end - ram_base),
           ("LOW_MEMORY", low_backing, ram_end - low_backing),
           ("ADT", hv.adt_base, 0x100000),          # HYPOTHESIS: upper bound of the ADT copy
           ("BOOT_ARGS", hv.guest_base + hv.bootargs_off, 0x4000)]
vid = u.ba.video
if vid.base and vid.stride and vid.height:
    regions.append(("FRAMEBUFFER", vid.base, (vid.stride * vid.height + 0x3fff) & ~0x3fff))
assert len(regions) <= 16

snap = struct.pack("<QQQ4Q", ram_base, ram_end - ram_base, hv.entry, 0, 0, 0, 0)
snap += struct.pack("<II", len(regions), 0)
for kind, base, size in regions:
    snap += struct.pack("<IIQQ", REGION[kind], 0, base, size)
snap += b"\0" * (24 * (16 - len(regions)))
hdr = struct.pack("<IIIIQQQIIQII", MAGIC, VERSION, SIZE, mode, u.heap_base, local_ipa, pool_ipa,
                  pstate, cfg_flags, hv.entry, scanout, dcp_latch_us)
blob = hdr + snap
assert len(blob) == SIZE, len(blob)

buf = u.malloc(SIZE)
iface.writemem(buf, blob)
ret = p.request(P_HV_NWOAS_AGX_CONFIG, buf, SIZE)
hv.log(f"HVLOG: NWOAS-AGX config mode={mode} ret={ret} heap_limit={u.heap_base:#x} "
       f"ram={ram_base:#x}..{ram_end:#x} local={local_ipa:#x} pool={pool_ipa:#x} vintid={scanout}")
if pool_mib != 4096:
    hv.log(f"HVLOG: NWOAS-AGX S283 pool window size {pool_mib} MiB flags={cfg_flags:#x} ret={ret}")
if display_modes:
    hv.log(f"HVLOG: NWOAS-AGX S284 display modes flags={cfg_flags:#x} size_cm={size_w}x{size_h} "
           f"native={display_native} ret={ret}")
if any(watch_sw.values()):
    hv.log(f"HVLOG: NWOAS-AGX S285 watch switches flags={cfg_flags:#x} "
           f"ccnt={int(watch_sw['NWOAS_DISPLAY_WATCH_CCNT'])} "
           f"defer={int(watch_sw['NWOAS_DISPLAY_WATCH_DEFER'])} ret={ret}")
if headless:
    hv.log(f"HVLOG: NWOAS-AGX S286 headless requested flags={cfg_flags:#x} ret={ret}")
assert ret == 1, "HV refused the AGX config (see NWOAS-AGX: lines)"
if dcp_service:
    hv.log(f"HVLOG: NWOAS-AGX S251 DCP scanout service requested flags={cfg_flags:#x} "
           f"latch_us={dcp_latch_us or 17000} (HV takes DCP over on the first REGISTER_POOL)")
