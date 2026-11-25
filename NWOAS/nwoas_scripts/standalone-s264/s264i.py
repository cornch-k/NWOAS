# SPDX-License-Identifier: MIT
"""NWOAS S264I host-side additions on top of s264f.py (s264G/s264H use the s264F config unchanged).

s264I = s264H (s264G + PMU cycle-counter fix g262T) + the g262U DCP reconnect latch fix
        + s264_default_config() matched to the daily S269 launcher (agxdcp-s269-guest-test.sh, 11-21):
          agx_pool_ipa = 0xd00000000      (NWOAS_S269_POOL=1 -> NWOAS_AGX_POOL_IPA=0xd00000000, 4 GiB window)
          pwr          = WFI | SEC_TICK, sec_tick_hz 100   (NWOAS_PWR_WFI=1, NWOAS_PWR_SECTICK=100)
        Struct layout, size (192 B), version and flags (0xbeff) are unchanged; the payload is S280
        (= S261 + 4 MADT bytes, same size 33669120).
"""
import struct
import sys
from pathlib import Path

import s264_common as C
import s264f as F

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE.parent / "power-s260"))
import nwoas_pwr_layout as PL  # noqa: E402

POOL_IPA_DAILY = 0xd00000000
PWR_DAILY = F.pwr_field(PL.F_WFI_SLEEP | PL.F_SEC_TICK, 100)       # 0x6403
POOL_OFF = struct.calcsize("<IIII" + "QQQQQ" + "QQQ" + "II" + "II" + "Q")   # agx_pool_ipa offset (104)
CFG_F_DEFAULT_I = F.CFG_F_DEFAULT_F                                     # 0xbeff (unchanged)
DAILY_ENV = {"NWOAS_AGX_POOL_IPA": hex(POOL_IPA_DAILY), "NWOAS_PWR_WFI": "1", "NWOAS_PWR_SECTICK": "100"}
_pack_config_f = F.pack_config_f


def pack_config_i(payload_ptr=0, payload_size=33669120, flags=CFG_F_DEFAULT_I, nvme_qd=F.E.D.X.NVME_QD_DEFAULT,
                  audio_prot=F.E.AUDIO_PROT_DEFAULT, pwr=PWR_DAILY, pool_ipa=POOL_IPA_DAILY):
    """Defaults = the s264I s264_default_config() bytes."""
    b = bytearray(_pack_config_f(payload_ptr=payload_ptr, payload_size=payload_size, flags=flags,
                                 nvme_qd=nvme_qd, audio_prot=audio_prot, pwr=pwr))
    assert struct.unpack_from("<Q", b, POOL_OFF)[0] == 0
    struct.pack_into("<Q", b, POOL_OFF, pool_ipa)
    assert len(b) == C.CFG_SIZE == 192
    return bytes(b)
