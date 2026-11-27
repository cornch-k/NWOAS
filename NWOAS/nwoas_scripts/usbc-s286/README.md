# S286 — USB-C 휴대용 모니터: 전원은 들어가고, 화면(DP 대체 모드)이 안 나옴 (2026-11-27) [호스트 시험만, 실기 전]

> 표기: **[사실]** = 코드·기록으로 확인. **[가설]** = 확인하지 않은 추측. **[호스트 시험만]** = 가짜 I2C로만 돌려 봄.
> 맥미니에는 아무것도 보내거나 실행하지 않았습니다(시리얼 장치·`run-*.sh`·`reboot.py`·작업 통로 사용 안 함). 기존 파일은 고치지 않았고 새 파일은 이 폴더와 `m1n1-gpu-hv2-s286/`에 있습니다.

## 0-0. 23:40 고침판: g286B (g286A 실기 결과 반영) [빌드만]

**g286A 실기(23:05)에서 GPU 드라이버는 정상으로 떴지만 Windows 해상도가 640x1136으로 잡히고 화면 갱신이 돌지 않았습니다. 원인은 코드로 보면 이렇습니다 [가설: 실기 줄로 확인 전]: Windows는 iBoot가 넘긴 임시 화면 크기(640x1136)를 받았고, 하이퍼바이저의 가상 패널은 1920x1080이라 높이 1136짜리 표면이 "패널에 안 맞음"으로 조용히 거절됐습니다(`display.c` present_begin의 크기 검사). g286B는 게스트에 처음부터 1920x1080 화면을 알려 줍니다. 할 일: 같은 명령 한 번.**

```
NWOAS_DISPLAY_HEADLESS=1 NWOAS_USBC_SWEEP=0 bash usbc-s286/run-s286.sh <지금 .out> <지금 LOG.link>
```

| 바뀐 것 | 내용 |
|---|---|
| 새 실행기 모듈 `headless_fb_module.py`(맨 먼저 돎) | `NWOAS_DISPLAY_HEADLESS=1`이고 화면 인자가 정확히 640x1136 임시 값이며 `/vram`(21 MiB)이 충분할 때만: 게스트 부트 인자의 화면을 **1920x1080, stride 7680**(같은 주소)으로 고치고 그 메모리를 지움. 조건이 하나라도 안 맞으면 아무것도 안 바꿈. 기록 줄 `NWOAS-FB S286 ...` |
| 하이퍼바이저 g286B (`hv2-g286A-to-g286B.patch`, 47줄) | 모니터 없이 설 때 초기 화면을 1920x1080으로 기술. 표면이 패널에 안 맞아 거절하면 `NWOAS-DCP-S286 present REFUSED: ...` 줄을 남김(g286A에서는 흔적이 없었음) |
| 빌드 | 두 번 빌드 같음. `out/m1n1-g286B-agx-hv2-headless.bin` sha256 `21a4394cb4d9c27773816f9e362c5cbb794c53a410a1eef012049e93fe1ae7b2` |
| 래퍼 | 판정을 일꾼 연결 직후가 아니라 D28 작업 뒤에 함(넘겨받기는 드라이버의 첫 요청 때 일어나므로 g286A판은 늘 `headless start=0`이었음). 마지막 줄에 `presents=<줄 수> refused=<줄 수>` 추가 |

| 판정 | 줄 |
|---|---|
| 화면 크기 전달 | 실행기 기록 `NWOAS-FB S286 guest boot arguments patched ... [7680, 1920, 1080]`, Windows 해상도 1920x1080 |
| 갱신이 돎 | `.vuart`에 `NWOAS-DCP-S251 present #1 ... (display off)` 이후 줄, 결과 파일 `presents`가 0이 아님, `refused=0`. Godot 프레임 수가 평소처럼 올라감 |
| 여전히 안 돎 | `present REFUSED` 줄이 있으면 그 줄의 크기가 원인. 그 줄도 `present #`도 없으면 Windows가 present를 아예 보내지 않는 것 → 드라이버 쪽(화면 꺼짐 상태·수직 동기 대기)을 봐야 함 [가설] |
| `NWOAS-FB S286 unchanged: guest boot argument layout mismatch` | 부트 인자 자리가 예상과 다름 → 모듈은 손대지 않음. 줄에 찍힌 값을 보내 주십시오 |

확인 못 한 것: 게스트 펌웨어(UEFI)가 1920x1080 화면 인자로 문제없이 뜨는지(HDMI가 있을 때는 늘 이 크기였음), 뒤에 도는 모듈들이 바뀐 화면 크기를 받아도 되는지(AGX 설정의 화면 영역 크기가 커짐).

## 0. 결론 (23:10 고침판)

**HDMI 없이 켜도 GPU 드라이버가 서도록 하는 하이퍼바이저 g286A를 만들었습니다 [빌드만, 실기 전]. 지금 할 일: `NWOAS_DISPLAY_HEADLESS=1 bash usbc-s286/run-s286.sh <.out> <.link>` 한 번(0-A절). USB-C 모니터에 그림이 나오는 것은 아직 아닙니다 — 칩은 이미 DP 대체 모드에 들어가 있고(0-B절, 실기 확인), 남은 것은 ATC PHY·DP 스위치·dcpext·화면 통로 넷입니다(4장).**

### 0-A. g286A: 모니터 없이도 화면 통로가 서게 하는 스위치 [빌드만]

