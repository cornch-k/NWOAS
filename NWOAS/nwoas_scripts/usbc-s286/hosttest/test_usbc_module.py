#!/usr/bin/env python3
"""Host test of usbc-s286/usbc_module.py with a fake Apple I2C controller + two fake CD3217 chips.
Checks: block-read framing, the decode of the September D68 bytes, NACK handling, that NO write ever reaches 0x38,
that fixes are refused without the guard, and that the module file does nothing when run without hv/u."""
import sys, pathlib
H = pathlib.Path(__file__).resolve().parents[1]
ns = {}
exec(compile((H / "usbc_module.py").read_text(), "usbc_module.py", "exec"), ns)   # no hv/u: must define only


class Reg:
    def __init__(self, bus, name): self.bus, self.name = bus, name
    @property
    def val(self): return self.bus.rd(self.name)
    @val.setter
    def val(self, v): self.bus.wr(self.name, v)
    @property
    def reg(self):
        v = self.bus.rd(self.name)
        class R: pass
        r = R(); r.MTN = (v >> 21) & 1; r.XEN = (v >> 27) & 1; r.EMPTY = (v >> 8) & 1; r._v = v
        R.__int__ = lambda s: s._v
        return r
    def set(self, **kw):
        if self.name == "CTL":
            v = self.bus.ctl
            for k, x in kw.items():
                bit = {"ENABLE": 11, "MRR": 10, "MTR": 9}.get(k)
                if bit is not None: v = (v & ~(1 << bit)) | (x << bit)
                elif k == "CLK": v = (v & ~0xff) | x
            self.bus.wr("CTL", v)
        else: raise AssertionError("unexpected set on " + self.name)


class FakeI2C:
    """Byte-level model: collects MTXFIFO words into a transfer, answers reads from chips[addr][reg]."""
    def __init__(self, chips):
        self.chips, self.ctl, self.smsta, self.tx, self.rx = chips, 0x904, 0, [], []
        self.cur = None; self.writes = []; self.sel = {}
        for n in ("CTL", "SMSTA", "MTXFIFO", "MRXFIFO"): setattr(self, n, Reg(self, n))
    def rd(self, n):
        if n == "CTL": return self.ctl
        if n == "SMSTA": return self.smsta
        if n == "MRXFIFO": return self.rx.pop(0) if self.rx else 0x100
        raise AssertionError(n)
    def wr(self, n, v):
        if n == "CTL":
            if v & 0x600: self.tx, self.rx = [], []
            self.ctl = v & ~0x600; return
        if n == "SMSTA": self.smsta = 0; return
        assert n == "MTXFIFO", n
        if v & 0x100:                               # START + address byte
            self.cur = dict(addr=(v & 0xff) >> 1, rd=v & 1, bytes=[])
            if self.cur["addr"] not in self.chips: self.smsta |= 1 << 21
            return
        c = self.cur
        if v & 0x400:                               # read count
            chip = self.chips.get(c["addr"])
            if chip is not None:
                d = chip.get(self.sel.get(c["addr"]), b"")
                frame = bytes([len(d)]) + d
                self.rx = list((frame + b"\xff" * 80)[:v & 0xff])
            self.smsta |= 1 << 27; return
        c["bytes"].append(v & 0xff)
        if not c["rd"] and len(c["bytes"]) == 1: self.sel[c["addr"]] = c["bytes"][0]
        if v & 0x200:                               # STOP of a write transfer
            reg, n, data = c["bytes"][0], c["bytes"][1], bytes(c["bytes"][2:])
            assert n == len(data)
            self.writes.append((c["addr"], reg, data))
            chip = self.chips[c["addr"]]
            if reg == 0x08: chip[0x08] = b"\0\0\0\0" if data in (b"SSPS", b"DISC") else b"!CMD"
            else: chip[reg] = data
            self.smsta |= 1 << 27


D68 = {0x03: b"APP ", 0x1a: bytes.fromhex("ef480210"), 0x20: b"\0", 0x28: bytes.fromhex("03453b004248eb009609007c000000000c"),
       0x3f: bytes.fromhex("0100") + b"\0" * 8, 0x40: bytes.fromhex("02000080") + b"\0",
       0x5f: bytes.fromhex("11890000") + b"\0", 0x58: bytes([3]) + (0x1a).to_bytes(4, "little") * 4}
