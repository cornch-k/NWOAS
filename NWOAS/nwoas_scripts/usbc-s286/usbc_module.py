# NWOAS S286: USB-C port controller (CD3217) record before the guest starts.  run_guest.py -m module.
# Needs no new hypervisor: it only uses the proxy (m1n1/hw/i2c.py register map of /arm-io/i2c0).
#
# What it does (all lines start with "HVLOG: NWOAS-USBC S286" in the launcher log):
#   1. reads the CD3217 registers of BOTH ports as raw bytes (0x38 = MacBook link: READ ONLY, a short list;
#      0x3f = the other port: the short list + optionally every register 0x00..0x7f),
#   2. prints a decoded summary (plug / role / VBUS / data status / DisplayPort alt mode / HPD),
#   3. reads (never writes) the ATC PHY 1 lane / crossbar registers and the ADT facts of dcpext,
#   4. optional, 0x3f ONLY, off by default: NWOAS_USBC_FIX commands, then the same record again.
# It never raises: any error is logged and Windows starts as without the module.
#
# Environment:
#   NWOAS_USBC=0                   do nothing at all (one log line)
#   NWOAS_USBC_SWEEP=1 (default)   also read every register 0x00..0x7f of 0x3f (about 10 s); 0 = short list only
#   NWOAS_USBC_PRE_WAIT=<sec>      after the record, poll 0x3f Status/PowerStatus/DataStatus for <sec> seconds
#                                  and log every change (to watch a plug / unplug before Windows), default 0
#   NWOAS_USBC_FIX=a,b,...         0x3f only, in order, default empty:
#        ssps   4CC "SSPS" data 00 (system power state S0; what the HV does at boot when the state is not 0)
#        disc   4CC "DISC" data 01 (simulated unplug, the chip re-attaches after 1 s and redoes PD + alt modes)
#        gaid   4CC "Gaid" (warm restart of the chip firmware) -- last resort
#   Every write goes through _wr(), which refuses any address other than 0x3f and refuses everything unless
#   the proxy runs on USB0 and the ADT says hpm0 = 0x38 / hpm1 = 0x3f.
#
# Register numbers / bit names: Linux drivers/usb/typec/tipd (core.c, tps6598x.h; read 2026-11-27, names only,
# no code taken) and TI TPS6598x host interface.  The CD3217 firmware is Apple's: the DECODED line is a
# HYPOTHESIS about the layout, the RAW bytes are the record.
# NOT RUN BY THE AGENT THAT WROTE IT.  HARDWARE-UNVERIFIED.
import os, time

_S286 = "HVLOG: NWOAS-USBC S286 "
_A_LINK, _A_PORT = 0x38, 0x3f
_TX_START, _TX_STOP, _TX_READ = 1 << 8, 1 << 9, 1 << 10   # m1n1/hw/i2c.py R_MTXFIFO bit numbers

# (name, register, bytes to ask for)
_S286_REGS = (
    ("Mode", 0x03, 4), ("Version", 0x0f, 4), ("IntEvent1", 0x14, 11), ("IntMask1", 0x16, 11),
    ("Status", 0x1a, 5), ("PowerState", 0x20, 1), ("SysConf", 0x28, 17), ("CtrlConf", 0x29, 5),
    ("BootFlags", 0x2d, 12), ("RxSrcCaps", 0x30, 29), ("RxSnkCaps", 0x31, 29), ("TxSrcCaps", 0x32, 31),
    ("TxSnkCaps", 0x33, 29), ("ActivePDO", 0x34, 6), ("ActiveRDO", 0x35, 4), ("SinkReqRDO", 0x36, 4),
    ("PowerStatus", 0x3f, 2), ("PDStatus", 0x40, 4), ("TxIdentity", 0x47, 49), ("RxIdentitySOP", 0x48, 49),
    ("RxIdentitySOPp", 0x49, 49), ("RxAttention", 0x4e, 29), ("RxVDM", 0x4f, 29), ("DPSIDConfig", 0x51, 6),
    ("IntelVIDConfig", 0x52, 6), ("UserVIDStatus", 0x57, 2), ("DPSIDStatus", 0x58, 17),
    ("IntelVIDStatus", 0x59, 9), ("DataStatus", 0x5f, 5), ("TypeCState", 0x69, 4), ("SleepConf", 0x70, 2),
)