| 항목 | 내용 |
|---|---|
| 무엇 | g285A + 스위치 하나(`NWOAS_DISPLAY_HEADLESS=1`, 설정 비트 0x80). 끄면(기본) g285A와 같은 동작 |
| 켜면 ① | 넘겨받을 때 주 DCP가 "모니터 없음"이면 `takeover FAILED` 대신 가상 1920x1080으로 섭니다. Windows의 화면 갱신은 "화면 꺼짐"일 때와 같은 길(DCP에 보내지 않고 시간 기준으로 끝냄)로 처리됩니다 |
| 켜면 ② | 1초 감시(S254)가 계속 묻다가 HDMI가 꽂히면 평소의 다시 연결 순서로 모드를 잡고 마지막 표면을 내보냅니다 |
| 켜면 ③ | 쓰는 중에 모니터가 사라지면(hpd 0) 그때부터 갱신을 DCP에 보내지 않습니다(g285A는 계속 보냄 — 2장의 후보 (가)와 관련) |
| 켜면 ④ | 모니터 없이 "화면 켜기"가 오면 실패 대신 성공으로 답합니다. 모니터 모드 바꾸기 요청은 모니터가 없는 동안 거절합니다 |
| 바꾼 파일 | `display.c`, `display.h`, `nwoas_agx.h`, `nwoas_agx_broker.c` — `hv2-g285A-to-g286A.patch`(sha256 67289f92…a97e, g285A 소스에 대면 `src-g286A`가 그대로 나오는 것 확인) |
| 빌드 | 두 번 빌드해 같음: `out/m1n1-g286A-agx-hv2-headless.bin` 2,359,296 B sha256 `4143e5093e2b0ce089c934f4762c2bb646ddfd851661efc2cf9bb3c09ef1206b`. 경고 44개(g285A와 같은 수), g285A와 달라진 오브젝트는 `display.o` `nwoas_agx_broker.o` `main.o` `usb_dwc3.o`(뒤 둘은 g285A 때도 판 이름 때문에 달라지던 것) |
| 호스트 시험 | **없음.** 이 경로(`display.c`의 넘겨받기)는 호스트 시험 틀이 없어 코드 읽기로만 확인했습니다. g285A의 호스트 시험 묶음(`build-g285a.sh`)도 다시 돌리지 않았습니다 |
| 실행기 | `agxdcp-s286-guest-test.sh`(g286A + `agx_hv2_module_s286.py` + `usbc_module.py`), `run-s286.sh`. 22:59에 지휘 세션이 돌린 `run-s286.sh`는 g285A판이었고, 지금 파일은 g286A판으로 다시 만든 것입니다 |

실기 절차(HDMI는 뽑은 채, 휴대용 모니터는 꽂은 채):

```
cd /Users/angigyeom/Desktop/DEV/NWOAS/nwoas_scripts
NWOAS_DISPLAY_HEADLESS=1 NWOAS_USBC_SWEEP=0 bash usbc-s286/run-s286.sh <지금 .out> <지금 LOG.link>
```

| 판정 | 줄 (`$LOG.vuart`, 결과 파일의 "headless lines") |
|---|---|
| 스위치가 들어감 | `NWOAS-AGX: G286A headless armed` |
| 통과 | `NWOAS-DCP-S286 DCP owned by the hypervisor WITHOUT a monitor (virtual 1920x1080, POST fb 640x1080)` 그리고 결과 파일 `headless start=1`, 이어서 `NWOAS-DCP-S251 present #1 ... (display off)` 줄, EL2 예외 0. Windows에서 GPU 드라이버가 정상(Win32_VideoController Status=OK, 1920x1080)이면 목표 달성 |
| 실패 ① | `takeover FAILED; scanout requests fail closed`가 그대로 → 스위치가 안 먹었거나 실패 이유가 "모니터 없음"이 아님(바로 윗줄을 봄) |
| 실패 ② | 섰는데 드라이버가 여전히 오류 → 드라이버가 화면 통로에서 보는 다른 값(모니터 연결 상태 등)이 있다는 뜻 [가설]. 브로커가 게스트에 주는 상태 값을 봐야 함(이번에 확인하지 않음) |
| HDMI를 나중에 꽂았을 때 | `NWOAS-DCP-S254 monitor reconnected ...` → `NWOAS-DCP-S286 headless ended by this modeset` → `S251 modeset 1920x1080`. 이 시험은 콘치님이 원할 때만(뽑았다 꽂기는 요청하지 않음) |
| 되돌리기 | `NWOAS_DISPLAY_HEADLESS` 없이 같은 명령(= g286A, 스위치 끔), 또는 `bash display-s285/run-s285.sh`(g285A), 또는 평소의 `bt-s268/run-s269.sh`(g262U) |

확인 못 한 것: g286A는 한 번도 부팅한 적이 없습니다. "화면 꺼짐" 길로 끝내는 갱신을 Windows 드라이버가 오래 받아도 괜찮은지(평소엔 화면이 꺼진 동안만 쓰던 길), 모니터 없는 DCP에 1초마다 GET_HPD를 계속 묻는 것이 오래 가도 괜찮은지.

### 0-B. 23:00 실기 결과: 칩은 이미 DP 대체 모드 [사실: `runs/run-s286-20261127-225924.txt`]

