# S289 — USB-C 모니터를 쓰는 중에 뽑았다 꽂기·나중에 꽂기·모니터 전원 끄기: 하이퍼바이저 g289A (2026-11-27) [빌드만, 실기 전]

> 표기: **[사실]** = 코드·기록으로 확인. **[가설]** = 확인하지 않은 추측. **[빌드만]** = 빌드까지만 함.
> 맥미니에는 아무것도 보내거나 실행하지 않았습니다. g289A는 한 번도 부팅한 적이 없습니다.

## 0. 결론

**케이블 감시를 넣었습니다 [빌드만]. 하이퍼바이저가 1초마다 0x3f 포트의 칩(CD3217)을 읽어, 뽑히면 USB-C 출력을 내리고(Windows는 화면 없이 계속), 다시 꽂히면(뒤집어 꽂아도) PHY·DP 스위치·DP 연결을 다시 해 화면을 돌려놓습니다. 부팅 때 케이블이 없어도 출력을 "기다리는 상태"로 세워 두므로 나중에 처음 꽂는 경우도 같은 길로 풀립니다. 지금 할 일:**

```
cd /Users/angigyeom/Desktop/DEV/NWOAS/nwoas_scripts
NWOAS_DISPLAY_USBC=1 NWOAS_DISPLAY_HEADLESS=1 NWOAS_USBC_SWEEP=0 bash usbc-s289/run-s289.sh <지금 .out> <지금 LOG.link>
```

Windows 화면이 뜬 뒤 **콘치님께 부탁할 물리 조작은 "케이블을 뽑고 5초 뒤 다시 꽂기 1회"** 입니다(되면 이어서 "뒤집어 꽂기 1회", "모니터 전원 버튼 껐다 켜기 1회").

## 1. 항목별

### 1) 쓰는 중에 뽑았다 꽂기, 뒤집어 꽂기 — 구현함

| 무엇 | 내용 | 근거 |
|---|---|---|
| 알아채는 법 | 1초마다 Status(0x1a, 4바이트)·Data Status(0x5f, 5바이트)를 읽음. "올라옴" = 꽂힘 + DP 연결 + HPD 높음 + 핀 배치 C. 같은 답이 두 번 이어져야 움직임(약 2~3초) | `display.c` `nwusbc_watch_step()`. 0x38은 주소로 쓰지 않음(상수 0x3f뿐), 쓰기 없음 |
| 언제 읽나 | 화면 통로가 한가할 때만(명령·표면 교체·감시 질문이 떠 있지 않을 때) — DCP에 동기 호출을 하기 때문 | 같은 함수가 불리는 자리(`display_nwoas_svc_watch_tick`) |
| 뽑힘 | DP 포트 서비스 끊기(화면 놓기, HPD 낮음) → DP 스위치 끊기 → PHY 끄기 → 바로 "모니터 없음" 상태로(표면 교체를 DCP에 안 보냄) | Asahi의 뽑힘 처리(`dcp_dptx_disconnect_oob`: HPD 낮춤 + disconnect)와 같은 순서 |
| 다시 꽂힘 | 방금 읽은 뒤집힘 값으로 PHY 다시 올리기(+스위치) → DP 포트 연결 + HPD 높음 → DCP가 링크 훈련 → DCP가 "모니터 있음"이라 답하면 기존 S254 감시가 모드 설정을 다시 하고 마지막 표면을 냄 | g287B/g288A에서 통과한 함수들을 그대로 다시 부름 |
| 스위치 | `NWOAS_DISPLAY_USBC_WATCH=1`(기본; 0 = g288A처럼 감시 없음). 감시는 프록시 요청 0xc3b op 4로 켬 | |

통과 줄(`.vuart`): 뽑으면 `NWOAS-USBC S289 CD3217 status=… -> down` → `NWOAS-USBC S289 cable DOWN #1: DP port disconnect ret=0, PHY off ret=0` → `NWOAS-DCP-S286 headless (USB-C cable down)`. 꽂으면 `… -> up` → `NWOAS-ATC1: DP mode PASS (flipped=<0|1>)` → `NWOAS-USBC S289 cable UP #1 … PHY ret=0, DP port connect ret=0` → `NWOAS-ATC1: link rate … PASS` → `NWOAS-DCP-S254 monitor reconnected …` → `S251 modeset 1920x1080` → `S286 headless ended by this modeset`, 그리고 모니터에 Windows 화면.
실패 줄: `CD3217 read failed`(i2c0를 못 읽음 — 8번까지 찍고 간격을 늘림), `cable UP … PHY ret=-1`, `S254 reconnect modeset FAILED`, 또는 `cable UP` 뒤 `monitor reconnected`가 끝내 안 나옴(DCP가 모니터를 못 봄 → `NWOAS-DPTX call` 줄들을 보내 주십시오).