def _s286_log(s):
    hv.log(_S286 + s)


def _s286_field(v, hi, lo):
    return (v >> lo) & ((1 << (hi - lo + 1)) - 1)


def s286_decode(regs):
    """regs: {reg: bytes}.  Returns one text line.  Layout = TI TPS6598x / Linux tipd names (HYPOTHESIS for CD3217)."""
    out = []
    st = regs.get(0x1a)
    if st and len(st) >= 4:
        v = int.from_bytes(st[:4], "little")
        out.append("plug=%d conn=%d flip=%d role=%s data=%s vconn=%d pp5v=%d pphv=%d ppext=%d ppcable=%d oc=%d vbus=%d" % (
            v & 1, _s286_field(v, 3, 1), _s286_field(v, 4, 4), "source" if v & 0x20 else "sink",
            "DFP" if v & 0x40 else "UFP", _s286_field(v, 7, 7), _s286_field(v, 9, 8), _s286_field(v, 11, 10),
            _s286_field(v, 13, 12), _s286_field(v, 15, 14), _s286_field(v, 16, 16), _s286_field(v, 21, 20)))
    ps = regs.get(0x20)
    if ps:
        out.append("power_state=%d" % ps[0])
    pw = regs.get(0x3f)
    if pw and len(pw) >= 2:
        v = int.from_bytes(pw[:2], "little")
        out.append("pwr_conn=%d pwr_role=%s typec_current=%d" % (v & 1, "sink" if v & 2 else "source",
                                                                 _s286_field(v, 3, 2)))
    ds = regs.get(0x5f)
    if ds and len(ds) >= 4:
        v = int.from_bytes(ds[:4], "little")
        out.append("data_conn=%d usb2=%d usb3=%d dp_conn=%d dp_pin=%d hpd_irq=%d hpd_level=%d tbt=%d usb4=%d" % (
            v & 1, _s286_field(v, 4, 4), _s286_field(v, 5, 5), _s286_field(v, 8, 8), _s286_field(v, 11, 10),
            _s286_field(v, 14, 14), _s286_field(v, 15, 15), _s286_field(v, 16, 16), _s286_field(v, 23, 23)))
    dp = regs.get(0x58)
    if dp and len(dp) >= 17:
        out.append("dp_sid mode_status=%#x status_tx=%#x status_rx=%#x configure=%#x mode_data=%#x" % (
            dp[0], int.from_bytes(dp[1:5], "little"), int.from_bytes(dp[5:9], "little"),
            int.from_bytes(dp[9:13], "little"), int.from_bytes(dp[13:17], "little")))
    return " ".join(out) if out else "nothing decoded"