| 값 | 원시 | 풀이 |
|---|---|---|
| Status 0x1a | `ef828210` | 꽂힘, Source, DFP, 뒤집힘 없음(bit4=0) |
| Data Status 0x5f | `1185000000` | 데이터 연결, USB2, **DP 연결(bit8)**, HPD 높음(bit15), USB3 없음. 핀 배치 = (bits11:10=1)<<1 \| USB3(0) = 2 = **C** (tipd `tps6598x.h`의 "Map data status to DP spec assignments") |
| DP SID Status 0x58 | `03 01000000 8a000000 06040000 45000400` | 모드 진입됨. 받은 상태 0x8a = DP 싱크 연결·켜짐·HPD 높음. 설정 0x406 = DP 싱크로, DP 1.3 신호, **핀 배치 C(4레인 DP, USB3 없음)** [풀이는 DP 대체 모드 규격의 Configure VDO 비트 기억 기준] |
| ATC PHY 1 | LANE_MODE=0, CROSSBAR=0, POWER_STAT=0 | **PHY는 꺼진 채** → ②는 전원부터 올려야 함 |
| dcpext | pre-loaded=1 running=1 | 펌웨어는 올라가 있음 |
| 0x38(맥북 통로) | Status `2f860210` | 읽기만 했고 통로는 살아 있었음(실행이 끝까지 감, EL2 예외 0) |

핀 배치 C·뒤집힘 없음·4레인이 ②③의 입력값입니다. 이 모니터는 USB 허브가 없는 쪽(D가 아님)이라 PHY를 DP 전용(크로스바 `DP=10`, 레인 4개 모두 DP)으로 두면 됩니다 [가설: `m1n1/hw/atc.py`의 이름표 기준].

### 0-C. 아래 장들의 요약 (22:55 판)


**이번 차례에 USB-C 화면은 나오지 않습니다. HDMI 없이 USB-C 모니터 하나로 쓰려면 조각 다섯 개가 필요한데 그중 둘(ATC PHY를 DP 모드로 돌리는 코드, DP 스위치 길 잡기)이 지금 코드에 없습니다(4장). 그때까지 화면을 보려면 HDMI를 다시 꽂아야 합니다 — 가장 최근 기록의 부팅(22:50)은 HDMI가 없어 하이퍼바이저의 화면 통로가 닫힌 채입니다(2.1절). 지금 바로 할 일은 한 가지입니다: 모니터를 꽂은 채 `run-s286.sh`로 한 번 다시 켜서, 포트 관리 칩(CD3217)이 그 모니터와 DP 대체 모드에 들어갔는지를 기록으로 확정하는 것입니다(6장). 이 기록이 다음에 만들 것을 정합니다(3장 판정 표).**

1. **전원은 문제가 아닙니다 [사실: 콘치님 관찰].** 모니터에 "이 모니터는 DP Alt 모드에서 지원합니다" 안내가 뜬 뒤 신호 없음 → 절전이 됩니다(DP 대체 모드 신호가 와야 켜진다는 안내). 안내 화면이 뜬다는 것은 5 V가 나간다는 뜻입니다. 9월 기록에서도 이 포트는 꽂으면 스스로 전원 공급 쪽(Source)이 됐습니다(1장).
2. **칩은 하이퍼바이저나 Windows의 도움 없이 혼자 움직입니다 [사실: 코드].** 부팅 때 "전원 상태 0" 명령 하나를 받은 뒤로는 아무도 0x3f 칩을 건드리지 않습니다. Linux(tipd)도 이 칩에 DP 진입 명령을 보내지 않고 상태(Data Status 0x5f, DP SID Status 0x58)만 읽습니다. 그래서 **칩이 이미 DP 대체 모드에 들어가 있을 가능성**과 **들어가지 못했을 가능성**이 둘 다 열려 있고 [가설], 이 한 번의 읽기가 가립니다.
3. **22:33의 DCP 펌웨어 죽음은 USB-C 꽂힘이 아니라 HDMI를 뽑은 것과 이어질 수 있습니다 [가설] (2장).** USB-C 쪽에서 주 DCP로 가는 경로는 코드·ADT에 없습니다 [사실]. 반면 HDMI가 사라져도 하이퍼바이저는 화면 갱신을 주 DCP에 계속 보냅니다 [사실: 코드]. 그 기록에 "모니터 끊김" 줄이 없으므로, HDMI를 뽑은 것이 원인이라면 1초 감시가 알아채기도 전에 죽은 것입니다. HDMI를 뽑은 시각이 22:33:2x인지가 이것을 가릅니다. 다만 지금까지 끊김(hpd 0)을 본 부팅 12번 이상에서는 한 번도 죽지 않았으므로, 끊김 자체가 늘 죽이는 것은 아닙니다 [사실: 기록].

## 1. 지금 구성에서 0x3f 포트의 칩이 겪는 일