### 2) Windows가 화면을 껐다 켜기, 모니터 전원 버튼 — 코드 확인만, 바꾼 것 없음(전원 버튼은 1)의 길을 탐)

| 경우 | 지금 코드가 하는 일 | 확인 |
|---|---|---|
| Windows가 화면 끄기 | SET_POWER(끄기)를 그 DCP에 보냄 → 끈 동안 표면 교체는 DCP에 안 감 | 이 경로에 주 DCP 전용 가정은 없음 [사실: `display_nwoas_svc_power_begin/poll`은 `iboot`만 씀]. dcpext에서 실제로 되는지는 **실기 전** |
| Windows가 다시 켜기 | 켜기 순서(HPD 질문 → 전원 → 모드 목록 → 1920x1080@60 → 표면). 모니터가 없다고 나오면 g286의 "모니터 없이 켜짐"으로 답함 | 위와 같음. 끈 동안 DCP가 링크를 내렸다면 켤 때 링크 훈련 콜백이 다시 옵니다(처리됨) [가설] |
| 모니터 전원 버튼 끄기 | DP 모니터는 HPD를 내립니다 → 칩의 Data Status HPD 비트가 0 → 1)의 "뽑힘" 길 | 이 모니터가 전원을 꺼도 HPD를 유지하면 감시는 못 봅니다 [가설] |
| 다시 켜기 | HPD 올라옴 → 1)의 "다시 꽂힘" 길 | |

부탁할 조작: Windows에서 화면 끄기 1회(지휘 세션이 작업으로 가능), 모니터 전원 버튼 1회.

### 3) Windows가 떠 있는 동안 처음 꽂기 — 구현함(조건 있음)

`NWOAS_DISPLAY_USBC=1`(또는 `auto`이고 부팅 때 HDMI가 없을 때)이면 **케이블이 없어도** 게스트 시작 전에 dcpext와 PHY를 올려 두고(HPD는 알리지 않음, 10초 기다림 없음) 화면 통로가 dcpext로 섭니다. Windows는 "모니터 없음" 상태로 뜨고, 나중에 꽂으면 1)의 길로 화면이 나옵니다. 실행기 줄: `NWOAS-USBC S288 USB-C output ARMED WITHOUT A CABLE`, 결과 파일 `usb-c output=armed`.
한계: 주 DCP(HDMI)로 선 부팅에서 나중에 USB-C로 옮기는 것은 안 됩니다(풀 매핑이 주 DCP 쪽 DART에 있어 통째로 옮겨야 함). 그래서 부팅 때 어느 쪽으로 설지를 정합니다(4).

### 4) HDMI가 꽂혀 있을 때 — 규칙만 정함(코드: 모듈)

| `NWOAS_DISPLAY_USBC` | 부팅 때 HDMI 모니터 있음 | HDMI 없음 |
|---|---|---|
| `0` (기본) | HDMI | 모니터 없이(g286B). 나중에 HDMI를 꽂으면 HDMI |
| `auto` | **HDMI** (USB-C는 안 건드림) | **USB-C** (케이블이 없어도 기다리는 상태로). 이 부팅에서 나중에 HDMI를 꽂아도 HDMI로는 안 나옴 |
| `1` | **USB-C** (HDMI는 꺼진 채) | USB-C |

"부팅 때 HDMI 있음"은 iBoot가 넘긴 화면이 640x1136 임시 값이 아닌 것으로 봅니다. 동시 출력(미러)은 하지 않았습니다 — DCP 둘을 같이 몰아야 하고 화면 통로의 상태가 하나뿐이라(`display.c`의 `dcp`/`iboot`/`nwsvc`) 구조를 둘로 나눠야 합니다.

### 5) 맥북 없이 켜기(s264 계열)에 넣으려면

| 필요한 것 | 지금 있는 것 | 할 일 |
|---|---|---|
| CD3217 읽기(DP 연결·뒤집힘) | 파이썬 모듈이 프록시로 읽음. C에는 g289A의 감시 읽기(`nwusbc_watch_step`) | C 실행기에서 같은 두 레지스터를 한 번 읽는 함수 |
| USB-C 출력 올리기 | C 함수 `nwoas_usbc_proxy(1, …)`(프록시 요청으로만 부름) | C 실행기가 직접 부르면 됨(인자 같음) |
| 게스트 화면 인자 1920x1080 | 파이썬 `headless_fb_module.py`(게스트 부트 인자 자리를 직접 고침) | C 실행기가 게스트 부트 인자를 쓸 때 같은 값을 넣기 |
| 감시 켜기 | `nwoas_usbc_proxy(4, …)` | 직접 부르기 |
| 스위치 | 환경 변수 | C 실행기의 설정 방식(기존 s264의 스위치 자리)에 한 칸 |
| 순서 | 게스트 시작 전, `hv_init` 뒤 | 같은 자리 |