fails = 0
def check(name, cond):
    global fails
    print(("PASS " if cond else "FAIL ") + name); fails += 0 if cond else 1

fake = FakeI2C({0x38: dict(D68), 0x3f: dict(D68)})
lines = []
bus = ns["S286Bus"](fake, True)
ns["s286_run"](bus, {"NWOAS_USBC_SWEEP": "1"}, lines.append, True, sleep=lambda s: None)
txt = "\n".join(lines)
check("status raw of 0x3f recorded", "port 0x3f reg 0x1a Status         len=4 raw=ef480210" in txt)
check("power status keeps the reported length 10 and 2 bytes", "PowerStatus    len=10 raw=0100" in txt)
check("absent register reads back as len 0, not an error", "reg 0x34 ActivePDO      len=0 raw=" in txt)
dec = [l for l in lines if "port 0x3f DECODED" in l][0]
check("decode D68: plug=1 conn=7 role=source data=DFP vbus=0 pphv=2", all(x in dec for x in ("plug=1 conn=7", "role=source data=DFP", "pphv=2", "vbus=0")))
check("decode data status 0x8911: dp_conn=1 dp_pin=2 hpd_level=1", "dp_conn=1 dp_pin=2 hpd_irq=0 hpd_level=1" in dec)
check("decode DP SID status", "dp_sid mode_status=0x3 status_tx=0x1a" in dec)
check("no write at all without NWOAS_USBC_FIX", fake.writes == [])
check("controller CTL restored", fake.ctl == 0x904)
check("link port recorded read-only", "link(read-only) 0x38 reg 0x1a" in txt and "link(read-only) 0x38 sweep" not in txt)

fake = FakeI2C({0x38: dict(D68), 0x3f: dict(D68)}); lines = []
ns["s286_run"](ns["S286Bus"](fake, True), {"NWOAS_USBC_SWEEP": "0", "NWOAS_USBC_FIX": "ssps,disc"}, lines.append, True, sleep=lambda s: None)
check("fix ssps,disc: writes only to 0x3f", fake.writes == [(0x3f, 0x09, b"\0"), (0x3f, 0x08, b"SSPS"), (0x3f, 0x09, b"\x01"), (0x3f, 0x08, b"DISC")])
check("fix result logged ok", sum("-> ok" in l for l in lines) == 2)

fake = FakeI2C({0x38: dict(D68), 0x3f: dict(D68)}); lines = []
ns["s286_run"](ns["S286Bus"](fake, False), {"NWOAS_USBC_SWEEP": "0", "NWOAS_USBC_FIX": "gaid"}, lines.append, False, sleep=lambda s: None)
check("guard false: fix refused, no write", fake.writes == [] and any("FIX REFUSED" in l for l in lines))
try:
    ns["S286Bus"](fake, True).write(0x38, 0x08, b"Gaid"); ok = False
except PermissionError: ok = True
check("write to 0x38 raises and sends nothing", ok and fake.writes == [])

fake = FakeI2C({0x38: dict(D68), 0x3f: dict(D68)}); lines = []
ns["s286_run"](ns["S286Bus"](fake, True), {"NWOAS_USBC_FIX": "ssps,bogus"}, lines.append, True, sleep=lambda s: None)
check("unknown fix name: nothing written", fake.writes == [] and any("unknown NWOAS_USBC_FIX" in l for l in lines))

fake = FakeI2C({0x38: dict(D68)}); lines = []            # 0x3f does not answer
ns["s286_run"](ns["S286Bus"](fake, True), {"NWOAS_USBC_SWEEP": "0"}, lines.append, True, sleep=lambda s: None)
check("absent chip: every read logs ERR NACK and the run ends", sum("0x3f reg" in l and "ERR NACK" in l for l in lines) == len(ns["_S286_REGS"]) and fake.ctl == 0x904)
print("USBC MODULE TEST: %s" % ("PASS" if not fails else "FAIL %d" % fails)); sys.exit(1 if fails else 0)