| 시점 | 무슨 일 | 0x3f 칩에 쓰는가 | 근거 |
|---|---|---|---|
| 1단계 m1n1이 하이퍼바이저로 넘어가기 직전 | IRQ 마스크 되돌리기 시도 → i2c0 전원 켜기 실패로 아무것도 안 함 | 아니오 | [사실] 실행기 기록 `logs/agxmed1g-s249-20261127-225057.iklp7V` 233~234행 `i2c: Error enabling power` / `usb: i2c init failed.`(21:48 기록은 236~237행); `proxy.c:94` |
| 하이퍼바이저 시작(`usb_init`) | 두 칩 모두 전원 상태가 0이 아니면 `SSPS 0`, 그 뒤 인터럽트 마스크를 0으로(모두 가림) | 예(SSPS, 마스크) | [사실] `usb.c:296-304`, `tps6598x.c:173-190`, `:104-128`; 같은 기록 337~338행 `usb: HPM hpm0/hpm1 ... powerup OK`. 두 기록 모두 g262U 부팅이고, 소스 줄 번호는 g285A 것(`usb.c`·`tps6598x.c`는 g262U→g285A 패치 세 개에 들어 있지 않아 같음) |
| `hv_init` | "안 쓰는 포트"의 인터럽트 마스크 되돌리기. 이때 USB1은 아직 "쓰는 중"으로 표시돼 있어 0x3f는 건너뜀 → 마스크 0 그대로 | 아니오 | [사실] `hv.c:71`, `usb.c:386`(usage 검사), 파이썬 쪽이 USB1 usage를 0으로 만드는 것은 그 뒤 `hv/__init__.py:1867`(hv_init) → `:2402-2407`(start) |
| Windows 실행 중 | 하이퍼바이저에 i2c0를 쓰는 코드 없음. 실행기 모듈 가운데 I2C를 쓰는 것은 소리(i2c1)뿐 | 아니오 | [사실] `hv*.c`에 tps/i2c 호출 없음(grep), `sound-s256/audio_module.py:262` |
| 꽂힘 | 칩 펌웨어가 스스로 CC 감지·역할·VBUS·PD·대체 모드 처리. 인터럽트는 가려져 있어 아무에게도 알리지 않음 | — | [사실] 9월 D69: SSPS 뒤 Status `ef480210`(꽂힘, Source, DFP), PowerStatus `0100`(연결, Source) — `NWOAS-STATUS-2026-09-06.md:724-725`, `m1n1_windows/logs/usbc-d69-after-settle.log` |

- Windows가 i2c0를 쓰는지: 작업 폴더의 ACPI 원본(`.asl`/`.dsl`/`.aslc`/`.dsc`) 어디에도 i2c0 주소(0x235010000)가 없습니다 [사실: grep]. Windows에 i2c0 장치가 보이지 않으므로 쓰지 않습니다.
- 전원이 안 나갈 경로는 코드에서 찾지 못했고, 콘치님 관찰로 전원은 나가는 것이 확인돼 순위 표는 만들지 않았습니다.

## 2. 22:33 DCP 펌웨어 죽음 (`rtkit(dcp): IOP crashed!`, `Message 1: CXXnew:576`)

**USB-C 모니터가 주 DCP를 죽일 경로는 없습니다 [사실: 코드·ADT]. 남는 후보는 둘입니다 [가설]: (가) HDMI를 뽑는 순간 진행 중이던 화면 갱신 때문에 펌웨어가 죽음, (나) 갱신 횟수가 쌓여 펌웨어 메모리가 바닥남. HDMI를 뽑은 시각이 죽은 시각(22:33:2x)과 같으면 (가)입니다. 기록 파일의 마지막 쓰기는 22:33:26입니다 [사실: 파일 시각]. 죽은 줄은 그 직전입니다(초 단위는 이 시각에서 미룬 것).**

| 본 것 | 결과 | 근거 |
|---|---|---|
| 주 DCP(`/arm-io/dcp`)와 USB-C DP의 연결 | ADT에서 DP 스위치에 물린 것은 `dcpext`뿐(`dp-switch-ufp-*`). `dcp`에는 그런 속성이 없음. `atc1-dpphy`·`atc1-dpin0`의 `dp-switch-parent`는 `dcpext`와 같은 85 | [사실] 저장된 ADT `agx-g1-s246/evidence/g0-adt-20261116-live1/adt.bin` |
| 꽂힘 신호가 DCP로 가는 길 | 소프트웨어가 DP 포트 서비스에 "연결됨/HPD"를 불러 줘야 함(`dcp/dptx_port_ep.c:165 dptxport_connect`, `:197 dptxport_set_hpd`). J274 설정은 이 서비스를 띄우지 않음(`display.c:43-49`에 dptx 항목 없음) → 하이퍼바이저는 주 DCP에 그런 호출을 하지 않음 | [사실] 코드 |
| 같은 죽음이 전에 있었나 | 기록 403개 가운데 이번 한 번뿐 | [사실] `grep "IOP crashed" logs/*.vuart` |
| 그 부팅의 화면 갱신 횟수 | 25,600회 기록 직후에 죽음. 지금까지 최대는 19,456회(11-18, 안 죽음), 17,408회(11-27 20:37, 안 죽음) | [사실] 각 기록의 마지막 `S251 present #` |
| 죽기 직전 USB 움직임 | 죽기 약 70초 전(t=2651~2661초)에 xHCI 명령 1건 | [사실] 같은 기록 `S233 MC` 줄. 어느 장치인지는 모름 |
| HDMI가 사라졌을 때 하이퍼바이저가 하는 일 | 1초마다 GET_HPD로 물어 hpd=0이면 `NWOAS-DCP-S254 monitor disconnected` 한 줄을 찍고 **그 밖에는 아무것도 바꾸지 않음**(`powered` 그대로) → Windows의 화면 갱신마다 SWAP_BEGIN/레이어/SWAP_END를 모니터 없는 DCP에 계속 보냄. SET_MODE는 다시 보내지 않음(다시 연결됐을 때만) | [사실] `display.c:1818-1821`(끊김: 기록만), `:2004-2005`(갱신은 `powered`만 봄), `:1741`(재설정은 재연결 때) — 줄 번호는 g285A. g262U와의 차이: g283A 패치는 이 구간을 건드리지 않고, g284A는 모드 바꾸기를 더했고, g285A는 끊김 줄의 자리만 옮김(`hv2-*.patch` 세 개 grep) → 끊김 때의 동작은 g262U도 같음 |
| 그 기록에 끊김 줄이 있나 | **없음.** `S254`·`hpd` 줄이 하나도 없고 죽기 직전까지 갱신 실패 0 | [사실] `grep -i "S254\|hpd"` 결과 없음, 1895행 `failures 0` |
| 끊김(hpd 0)을 본 부팅은 죽었나 | **아니오.** `S254 monitor disconnected`가 찍힌 기록 12개 이상 모두 DCP 죽음 0. 예: 11-27 09:18 부팅은 끊김(갱신 2,048회 무렵) 뒤 9,216회까지, 11-20 18:03 부팅은 다시 연결 8번 | [사실] `grep "S254 monitor disconnected" logs/*.vuart`와 각 기록의 마지막 `present #`. 끊겨 있는 동안 갱신이 몇 번 갔는지는 세지 않음 |
| 모니터 전원을 껐을 때는 죽었나 | 11-27 20:27에 HDMI 모니터 전원 끄기 → `hpd 0, modes 45/0`이 잡혔고 DCP는 안 죽음 | [사실] `display-s285/README.md` 0장 2번. 다만 전원 끄기와 케이블 뽑기는 DCP가 보는 것이 다를 수 있음 [가설] |

