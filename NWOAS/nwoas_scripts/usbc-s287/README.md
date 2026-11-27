# S287 — USB-C DisplayPort 대체 모드로 그림 내기: 하이퍼바이저 g287A + Windows 없는 확인 절차 (2026-11-27) [빌드만, 실기 전]

> 표기: **[사실]** = 코드·기록으로 확인. **[가설]** = 확인하지 않은 추측. **[빌드만]** = 빌드까지만 함.
> 맥미니에는 아무것도 보내거나 실행하지 않았습니다. g287A는 한 번도 부팅한 적이 없습니다.

## 0. 결론

**ATC PHY 1을 DP 모드로 올리고, DP 스위치를 dcpext 쪽으로 돌리고, dcpext의 DP 포트 서비스에 물려 m1n1의 기존 화면 설정 순서로 휴대용 모니터에 그림(m1n1 화면)을 내는 코드를 C로 만들어 g287A에 넣었습니다 [빌드만]. 지금 할 일: 맥미니를 대기 상태 프록시로 두고 `bash usbc-s287/probe-s287.sh` 한 번. Windows가 그 모니터로 나오게 하는 부분(화면 통로가 dcpext를 쓰게 하기)은 아직 넣지 않았습니다 — 이 확인이 통과한 뒤의 일입니다(3장).**

파이썬이 아니라 C로 만든 이유: 프록시 파이썬의 DP 포트 서비스 코드(`m1n1/fw/dcp/dcpav.py`)는 호출 번호가 C 쪽(`src/dcp/dptx_port_ep.c`, 13.5 펌웨어용)과 다르고 DCP가 거꾸로 부르는 콜백(링크 속도 설정)을 받는 코드가 없습니다 [사실: 두 파일 대조]. C 쪽에는 그 서비스·콜백·iBoot 통로·모드 설정·표면 내보내기가 이미 있고(M2 맥미니 HDMI용), 빠진 것은 PHY 뒷단뿐이었습니다.

## 1. 넣은 것 (g286B 위에)

| 조각 | 파일 | 내용 | 근거·출처 |
|---|---|---|---|
| ② ATC PHY 1 DP 모드 | `src/nwoas_atcphy.c`(새 파일), `.h` | 전원 올리기 → 조정값(ADT의 `tunable_*` + 퓨즈) → 공통부 설정 → AUX 채널 → 레인 4개 DP·크로스바 `DP` → 링크 속도별 PLL·레인 설정(RBR/HBR/HBR2/HBR3) | **Linux `drivers/phy/apple/atc.c`의 해당 함수·레지스터 정의·표를 그대로 가져왔습니다**(SPDX `GPL-2.0 OR BSD-2-Clause`, Copyright (C) The Asahi Linux Contributors, Sven Peter — BSD-2-Clause 쪽을 택해 저작권·조건문을 파일 머리에 실음). 바꾼 것은 m1n1 MMIO 함수에 맞춘 틀과 USB2·USB3·USB4 부분 제외뿐. 조정값 읽기와 진입 함수는 새로 씀(m1n1 `kboot_atc.c`의 표 기준) |
| ③ DP 스위치 | 같은 파일 `nwoas_dpxbar_select()` | `atc1-dpxbar`(0x503030000)에서 dispext0,0(dcpext) → DP PHY | Asahi `drivers/mux/apple-display-crossbar.c`(`GPL-2.0-only OR MIT`)의 레지스터 이름·순서를 보고 이 보드의 한 경로만 새로 씀 |
| ④ dcpext + DP 포트 서비스 | `src/dcp/dptx_phy.c`(ATC 뒷단 추가), `dptx_port_ep.c`(링크 설정 바뀜 콜백에서 스위치 선택), `dcp.c`(HDMI 변환 칩 전원 건너뛰기, 연결 뒤 HPD 알림), `display.c`(J274용 dcpext 설정 표 + 스위치 `nwoas_dpalt_on`) | 기존 M2용 경로를 그대로 탐. 연결 대상 = ATC1(ADT `atc1-dpphy`의 `dp-switch-dfp-endpoint = 1`), DP PHY 쪽(`dp-switch-dfp-port = 0`) | [사실] ADT, `dptx_port_ep.c:165` |
| 확인용 진입점 | `display.c` `nwoas_usbc_proxy()`, 프록시 요청 `P_HV_NWOAS_USBC = 0xc3b` | op 0 상태 읽기, 1 전체 순서, 2 끄기, 3 선택만 | |

**요청과 다른 점 한 가지를 분명히 적습니다.** "코드는 새로 작성"이라고 하셨는데 ②는 Linux 드라이버의 함수 본문을 그대로 옮겼습니다. 레지스터 300여 줄을 손으로 다시 쓰면 틀릴 위험이 컸고, 원본이 BSD-2-Clause로도 쓸 수 있게 되어 있어 그 조건(저작권 표기)을 지켰습니다. 이 방식이 안 되면 같은 순서를 표 데이터로 다시 쓰는 길이 있습니다(동작은 같음).

