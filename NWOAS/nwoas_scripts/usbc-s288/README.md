# S288 — Windows 화면을 USB-C(DP 대체 모드) 모니터로: 하이퍼바이저 g288A (2026-11-27) [빌드만, 게스트와는 실기 전]

> 표기: **[사실]** = 코드·기록으로 확인. **[가설]** = 확인하지 않은 추측. **[빌드만]** = 빌드까지만 함.
> 맥미니에는 아무것도 보내거나 실행하지 않았습니다. g288A는 한 번도 부팅한 적이 없습니다.

## 실기 결과 (2026-11-27, 지휘 세션이 돌림)

| 시각 | 무엇 | 결과 | 기록 |
|---|---|---|---|
| 23:00 | 칩 읽기(`usbc-s286`, g285A) | 0x3f 칩은 이미 DP 대체 모드: Data Status `1185…`(DP 연결, HPD 높음), 핀 배치 C(4레인), 뒤집힘 없음 | `usbc-s286/runs/run-s286-20261127-225924.txt` |
| 23:05 | g286A 모니터 없이 서기 | GPU 드라이버 정상. 해상도 640x1136, 화면 갱신 안 돎 → g286B에서 고침(게스트 화면 인자 1920x1080) | `logs/agxmed1g-s249-20261127-230425.nEke1W.vuart` |
| 23:17 | g287A 확인(Windows 없이) | PHY·포트 서비스·2700 Mbit/s PLL 잠김까지 됨. DP 스위치가 내 주소 상수 잘못으로 거절 → 모니터 못 봄 | `usbc-s287/runs/probe-s287-20261127-231738.txt` |
| 23:20 | g287B 확인 | **통과.** 스위치 `MUX_CTRL=0 ATC_EN=100 DISPEXT_EN=1`, 4레인, 모드 30개, 모니터에 m1n1 화면(콘치님 확인) | `usbc-s287/runs/probe-s287-20261127-231957.txt` |
| 23:26 | **g288A + Windows** | **통과.** `USB-C output UP`, 넘겨받기 `display_start_dcp()=0 … 1920x1080 stride 7680`, `modeset 1920x1080 60.00 Hz … 103189 us`, `present #1 … failures 0`, EL2 예외 0. 휴대용 모니터에 Windows 화면(콘치님 확인), GPU 드라이버 정상, Godot 장면 정상 | `logs/agxmed1g-s249-20261127-232508.L4aJaP.vuart`, `usbc-s288/runs/wrap-232454.txt` |

모니터(ASUS ZenScreen, FHD)가 알려 온 모드 30개 [사실: 위 `.vuart`의 `S253 timing` 줄]: 640x480, 800x600, 1024x768, 1280x720, 1280x768, 1280x1024, 1400x1050, 1680x1050, 1600x1200, **1920x1080@60**, 1920x1200, 2048x1536, 2560x1440, 2560x1600, (다시) 800x600, 640x480, 1024x768, 1280x960, 1280x1024, 1280x720, 1600x900, **1920x1080@60**, 640x480@59.94, 720x480@59.94, 720x480@60, 1280x720@59.94, 1920x1080@59.94, 1920x1080@50, 1280x720@50, 720x576@50. 1920x1080@60이 목록에 있고 그것으로 섰습니다. (1920x1200 이상은 모니터가 받아 줄여 보여 주는 모드로 보입니다 [가설].)

g286B의 "HDMI도 USB-C도 없이 서기"는 따로 실기하지 않았습니다. 다음 판은 `usbc-s289/README.md`(뽑았다 꽂기).

## 0. 결론

**g287B에서 통과한 순서(ATC PHY 1 DP 모드 → DP 스위치 → dcpext → DP 포트 연결 → 모드 설정 → 화면)를 게스트가 뜨기 전에 한 번 돌리고, 그 dcpext를 하이퍼바이저의 화면 통로가 그대로 넘겨받게 했습니다 [빌드만]. 지금 할 일:**

```
cd /Users/angigyeom/Desktop/DEV/NWOAS/nwoas_scripts
NWOAS_DISPLAY_USBC=1 NWOAS_DISPLAY_HEADLESS=1 NWOAS_USBC_SWEEP=0 bash usbc-s288/run-s288.sh <지금 .out> <지금 LOG.link>
```

(HDMI 없음, 휴대용 모니터는 0x3f 쪽 포트에 꽂은 채. `NWOAS_DISPLAY_USBC=auto`는 "부팅 때 HDMI 모니터가 없었고 0x3f 포트가 DP 연결"일 때만 켭니다.)

## 1. 어떻게 동작하나

| 순서 | 누가 | 무엇 |
|---|---|---|
| 1 | `usbc-s286/usbc_module.py` | CD3217 기록(읽기만) |
| 2 | **`usbc_dpalt_module.py`(새)** | 0x3f 칩의 Status·Data Status를 읽어 DP 연결·핀 배치 C·뒤집힘을 확인 → 프록시 요청 0xc3b op 1(인자 = 뒤집힘 \| 2). C 쪽이 PHY·스위치·dcpext·DP 포트를 올리고 **1920x1080@60**을 골라 설정, 화면을 냄(모니터의 모드 목록 전체를 `NWOAS-DCP-S253 timing[..]` 줄로 남김). 모니터를 못 보면 도로 끄고 g286B처럼 진행 |
| 3 | `usbc-s286/headless_fb_module.py` | 게스트 부트 인자의 화면을 1920x1080으로(이때 화면 메모리는 /vram 그대로 = dcpext가 보여 주는 그 표면 → **UEFI·부팅 로고도 USB-C 모니터에 나옴** [가설: 안 돌려 봄]) |
| 4 | 하이퍼바이저 화면 통로 | 드라이버의 첫 요청 때 넘겨받기: 이미 켜진 dcpext를 그대로 씀(`display_start_dcp()`가 바로 0) → 평소와 같은 순서(HPD → 전원 → 모드 목록 → 1920x1080@60 → 표면) |
| 5 | 실행 중 | DCP가 DP 포트로 부르는 콜백(링크 다시 훈련 등)은 iBoot 명령을 기다리는 동안에는 그 폴링이 처리하고(기존 `afk_epic_poll`이 다른 엔드포인트 처리기를 부름 [사실: `afk.c:281-287`]), 한가할 때는 10 ms마다 `dcp_work()`로 처리 |