- `CXXnew:576`: RTKit 펌웨어의 C++ `new`가 실패했을 때의 줄 번호로 읽힙니다 [가설: 펌웨어 소스가 없어 확인 불가. 웹에서 이 문자열을 찾는 일은 하지 않았습니다].
- 가르는 법: ① 콘치님이 HDMI를 뽑은 시각. ② HDMI를 꽂고 쓰는 부팅에서 `S251 present #`가 25,600을 넘기는지(넘기면 (나)가 아님). ③ (가)가 맞다면 고침은 "끊김을 본 뒤에는 갱신을 DCP에 보내지 않고 화면 꺼짐처럼 처리"인데, 끊김을 보기 전에 죽는 경우는 이것으로 막지 못합니다 — 그 경우는 HDMI를 뽑기 전에 Windows 화면을 끄는 수밖에 없습니다 [가설]. 실기로 다시 뽑아 보는 시험은 콘치님 계실 때만 하십시오.

### 2.1 가장 최근 기록의 부팅(22:50, HDMI 없이 켬)

이 기록의 실행기 머리말은 하이퍼바이저가 **g262U**(`m1n1-g262U-agx-hv2-latch.bin`)라고 적고 있습니다 [사실: `logs/agxmed1g-s249-20261127-225057.iklp7V` 6~7행]. 지휘 세션이 알려 준 "g285A로 다시 켬(22:47)"과 다르니 확인해 주십시오.

| 본 것 | 값 | 근거 |
|---|---|---|
| iBoot가 넘긴 화면 | 640x1136 (모니터가 없을 때의 임시 값) → **이 부팅에서 iBoot는 USB-C 모니터를 켜지 않았음** | [사실] `logs/agxmed1g-s249-20261127-225057.iklp7V.vuart` 1108행 `fb_dva=0x13dc000 640x1136` |
| 주 DCP | `hpd (no display reported) failed` → `takeover FAILED; scanout requests fail closed` | [사실] 같은 기록 1109~1110행 |
| 뜻 | Windows는 떠 있어도 그림을 내보낼 곳이 없습니다. HDMI를 다시 꽂아도 이 부팅에서는 통로가 닫힌 채일 수 있습니다 [가설: 닫힌 뒤 다시 여는 경로를 확인하지 않음] → HDMI를 꽂고 다시 켜는 것이 확실합니다 | |

## 3. 이번에 만든 것: 게스트 시작 전에 두 칩을 읽는 모듈 (새 하이퍼바이저 불필요)

`usbc_module.py`는 `run_guest.py -m`으로 맨 먼저 돌며, 프록시로 i2c0 컨트롤러를 직접 움직여 CD3217 레지스터를 **원시 바이트 그대로** 실행기 기록에 남깁니다(`HVLOG: NWOAS-USBC S286 ...`). 소리 모듈이 i2c1에서 쓰는 것과 같은 방식입니다.

| 대상 | 읽는 것 | 쓰기 |
|---|---|---|
| 0x38 (맥북 통로) | 31개 레지스터 | **없음.** 쓰기 함수가 0x3f가 아닌 주소를 거부합니다 |
| 0x3f (모니터 쪽) | 31개 + (기본) 0x00~0x7f 전부 | 기본 없음. `NWOAS_USBC_FIX`를 줄 때만 |
| ATC PHY 1, `dcpext` | 레인 모드(0x48)·크로스바(0x4c)·전원 상태, 펌웨어 적재 여부 | 없음 |

읽는 레지스터: Mode 0x03, Version 0x0f, IntEvent1 0x14, IntMask1 0x16, Status 0x1a, PowerState 0x20, SysConf 0x28, CtrlConf 0x29, BootFlags 0x2d, Rx/Tx Source·Sink Caps 0x30~0x33, Active PDO/RDO 0x34/0x35, SinkReq 0x36, PowerStatus 0x3f, PDStatus 0x40, Tx Identity 0x47, **Rx Identity SOP 0x48**, SOP' 0x49, Rx Attention 0x4e, Rx VDM 0x4f, **DP SID Config 0x51**, Intel VID Config 0x52, User VID Status 0x57, **DP SID Status 0x58**, Intel VID Status 0x59, **Data Status 0x5f**, Type-C State 0x69, SleepConf 0x70. 번호와 비트 이름은 Linux `drivers/usb/typec/tipd`(`core.c`, `tps6598x.h`)에서 가져왔고(이름만, 코드는 옮기지 않음), tipd에 없는 번호(0x30~0x36, 0x47, 0x49~0x52, 0x57, 0x69)는 TI TPS6598x 문서 기억에서 온 것이라 **[가설]**입니다. 틀린 번호는 길이 0이나 엉뚱한 값으로 나올 뿐 해가 없고, 전체 훑기(0x00~0x7f)가 그것을 덮습니다.