안전 장치: `nwoas_atcphy_dp_init()`은 ADT에서 읽은 코어 주소가 0x503000000(포트 1)이 아니면 거절합니다. 포트 0(맥북 통로, 0x383000000)의 주소는 이 파일 어디에도 없습니다. USB2 PHY는 건드리지 않습니다(m1n1이 올려 둔 그대로). 스위치를 켜지 않으면(프록시 요청을 보내지 않으면) 새 코드는 실행되지 않습니다.

빌드: 두 번 빌드해 같음. `usbc-s287/out/m1n1-g287A-agx-hv2-dpalt.bin` 2,359,296 B sha256 `33bba59b7832b0a7a7af592fb095884b93f3553dcc8343e87ad0ff8ec0e87815`. g286B 대비 새 경고 1개(`nwoas_atcphy.c`의 부호 비교, 원본 코드의 `dp_link_rate == lr`). 소스 차이: `usbc-s287/hv2-g286B-to-g287A-src.patch`. 호스트 시험 없음.

22:59 기록에서 "ATC PHY 1이 꺼져 있다(LANE_MODE=0 …)"고 적었던 것은 **틀린 주소(USB2 PHY 영역)를 읽은 값이라 근거가 못 됩니다** — ADT `atc-phy1`의 reg[0]은 USB2 PHY(0x502a90000)이고 코어는 0x503000000입니다. 이번 확인의 첫 줄(`NWOAS-ATC1: before ...`)이 진짜 값을 줍니다.

## 2. 실기 절차 (Windows 없이, 대기 상태 프록시에서)

준비: 휴대용 모니터를 0x3f 쪽 포트에 꽂은 채, 맥미니가 1단계 m1n1 프록시에서 대기(실행기들이 시작하는 그 상태). Windows가 떠 있으면 먼저 평소 방식으로 끄고 대기 상태로.

```
cd /Users/angigyeom/Desktop/DEV/NWOAS/nwoas_scripts
bash usbc-s287/probe-s287.sh            # 케이블을 뒤집어 꽂았으면 --flipped
```

스크립트가 하는 일: g287A를 실행기와 같은 방식으로 올림(chainload) → 프록시 요청 0xc3b op 1 → 기록을 `usbc-s287/runs/probe-s287-*.txt`에 남기고 핵심 줄을 화면에 냄.

| 단계 | 통과 줄 | 실패 줄과 뜻 |
|---|---|---|
| (a) PHY DP 모드 | `NWOAS-ATC1: tunables applied: N ADT entries, 11 fuses, 0 refused` → `NWOAS-ATC1: DP mode PASS` | `failed to wakeup atcphy "small"/"big"` = PHY 전원이 안 올라옴. `REFUSED` = 주소 보호에 걸림. `tunable ... missing/refused` = 조정값 문제 |
| (c) dcpext + 포트 서비스 | `NWOAS-ATC1: DP port connect ret=0, set_hpd(1) ret=0` | `dcp: ...failed`, `display: failed to initialize DCP` = dcpext가 안 켜짐. `DPTXPort: port 0 not initialized` = 서비스가 안 나타남 |
| 링크 훈련 | `NWOAS-ATC1: link rate 2700/5400/8100 Mbit/s PASS`, `NWOAS-ATC1: active lane count 4`, `NWOAS-ATC1: dpxbar dcpext -> DP PHY` | 이 줄들이 아예 없음 = DCP가 훈련을 시작하지 않음(HPD를 못 봄). `ACIOPHY_DP_PCLK did not lock` / `CMD_READY not set` = PLL이 안 잠김 |
| (d) HPD·모드 목록 | `display: connected:1 timing_cnt:N color_cnt:M` | `connected:0` = 10초 안에 모니터를 못 봄 |
| (e) 모드 설정 + 표면 | `NWOAS-USBC S287 RESULT PASS (monitor seen by dcpext)` 그리고 **모니터에 m1n1 화면(로고·글자)** | `display: failed to set mode` 등 |
| 전체 | 마지막 줄 `S287 probe done rc=0` | rc=1 = 위 어느 단계 실패, rc=142 = 5분 안에 안 끝남(멈춤) |

멈췄거나 끝난 뒤: 맥미니는 g287A가 올라간 채 dcpext가 켜져 있습니다. **Windows를 켜기 전에 맥미니를 재부팅**하십시오(평소 실행 래퍼의 `idle` 시작이 하는 `reboot.py`). 프록시가 응답하지 않으면 전원 버튼으로 다시 켭니다. 끄기만 하려면 `python3 -I -B usbc-s287/dpalt_probe_s287.py --off`(M1N1DEVICE 지정).

실패했을 때 보내 주실 것: `runs/probe-s287-*.txt` 전체(수백 줄).

## 3. 남은 일