구현은 하지 않았습니다.

## 2. 빌드·파일

- 두 번 빌드 같음: `out/m1n1-g289A-agx-hv2-usbc.bin` sha256 `112e21d8d10295dbcf6ae11919925c7501b91f1713972742aaf729ecf1181ebe`, 경고 수는 g288A와 같음(45). 차이 `hv2-g288A-to-g289A.patch`. 호스트 시험 없음.
- `usbc_dpalt_module.py`(sha256 0f9976ee…48ce5), `agxdcp-s289-guest-test.sh`(1fe060ee…3167), `run-s289.sh`(bd0f0ada…2672). 실행기·래퍼는 S288 것에서 하이퍼바이저·모듈 경로·이름만 바꾼 것입니다.
- 되돌리기: `NWOAS_DISPLAY_USBC_WATCH=0`(감시 끔), `bash usbc-s288/run-s288.sh`(g288A, 오늘 실기 통과), `bash bt-s268/run-s269.sh`(평소).

## 3. 확인 못 한 것

- 전부 실기 전입니다. 특히: Windows가 떠 있는 동안 i2c0를 하이퍼바이저가 읽을 수 있는지(전원·클럭이 그대로인지), DP 포트를 끊었다 다시 연결했을 때 DCP가 링크를 다시 훈련하는지, 뽑힌 뒤 PHY를 끄는 것이 같은 포트 USB2(Windows xHCI)에 영향이 없는지(PHY 코드는 USB2 영역을 안 건드림 [사실], 전원 줄을 같이 쓰는지는 모름), 다시 꽂힘 처리(수십 ms + 링크 훈련 콜백의 100 ms 대기)가 틱 안에서 도는 동안 Windows가 버티는지.
- 케이블 없이 올린 dcpext가 화면 통로 넘겨받기에서 "모니터 없음"으로 깔끔히 답하는지.
- 핀 배치 D(USB3 + 2레인) 모니터는 "올라옴"으로 보지 않습니다(화면 안 나옴).

## 실기 결과 (2026-11-27 23:43~23:50, 지휘 세션, 콘치님 재석) [사실]

- 부팅: `NWOAS_DISPLAY_USBC=1 NWOAS_DISPLAY_HEADLESS=1 NWOAS_USBC_SWEEP=0 bash usbc-s289/run-s289.sh <s288 .out> <.link>` → `S289 DONE`, EL2 예외 0, `S289 CD3217 status=108282ef data=00008511: plug=1 flip=0 dp=1 hpd=1 pin=2 -> up (now up, poll 1)` — Windows가 떠 있는 동안 i2c0 읽기가 됨.
- 콘치님이 케이블을 뽑았다 다시 꽂음(1회): `status=10000009 data=00000000 … -> down (poll 332)` → `S286 headless (USB-C cable down)` → `cable DOWN #1: DP port disconnect ret=0, PHY off ret=0, 133478 us` → `… hpd=0 … (poll 337)` → `… hpd=1 … -> up (poll 338)` → `NWOAS-ATC1: DP mode PASS (flipped=0)` → `cable UP #1 … PHY ret=0, DP port connect ret=0, 18154 us` → `link rate 2700 Mbit/s PASS` → `S254 monitor reconnected (timing modes 30)` → `S286 headless ended by this modeset (#1)` → `S251 modeset 1920x1080 60.00 Hz … in 312037 us` → `S254 reconnect modeset done (#1)`. 콘치님 눈: 화면 돌아옴. 기록 `logs/agxmed1g-s249-20261127-234321.khgvqc.vuart`.
- 실기 전: 뒤집어 꽂기, 모니터 전원 버튼, Windows 화면 끄기·켜기(절전 복귀), 케이블 없이 부팅 후 꽂기.
- 23:52~23:58 추가 실기(콘치님이 양쪽 끝을 뒤집어 가며 다시 꽂음): `cable UP #2`·`#3` flipped=0, **`cable UP #4 (flipped=1)`: `status=108282ff data=00008513 … flip=1` → `DP mode PASS (flipped=1)` → `reconnect modeset done in 311832 us (#4)`**. 네 번 모두 실패·예외 0. 뒤집힘 비트 풀이가 맞고 뒤집힌 방향의 PHY 설정이 실기에서 동작함 [사실].