스위치(실행기 환경 변수):

| 변수 | 기본 | 뜻 |
|---|---|---|
| `NWOAS_USBC` | 1 | 0이면 모듈이 한 줄만 찍고 아무것도 안 함 (= S285) |
| `NWOAS_USBC_SWEEP` | 1 | 0x3f의 0x00~0x7f 전부 읽기(약 10초 [가설: 재 보지 않음]). 0이면 31개만 |
| `NWOAS_USBC_PRE_WAIT` | 0 | 초. 기록 뒤 그 시간 동안 0x3f의 상태 4개를 0.5초마다 읽어 바뀔 때마다 한 줄. 꽂았다 뽑으며 칩 반응을 볼 때 |
| `NWOAS_USBC_FIX` | 없음 | 0x3f에만: `ssps`(전원 상태 0), `disc`(1초 끊었다 다시 붙기 → PD·대체 모드 다시 협상), `gaid`(칩 펌웨어 다시 시작, 마지막 수단). 보호 조건(프록시가 USB0, hpm0=0x38, hpm1=0x3f)이 안 맞으면 거부 |

### 기록을 읽는 법 (판정 표)

`port 0x3f DECODED(hypothesis) ...` 한 줄과 원시 값으로 봅니다. 해석 비트 배치는 TI 표준 기준이라 Apple 펌웨어에서 다를 수 있습니다 [가설] — 원시 값이 기록입니다.

| 나온 것 | 뜻 | 다음 행동 |
|---|---|---|
| `plug=0` 또는 `pwr_conn=0` | 칩이 꽂힘을 못 봄(콘치님 관찰과 어긋남 → 포트가 반대일 수 있음. `link(read-only) 0x38` 쪽 값을 봄) | 포트 확인 |
| `power_state`가 0이 아님 | 칩이 다시 잠듦 | `NWOAS_USBC_FIX=ssps`로 한 번 더 |
| `data_conn=1`, **`dp_conn=0`**, Rx Identity SOP(0x48)가 비어 있음 | 칩이 모니터 정체를 묻지도 않음(대체 모드 탐색 안 함) | `NWOAS_USBC_FIX=disc`로 다시 협상시켜 보고, 그래도 같으면 DP SID Config(0x51)·SysConf(0x28) 값을 0x38과 견줘 DP가 꺼져 있는지 봄 |
| `dp_conn=0`인데 Rx Identity SOP는 채워져 있고 DP SID Status(0x58) mode_status가 0 | 탐색은 했으나 진입 안 함 → 칩이 진입을 호스트에 맡기는 설정일 수 있음 [가설] | 0x51 값과 TI 문서의 대체 모드 진입 명령을 근거로 진입 명령 스위치를 만듦(이번엔 근거가 없어 넣지 않음) |
| **`dp_conn=1`**, `dp_pin=…`, `hpd_level=1` | 칩 쪽은 끝남. 모니터의 "미지원" 안내는 신호가 안 와서 뜬 것 | 4장의 PHY·dcpext 단계로 감. `dp_pin`(C=4레인, D=2레인+USB3 — tipd `tps6598x.h:223-228`의 값 표)과 `flip`이 PHY 설정 입력값 |
| 읽기가 모두 `ERR` | 프록시에서 i2c0를 못 움직임 | 모듈 문제. Windows는 그대로 켜짐. 줄을 보내 주시면 고침 |

## 4. 화면(DP 대체 모드)까지 필요한 조각

**목표는 미러가 아니라 "HDMI가 없을 때 USB-C(DP) 하나로 쓰기"입니다. 이 경우 하이퍼바이저의 화면 통로가 쓰는 DCP를 주 DCP 대신 dcpext로 바꾸기만 하면 되므로 ⑤는 작아지고 Windows 드라이버는 그대로입니다. 큰 일은 ②(ATC PHY DP 모드)와 ③(DP 스위치)입니다.**