g287B 대비 바꾼 것(`hv2-g287B-to-g288A.patch`, 82줄): `display_nwoas_svc_available()`이 USB-C 출력일 때도 참, 감시 틱에 한가할 때의 `dcp_work()`, op 1에 "1920x1080@60 요청"과 모드 목록 기록, op 1이 화면 통로용 DVA 창(0x60000000)을 dcpext를 켜기 전에 잡음(평소엔 넘겨받기 직전에 잡는 값 — `dcp.c:210-216`).

PHY를 게스트 시작 전에 올리는 까닭: 같은 포트의 USB2는 Windows xHCI가 씁니다. UEFI의 USB-C 초기화 드라이버는 DWC3 레지스터만 만지고 ATC 코어는 건드리지 않으므로 [사실: `AppleUsbTypeCBringupDxe.c`의 Mmio 쓰기 대상], 먼저 올려 두면 뒤에서 되돌려지지 않습니다. PHY 코드는 USB2 PHY 영역을 건드리지 않습니다. Windows가 떠 있는 동안 올리는 길은 만들지 않았습니다.

빌드: 두 번 빌드 같음. `out/m1n1-g288A-agx-hv2-usbc.bin` sha256 `081d4a54cc77e32b68b29947754f1b6e086a4c87c42d0385b12ba98c42e0ea27`. 호스트 시험 없음.

## 2. 판정 줄

| 단계 | 통과 | 실패 |
|---|---|---|
| 게스트 전 (실행기 기록, 결과 파일의 "USB-C output lines") | `NWOAS-USBC S288 CD3217 0x3f … dp_conn=1 … pin=2`, `NWOAS-ATC1: DP mode PASS`, `dpxbar dcpext -> DP PHY`, `display: connected:1 timing_cnt:30 …`, `NWOAS-DCP-S253 timing[..]` 줄들, `NWOAS-USBC S288 mode now 1920x1080 stride 7680`, `NWOAS-USBC S288 USB-C output UP`, 결과 파일 `usb-c output=1`. 이때 모니터에 m1n1 화면 | `not started: …`(조건 안 맞음), `FAILED: …`(끄고 g286B처럼 진행). `mode now`가 1920x1080이 아니면 목록에 그 모드가 없는 것 → 목록 줄을 보내 주십시오 |
| 화면 크기 전달 | `NWOAS-FB S286 guest boot arguments patched … [7680, 1920, 1080]` | `unchanged: …` |
| 넘겨받기 (`.vuart`) | `S251 takeover: display_start_dcp()=0 …1920x1080 stride 7680`, `S251 modeset 1920x1080 60.00 Hz …`, `S251 DCP owned by the hypervisor`, `S251 present #1 …`(끝에 `(display off)`가 **없어야** 함) | `takeover refused (dcp=… external=… )`, `… failed (…)` → `takeover FAILED`. `S286 … WITHOUT a monitor`가 나오면 dcpext가 넘겨받을 때 모니터를 못 본 것(화면은 안 나오지만 Windows는 뜸) |
| 끝 | `S288 DONE … usbc_out=1 headless=0 presents=<0 아님> refused=0`, EL2 예외 0, **모니터에 Windows 바탕화면** | |

되돌리기: `NWOAS_DISPLAY_USBC`를 빼고 같은 명령(= g288A에서 USB-C 끔), `bash usbc-s286/run-s286.sh`(g286B), `bash bt-s268/run-s269.sh`(평소 g262U).

## 3. 확인 못 한 것·남은 것

- g288A는 게스트와 함께 돌려 본 적이 없습니다. 특히: 넘겨받기의 모드 설정 때 DCP가 링크를 다시 훈련하는지(그 콜백이 하이퍼바이저 틱 안에서 돌며 한 번에 100 ms까지 한 CPU를 잡습니다), 952 MiB 풀을 dcpext 쪽 DART에 매핑하는 것, Windows의 화면 끄기·켜기(SET_POWER)가 dcpext에서 되는지.
- 꽂았다 뽑기: 뽑으면 g286의 "모니터 없음" 상태로 가고 Windows는 계속 돕니다 [가설]. 다시 꽂았을 때 PHY·연결을 다시 하는 코드는 없습니다(다시 켜야 화면이 나옴). 케이블을 뒤집어 다시 꽂는 경우도 같습니다.
- HDMI와 USB-C 동시 출력, USB3·2레인(핀 배치 D) 모니터, Windows가 떠 있는 동안 켜기: 안 함.
- g286B(HDMI도 USB-C도 없을 때의 헤드리스)는 이 판에 그대로 들어 있고 따로 실기하지 않았습니다.
- ATC PHY 코드는 Linux `drivers/phy/apple/atc.c`(GPL-2.0 OR BSD-2-Clause, BSD-2-Clause로 사용, 저작권 표기 유지)의 함수를 그대로 가져온 것입니다(`usbc-s287/README.md` 1장).