class S286Bus:
    """Block read / write of a TPS6598x-style chip over the Apple I2C controller, with short timeouts.
    Same transfer sequence as m1n1/hw/i2c.py I2C.read_reg / write_reg (which sound-s256 uses on i2c1)."""

    def __init__(self, regs, allow_write):
        self.r = regs
        self.allow_write = allow_write
        self.ctl0 = None

    def begin(self):
        self.ctl0 = self.r.CTL.val

    def end(self):
        if self.ctl0 is not None:
            self.r.CTL.val = self.ctl0          # leave the controller as the HV left it (enable bit, divider)

    def _start(self):
        self.r.CTL.set(MTR=1, MRR=1)
        self.r.SMSTA.val = 0xffffffff
        self.r.CTL.set(ENABLE=1, CLK=0x4)

    def _wait_xen(self):
        for _ in range(400):
            s = self.r.SMSTA.reg
            if s.MTN:
                raise IOError("NACK")
            if s.XEN:
                return
        raise IOError("timeout (no end of transfer)")

    def read(self, addr, reg, n):
        """Returns (reported_len, data[:min(n, reported_len)])."""
        self._start()
        self.r.MTXFIFO.val = _TX_START | (addr << 1)
        self.r.MTXFIFO.val = reg
        self.r.MTXFIFO.val = _TX_START | (addr << 1) | 1
        self.r.MTXFIFO.val = _TX_READ | _TX_STOP | (n + 1)
        got = []
        for _ in range(n + 1):
            for _ in range(400):
                v = self.r.MRXFIFO.reg
                if not v.EMPTY:
                    break
                if self.r.SMSTA.reg.MTN:
                    raise IOError("NACK")
            else:
                raise IOError("timeout after %d bytes" % len(got))
            got.append(int(v) & 0xff)
        return got[0], bytes(got[1:1 + min(n, got[0])])

    def write(self, addr, reg, data):
        if addr != _A_PORT or not self.allow_write:
            raise PermissionError("S286 refuses to write to %#x (allow=%s)" % (addr, self.allow_write))
        data = bytes(data)
        self._start()
        self.r.MTXFIFO.val = _TX_START | (addr << 1)
        for b in bytes([reg, len(data)]) + data[:-1]:
            self.r.MTXFIFO.val = b
        self.r.MTXFIFO.val = _TX_STOP | data[-1]
        self._wait_xen()

    def cmd(self, addr, cc, din=b"", udelay=None):
        if din:
            self.write(addr, 0x09, din)
        self.write(addr, 0x08, cc.encode())
        for _ in range(100):
            try:
                _, d = self.read(addr, 0x08, 4)
            except IOError:
                d = None                      # the chip may not answer while it restarts
            if d == b"\0\0\0\0":
                return "ok"
            if d == b"!CMD":
                return "!CMD (rejected)"
            if udelay:
                udelay(5000)
        return "timeout"


def s286_record(bus, addr, tag, sweep, log):
    regs = {}
    for name, reg, n in _S286_REGS:
        try:
            rl, d = bus.read(addr, reg, n)
            regs[reg] = d
            log("%s %#04x reg %#04x %-14s len=%d raw=%s" % (tag, addr, reg, name, rl, d.hex()))
        except Exception as e:
            log("%s %#04x reg %#04x %-14s ERR %s" % (tag, addr, reg, name, e))
    if sweep:
        known = {r for _, r, _ in _S286_REGS}
        for reg in range(0x00, 0x80):
            if reg in known:
                continue
            try:
                rl, d = bus.read(addr, reg, 64)
                if rl and any(d):
                    log("%s %#04x sweep %#04x len=%d raw=%s" % (tag, addr, reg, rl, d.hex()))
            except Exception as e:
                log("%s %#04x sweep %#04x ERR %s" % (tag, addr, reg, e))
    log("%s %#04x DECODED(hypothesis) %s" % (tag, addr, s286_decode(regs)))
    return regs


def s286_run(bus, env, log, guards_ok, sleep=time.sleep, udelay=None):
    sweep = (env.get("NWOAS_USBC_SWEEP", "1") or "1") == "1"
    fixes = [f for f in (env.get("NWOAS_USBC_FIX", "") or "").split(",") if f]
    wait = int(env.get("NWOAS_USBC_PRE_WAIT", "0") or "0")
    for f in fixes:
        if f not in ("ssps", "disc", "gaid"):
            log("unknown NWOAS_USBC_FIX entry %r: no fix is run" % f)
            fixes = []
            break
    bus.begin()
    try:
        s286_record(bus, _A_LINK, "link(read-only)", False, log)
        s286_record(bus, _A_PORT, "port", sweep, log)
        if fixes and not guards_ok:
            log("FIX REFUSED: the guard (proxy on USB0, hpm0=0x38, hpm1=0x3f) did not hold")
            fixes = []
        for f in fixes:
            if f == "ssps":
                r = bus.cmd(_A_PORT, "SSPS", b"\0", udelay)
            elif f == "disc":
                r = bus.cmd(_A_PORT, "DISC", b"\x01", udelay)
            else:
                bus.write(_A_PORT, 0x08, b"Gaid")
                r = "sent (the chip restarts)"
            log("fix %s on 0x3f -> %s" % (f, r))
            sleep(3.0)
            s286_record(bus, _A_PORT, "port-after-%s" % f, False, log)
        last = None
        t_end = time.time() + wait
        while wait and time.time() < t_end:
            try:
                cur = tuple(bus.read(_A_PORT, r, n)[1].hex() for r, n in ((0x1a, 5), (0x3f, 2), (0x5f, 5), (0x58, 17)))
            except Exception as e:
                cur = ("ERR %s" % e,)
            if cur != last:
                log("watch 0x3f status/power/data/dpsid = %s" % " ".join(cur))
                last = cur
            sleep(0.5)
    finally:
        bus.end()