| # | 조각 | 지금 코드에 | 근거 | 크기 |
|---|---|---|---|---|
| ① | CD3217이 DP 대체 모드 진입, 핀 배치·방향·HPD를 알려 줌 | 칩 펌웨어가 스스로 함(Linux도 읽기만). 읽는 코드 = 이번 모듈 | [사실] tipd `core.c:576-612`, `:690-727` / 이번 `usbc_module.py` | 6장 한 번으로 확정 |
| ② | ATC PHY 1을 DP 모드로(레인 모드, 크로스바, PLL·링크 속도, 전압 스윙) | **없음.** `usb.c:120 usb_phy_bringup`은 USB용 전원·리셋만, `kboot_atc.c`는 Linux에 넘길 조정값 표만. 프록시에는 레지스터 이름표만 있음(`m1n1/hw/atc.py:82-106` 크로스바 `DP=10`/`USB3_DP=8`, 레인 모드 `DP=2`) | [사실] grep `CROSSBAR|LANE_MODE` 결과 C 소스에 없음 | 큼. Linux `phy-apple-atc`의 DP 부분(링크 속도별 설정표 포함)을 순서만 참고해 새로 써야 함. 퓨즈 조정값 필요 |
| ③ | `atc1-dpxbar`(DP 스위치)에서 dcpext → ATC1로 길 잡기 | **없음** | [사실] grep `dpxbar` 결과 없음. ADT 노드는 있음(reg 0x503030000) | 중간 [가설: 레지스터 뜻을 아직 모름] |
| ④ | `dcpext` 펌웨어 켜기 + DP 포트 서비스(연결·HPD·레인 수·링크 속도 콜백) + iBoot 통로로 모드 설정·표면 | **대부분 있음, J274에서 안 써 봄.** dcpext 펌웨어는 iBoot가 이미 올려 둠(`iop-dcpext-nub` pre-loaded=1, running=1, 11-16 ADT). `display.c`의 M2용 설정(`:53-60`)이 같은 노드 이름(`/arm-io/dcpext`, `dart-dcpext`, `dart-dispext0`)을 씀. `dcp/dptx_port_ep.c`의 콜백은 `dptx_phy.c`(M2의 HDMI용 PHY, `dptx-phy,t8112`/`t602x`)만 부르므로 ②에 맞춘 연결이 필요 | [사실] 코드·ADT | 중간 |
| ⑤ | 화면 통로가 dcpext를 쓰게 하기(USB-C 단독) | **없음, 그러나 작음.** `display.c:34-35`의 DCP 상태는 하나(`static dcp_dev_t *dcp; static dcp_iboot_if_t *iboot;`)이고 어느 DCP를 쓸지는 설정 표가 정함(`display.c:43-49` J274 = 주 DCP). M2용 표(`:53-60`)가 이미 dcpext를 같은 노드 이름으로 씀 → J274용 dcpext 표를 하나 더 두고, 스위치(또는 주 DCP가 "모니터 없음"일 때)로 고름. 화면 크기는 기본이 1920x1080이고(`HV_AGX_SCANOUT_J313_WIDTH`), 모니터의 모드 목록을 쓰는 길은 g284A의 `NWOAS_DISPLAY_MODES=1`에 있음 — 그 모니터의 모드에 맞추는 데 이것을 씀 | [사실] 코드 | 작음~중간. 두 화면 동시(미러·확장)는 목표가 아니므로 하지 않음 |

순서와 각 단계의 실기 판정:

1. **6장 실행 → 3장 판정 표.** (오늘, 재시작 1회)
2. **`dcpext_probe_s286.py`(초안, 안 돌려 봄)**: Windows 없이 대기 상태 프록시에서 dcpext가 켜지는지, DP 포트 서비스가 "ATC1 DP PHY에 연결"을 받는지, HPD가 올라오는지 봅니다. ②가 없으므로 HPD가 안 올라오는 것이 예상입니다 [가설]. 올라온다면 DCP 펌웨어가 PHY 일부를 스스로 한다는 뜻이라 ②가 줄어듭니다. 처음 해 보는 일이므로 콘치님 계실 때만 하십시오.
3. ② ATC PHY DP 모드를 프록시 파이썬으로 먼저 만들어(재빌드 없이 반복) 2번 스크립트에서 HPD·모드 목록이 나오는 것을 봅니다. 판정: `RESULT monitor seen by dcpext`.
4. 같은 스크립트에서 모드 설정 + 표면 한 장 → 모니터에 그림. 여기까지가 "DP가 된다"의 첫 실기 증거입니다.
5. ②~④를 하이퍼바이저 C로 옮기고 ⑤(주 DCP에 모니터가 없으면 dcpext로 화면 통로 열기)를 붙여 g286A. 판정: HDMI 없이 켠 부팅에서 `takeover FAILED` 대신 dcpext로 모드 설정 줄이 나오고 휴대용 모니터에 Windows 화면.

참고: 22:50 부팅에서 iBoot는 USB-C 모니터를 켜지 않았습니다(2.1절, 한 번 본 것). 늘 그렇다면 "iBoot가 해 둔 상태를 이어받기"는 USB-C에는 쓸 수 없고, PHY부터 직접 올려야 합니다.

## 5. 하지 않은 것과 이유

| 항목 | 상태 | 이유 |
|---|---|---|
| 새 하이퍼바이저 g286A (`m1n1-gpu-hv2-s286/`) | **만듦(0-A절)** — 모니터 없이 서는 스위치만. USB-C 쪽 코드는 들어 있지 않습니다 | 전원 고침은 전원이 정상이라 대상이 없어졌습니다 |
| Windows가 떠 있는 동안의 칩 감시(틱에서 읽기) | 만들지 않음 | 위와 같음. 필요해지면: `hv_tick` 끝에서 1초마다 0x3f의 0x1a/0x3f/0x5f를 한 틱에 하나씩, 조용한 읽기 함수로(기존 `i2c_smbus_read`는 길이가 다르면 매번 printf — CD3217은 PowerStatus를 10바이트로 답함), 스위치는 AGX 설정 비트가 아닌 별도 프록시 요청으로 |
| DP 진입 명령 | 넣지 않음 | 칩이 스스로 하는지부터 확인해야 하고, Apple 펌웨어에서 통하는 명령의 근거가 없습니다 |
| ②③⑤ 구현 | 안 함 | 4장. 입력값(핀 배치·방향)이 6장 결과에 달려 있습니다 |

## 6. 실기 절차 (지휘 세션)

모니터는 0x3f 쪽 포트(전원선에서 먼 쪽 USB-C)에 **꽂은 채** 둡니다. HDMI는 꽂혀 있든 아니든 이 기록에는 상관없지만(게스트 시작 전에 읽음), Windows 화면을 보려면 꽂고 켜야 합니다.

```
cd /Users/angigyeom/Desktop/DEV/NWOAS/nwoas_scripts
bash usbc-s286/run-s286.sh <지금 실행기 .out> <지금 LOG.link>
```