| 일 | 상태 |
|---|---|
| ⑤ Windows 화면을 dcpext로: 화면 통로(S251)가 `nwoas_dpalt_on`일 때 dcpext로 넘겨받기 | **안 함.** 필요한 것: 넘겨받기 순서에 `dcp_connect_dptx()` 넣기, 비동기 폴링 사이에 DP 포트 콜백 처리(`dcp_work`)를 끼워 넣기(진행 중인 iBoot 명령과 겹치지 않게), `display_nwoas_svc_available()`의 "dptx 아님" 조건 풀기, 실행기 스위치(프록시 요청 0xc3b op 3)와 CD3217 Data Status(dp_conn·뒤집힘)로 자동 선택. 2장이 통과해야 의미가 있어 뒤로 둠 |
| 조정값 적용 순서 | Linux의 common-a/b 구분을 확인하지 못해 "공통 → axi2af → 퓨즈 → DP 레인" 순으로 넣음 [가설]. 링크 훈련이 실패하면 가장 먼저 의심할 곳 |
| Windows가 떠 있는 동안 PHY를 올려도 되는지 | 확인 못 함(같은 포트의 USB2는 Windows xHCI가 쓰는 중). 그래서 첫 확인을 Windows 없는 상태로 잡음 |
| 꽂았다 뽑기, 뒤집힘 자동 판별 | 안 함(지금은 인자로 줌) |

## 4. g287B (23:17 실기 결과 반영) [빌드만]

**g287A 실기에서 PHY·포트 서비스·링크 속도 콜백까지는 됐고, DP 스위치가 내 주소 상수 잘못으로 거절됐습니다(`dpxbar REFUSED (ADT base 50304c000)`). ADT의 `atc1-dpxbar` 주소는 0x50304c000이 맞고(10진 21525479424를 내가 0x503030000으로 잘못 옮김) [사실: ADT], g287B는 그 주소를 씁니다. 같은 명령으로 다시 돌리면 됩니다: `bash usbc-s287/probe-s287.sh`.**

| 바뀐 것 | 내용 |
|---|---|
| 스위치 주소 | 0x50304c000 (보호 검사는 그대로: ADT 값과 같아야 함) |
| 스위치를 고르는 때 | PHY를 올린 직후, DP 포트를 연결하기 전. Asahi Linux는 DCP 드라이버가 시작할 때 고릅니다(`drivers/gpu/drm/apple/dcp.c`의 `mux_control_select(dcp->xbar, mux_index)`) [사실: 원문]. g287A는 "링크 설정 바뀜" 콜백에서 했는데 Asahi의 그 콜백은 10 ms 기다리기만 합니다 |
| 기록 | DCP가 부르는 콜백마다 `NWOAS-DPTX call <번호> len <길이>: <인자 앞 6워드>` 한 줄. 번호: 0 켜기, 1 끄기, 2 최대 구동 설정 묻기, 3 구동 설정(전압 스윙·프리엠퍼시스) 넣기, 5/6 링크 설정 바뀜 전/후, 7 최대 속도, 9 속도 넣기, 10 최대 레인 수, 12 레인 수 넣기, 13 다운스프레드, 18 HPD 지원 (`src/dcp/dptx_port_ep.h`) |
| 스크립트 | `PYTHONPATH`를 넣음. 기본 하이퍼바이저 g287B(`NWOAS_S287_HV=g287A`로 첫 판) |
| 빌드 | 두 번 빌드 같음. `out/m1n1-g287B-agx-hv2-dpalt.bin` sha256 `50999e732a77f35ee8ca2f615d9ac78308c20f14ae155ce71f9f24ada4b0b596`. 차이: `hv2-g287A-to-g287B.patch` |

g287A 기록에서 읽히는 것 [사실: 지휘 세션이 보낸 줄]: PHY 전원이 올라옴(POWER_STAT 0 → 3), 조정값 109개 + 퓨즈 11개 적용, 2700 Mbit/s에서 PLL 잠김(DP_PCLK_STAT=f), DCP가 레인 수를 4 → 2 → 1로 줄여 가며 다시 시도 → 훈련 실패. AUX로 모니터와 이야기는 된 것으로 보입니다(속도·레인 수를 정해 시도했으므로) [가설].

g287B에서도 훈련이 실패하면 볼 순서: ① `NWOAS-ATC1: dpxbar dcpext -> DP PHY: MUX_CTRL=… ATC_EN=… DISPEXT_EN=…` 줄이 찍혔는지 ② `NWOAS-DPTX call 3`(구동 설정)의 인자 — 지금 PHY 코드는 전압 스윙·프리엠퍼시스 요청을 무시합니다(Linux 드라이버도 `set_voltages`를 거절) ③ HPD를 알리는 때(지금은 연결 직후, Asahi는 레인 수 콜백을 받은 뒤) ④ 조정값 적용 순서 ⑤ 스위치의 입력 번호(지금 0 = dispext0,0; ADT `dcpext`의 `dp-switch-ufp-endpoint = 0`).