def _s286_main():
    env = os.environ
    if (env.get("NWOAS_USBC", "1") or "1") != "1":
        _s286_log("off (NWOAS_USBC=0)")
        return
    from m1n1.hw.i2c import I2CRegs
    from m1n1.proxy import IODEV
    a0 = u.adt["/arm-io/i2c0/hpmBusManager/hpm0"].hpm_iic_addr
    a1 = u.adt["/arm-io/i2c0/hpmBusManager/hpm1"].hpm_iic_addr
    who = p.iodev_whoami()
    guards_ok = (a0 == _A_LINK and a1 == _A_PORT and who == IODEV.USB0)
    _s286_log("start hpm0=%#x hpm1=%#x proxy_iodev=%s guard=%d SWEEP=%s FIX=%s PRE_WAIT=%s" % (
        a0, a1, who, guards_ok, env.get("NWOAS_USBC_SWEEP", "1"), env.get("NWOAS_USBC_FIX", ""),
        env.get("NWOAS_USBC_PRE_WAIT", "0")))
    if a0 != _A_LINK or a1 != _A_PORT:
        _s286_log("STOP: unexpected CD3217 addresses, nothing is read")
        return
    base = u.adt["/arm-io/i2c0"].get_reg(0)[0]
    bus = S286Bus(I2CRegs(u, base), guards_ok)
    s286_run(bus, env, _s286_log, guards_ok, udelay=p.udelay)
    # read-only facts for the DisplayPort path (README ch. 4)
    try:
        phy = u.adt["/arm-io/atc-phy1"].get_reg(0)[0]
        _s286_log("atc-phy1 base=%#x LANE_MODE(0x48)=%#x CROSSBAR(0x4c)=%#x POWER_CTRL=%#x POWER_STAT=%#x MISC=%#x" % (
            phy, p.read32(phy + 0x48), p.read32(phy + 0x4c), p.read32(phy + 0x20000), p.read32(phy + 0x20004),
            p.read32(phy + 0x20008)))
    except Exception as e:
        _s286_log("atc-phy1 read ERR %s" % e)
    for path in ("/arm-io/dcpext/iop-dcpext-nub", "/arm-io/dcp/iop-dcp-nub"):
        try:
            n = u.adt[path]
            seg = getattr(n, "segment_ranges", None)
            _s286_log("%s segment-ranges=%s running=%s pre-loaded=%s" % (
                path, "none" if seg is None else "%d bytes" % len(bytes(seg)) if isinstance(seg, (bytes, bytearray))
                else repr(seg)[:200], getattr(n, "running", "?"), getattr(n, "pre_loaded", "?")))
        except Exception as e:
            _s286_log("%s ERR %s" % (path, e))
    _s286_log("done")


if "hv" in globals() and "u" in globals():
    try:
        _s286_main()
    except Exception as _e:                 # never stop the boot because of this record
        try:
            hv.log(_S286 + "FAILED %r (Windows starts as without the module)" % (_e,))
        except Exception:
            pass