- 페이로드·다른 모듈은 S285와 같고 하이퍼바이저는 g286A입니다(0-A절; 스위치를 안 주면 g285A와 같은 동작). 달라지는 것은 게스트 시작 전에 i2c0를 읽는 약 10~20초 [가설: 재 보지 않음]뿐입니다.
- 통과 줄: 결과 파일 `usbc-s286/runs/run-s286-*.txt`에 `usbc record=1 dp_conn=<0|1>`과 마지막 `S286 DONE ... usbc=1`. `port 0x3f DECODED(hypothesis)` 줄을 3장 판정 표에 대 봅니다.
- 실패 줄: `NWOAS-USBC S286 FAILED ...` 또는 레지스터마다 `ERR` → 모듈만의 문제이고 Windows는 평소대로 켜져야 합니다. `STOP: usbc_module.py differs from the pinned one` → `python3 -I usbc-s286/make_s286.py --force`로 다시 생성.
- 0x38에 대한 걱정: 읽기만 하지만 같은 i2c0 버스를 씁니다. 맥북 통로의 USB 데이터는 칩을 거치지 않으므로 읽기가 통로를 끊을 경로는 알지 못합니다 [가설]. 9월 D68에서도 프록시로 두 칩을 읽었습니다([사실] `m1n1_windows/bringup_atc1.py:116`).
- 꽂았다 뽑으며 보고 싶으면: `NWOAS_USBC_PRE_WAIT=60 bash usbc-s286/run-s286.sh ...` (그 60초 동안 `watch 0x3f ...` 줄이 바뀌는지).
- 다시 협상시켜 보려면(판정 표의 3행일 때만): `NWOAS_USBC_FIX=disc bash usbc-s286/run-s286.sh ...`. 모니터가 1초쯤 꺼졌다 켜집니다.
- **되돌리기**: `bash display-s285/run-s285.sh <.out> <.link>` (이 폴더를 안 씀). 또는 `NWOAS_USBC=0`.

## 7. 파일과 확인한 것

| 파일 | sha256 | 확인 |
|---|---|---|
| `usbc_module.py` | d436d309e5b102d8427b54a631d6d404be3bdee582d7cb9fb7159f152b235612 | 호스트 시험 15항목 통과(`python3 -I -B hosttest/test_usbc_module.py` → `USBC MODULE TEST: PASS`): 블록 읽기 틀, 9월 D68 바이트 해석, 응답 없는 칩, 0x38 쓰기 없음, 보호 조건 없으면 고침 거부. 모듈이 쓰는 ADT 속성 이름은 저장된 ADT로 대조(hpm0=56, hpm1=63, i2c0=0x235010000, atc-phy1=0x502a90000) |
| `agxdcp-s286-guest-test.sh` | b1e83712bf9d740df8cb788b54d0bd4b5dc2727be83dd9883bb9907d8f923d77 | `bash -n`, S285 실행기와의 차이가 하이퍼바이저 3줄·모듈 2개·스위치 검사·기록 줄뿐임을 diff로 확인 |
| `agx_hv2_module_s286.py` | f3cb96e8f1fa4fcb697f310f4bc7479bb0fe26a0bf033b72e25c0cb93528022d | S285 모듈 + `NWOAS_DISPLAY_HEADLESS`(비트 0x80). 끄면 설정 바이트가 S285와 같음(코드 차이 diff로 확인, 실행해 보지는 않음) |
| `out/m1n1-g286A-agx-hv2-headless.bin` | 4143e5093e2b0ce089c934f4762c2bb646ddfd851661efc2cf9bb3c09ef1206b | 두 번 빌드 같음(`m1n1-gpu-hv2-s286/g286A-1`, `g286A-2`) |
| `run-s286.sh` | 9a87c844f8e9f78d620a4a90e33a04edc405f73eb927ef7ed53e73a3c50b689b | `bash -n`, S285 래퍼와의 diff 확인 |
| `make_s286.py` | — | 위 둘을 만든 스크립트 |
| `dcpext_probe_s286.py` | — | 문법만. **초안, 안 돌려 봄** |
| `hosttest/test_usbc_module.py` | — | 가짜 I2C 컨트롤러 |

확인 못 한 것:

- 긴 읽기(Identity 49바이트, 전체 훑기 64바이트)가 컨트롤러 FIFO 깊이 안에서 맞게 읽히는지. 9월에 실기에서 된 것은 18바이트 이하입니다. 깊이를 넘으면 오류 없이 틀린 바이트가 남을 수 있으므로 **긴 값은 Status 0x1a·PowerStatus 0x3f·DP SID Status 0x58·Data Status 0x5f 같은 짧은 값보다 덜 믿으십시오.** 의심되면 `NWOAS_USBC_SWEEP=0`.
- `dcpext_probe_s286.py`의 전원 장치 이름 `DISPEXT_CPU0`은 저장된 ADT에 있는 이름입니다 [사실]. 그 밖의 동작은 안 돌려 봄.
- 실제 컨트롤러에서 이 모듈의 읽기가 되는지(가짜로만 시험). FIFO에 쓰는 순서는 `m1n1/hw/i2c.py`와 같지만 `.set()` 대신 값을 바로 씁니다.
- CD3217(Apple 펌웨어)의 비트 배치가 TI 표준과 같은지. 9월 값 `ef480210`을 TI 배치로 읽으면 VBUS 칸이 0으로 나와 어긋나 보이는 데가 있습니다.
- 모니터가 꽂힌 포트가 0x3f 쪽인지(콘치님께 확인받지 않음 — 0x38 쪽 값도 같이 찍히므로 기록에서 드러납니다).
- 페이로드 ACPI에 i2c0 장치가 있는지, `CXXnew:576`의 정확한 뜻, 휴대용 모니터가 요구하는 핀 배치.
