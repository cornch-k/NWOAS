# S284 — 모니터가 알려 온 해상도로 바꾸기: 하이퍼바이저 g284A (2026-11-27) [빌드만, 실기 전]

> 표기: **[사실]** = 코드·기록으로 확인. **[계산]** = 코드의 식에 값을 넣어 셈. **[가설]** = 확인하지 않은 추측. **[빌드만]** = 빌드·호스트 시험까지만 함.
> 맥미니에서는 돌지 않았습니다. 평소 바이너리·실행기·래퍼, `port-j274/gpu/driver-p15`, `m1n1-gpu-hv2`, `m1n1-gpu-hv2-s283`은 고치지 않았습니다(읽기만).

## 0. 결론

1. **하이퍼바이저 쪽은 준비됐습니다 [빌드만].** g284A = g283A + 모니터 모드 표·모드 바꾸기 명령·EDID. 실행기가 `NWOAS_DISPLAY_MODES=1`을 줄 때만 켜지고, 주지 않으면 g283A와 같습니다(호스트 시험: 같은 게스트 레지스터 순서에 g283A와 g284A의 기록 356줄이 한 바이트도 다르지 않음).
2. **4K가 실제로 나오려면 Windows 드라이버 고침이 필요합니다.** 과제 문서 `BATON-TASK-P55-display-modes.md`에 바꿀 자리·ABI·시험·끝났다는 기준을 적었습니다. 지금 드라이버(2787)는 원래 크기를 시작 화면(1920×1080)으로 고정하고 모니터 정보를 Windows에 알리지 않습니다 [사실, 1장 (e)].
3. **EDID·모니터 이름·물리 크기는 iBoot DCP 통로에서 얻을 수 없습니다 [사실, 1장 (a)].** 그래서 하이퍼바이저가 DCP의 모드 목록으로 EDID를 만들고, 물리 크기는 실행기에 콘치님이 넣은 값(`NWOAS_DISPLAY_SIZE_CM`)을 씁니다. 이름은 "NWOAS DCP"로 나옵니다(모니터 실제 이름이 아님).
4. **실행 중 1920×1080이 아닌 모드로 바꾼 적은 한 번도 없습니다 [가설: 된다].** DCP가 3840×2160@60 모드 설정과 4K 표면 화면 전환을 받는지, HDMI 594 MHz 연결이 되는지는 5장 순서로만 압니다.

## 1. 조사 — 지금 화면 경로 (g283A·드라이버 2787)

### (a) 모드 목록·색 모드·EDID를 어디서 얻나

| 무엇 | 자리 | 내용 |
|---|---|---|
| iBoot DCP 통로의 호출 | `m1n1-gpu-hv2-s283/…/src/dcp_iboot.c` 51~61 | SET_SURFACE 1, SET_POWER 2, GET_HPD 3, GET_TIMING_MODES 4, GET_COLOR_MODES 5, SET_MODE 6, SWAP_BEGIN 15, SWAP_SET_LAYER 16, SWAP_END 18 — 9개 [사실] |
| 공개 소스 대조 | GitHub `AsahiLinux/m1n1` `src/dcp_iboot.c`, `aurora-silicon/linux` `drivers/gpu/drm/apple/ibootep.c`, `LiberNT/LiberNT` `drivers/directx/appledcp/dcp.c` | 같은 번호들. EDID·이름·크기 호출 없음 [사실: 11-27 `gh api`·`gh search code`로 원문 확인]. 7~14·17번이 펌웨어에 있는지는 공개 자료에 없음 [확인 못 함] |
| 타이밍 모드 한 개 | `dcp_iboot.h` 73~79 | valid, width, height, fps(16.16), **해석 안 된 8바이트** [사실]. g284A는 기능을 켜면 이 8바이트를 전부 한 번 찍습니다(`NWOAS-DCP-S284 timing[i] … pad`) |
| 색 모드 한 개 | 같은 파일 81~88 | valid, colorimetry, eotf, encoding, bpp(+4바이트). 타이밍과 묶여 있지 않은 한 목록 [사실] |
| 물리 크기를 주는 곳 | Asahi Linux `drivers/gpu/drm/apple/parser.c` 621~649 `parse_display_attributes` | "MaxHorizontalImageSize/MaxVerticalImageSize"(cm) — **주 통로(IOMFB)** 의 값. 이 하이퍼바이저는 그 통로를 쓰지 않음 [사실] |
| 11-27 부팅에서 받은 것 | `logs/agxmed1g-s249-20261127-091813.JLoVYa.vuart` 947~970 | 타이밍 45개(4K 8가지 재생률 ×2, 2560×1440@59.95, 1080p 7가지 등), 색 35개 [사실] |
| 대안 | `src-g284A/src/nwoas_display_modes.h` | 모드 목록 + 표준 타이밍 표(CEA-861·DMT·CVT-RB) + 실행기가 준 크기로 EDID 1.4 + CTA-861 256 B를 만듦 [빌드만] |

### (b) 실행 중 모드 바꾸기

| 무엇 | 자리 | 내용 |
|---|---|---|
| 순서 | g283A `display.c` 1334~1489 `nwsvc_seq_step` | HPD → 켜기 → 100 ms → 타이밍 목록 → 색 목록 → SET_MODE → 지금 표면 화면 전환. 비동기, HV 틱마다 한 단계 [사실] |
| 원하는 모드 | 같은 파일 1084~1085, 1391~1407 | 1920×1080@60 고정. 없으면 실패 [사실] |
| 이미 실기에서 돈 것 | 11-27 `.vuart` 984~1006, 1318~1322 | 화면 켤 때마다 이 순서 전체: 102,775·117,350·103,473 µs, 재연결 318,923 µs [사실] |
| 시간 한도 | `dcp_iboot.c` 16~17, 466~473 | 명령마다 0.5 s, 켜기·SET_MODE 5 s [사실] → 최악 약 24 s, 실패 후 되돌리면 약 48 s [계산] |
| 부팅 m1n1의 모드 고르기 | `display.c` 116~143 | 폭 ≤1920·높이 ≤1200·60 Hz 이하를 앞세움 — 시작 화면(POST, /vram) 1920×1080 [사실]. g284A도 이것은 그대로 둠 |

### (c) 표면 크기 한도

| 무엇 | 값 | 출처 |
|---|---|---|
| `/vram` (시작 화면) | 0xbe3f60000~0xbe5460000 = 22,020,096 B (21 MiB) | `logs/s264i-launch-20261126-010515.log` 189 [사실] |
| 4K BGRA8888 한 장 | 3840×4×2160 = 33,177,600 B (31.6 MiB) | [계산] → `/vram`에는 안 들어감. 그래서 시작 화면은 1920×1080 그대로 두고, 4K는 풀의 표면으로만 보임 |
| 출력 서비스 표면 풀 | 0x3b800000 = 997,195,776 B (952 MiB), DCP 주소 창 0x60000000 | `.vuart` 5줄, `display.c` 1513 [사실] |
| 풀에 4K 몇 장 | 30장 | [계산]. g284A는 4장이 들어가야 SETTABLE |

### (d) 하이퍼바이저에 1920×1080이 박힌 자리 (g283A)

| 자리 | 내용 | g284A |
|---|---|---|
| `hv_agx_scanout_broker.h` 46~49 | J274 원래 크기 1920×1080·7680·0x7e9000 | 시작값으로만 씀 |
| `hv_agx_scanout_broker.c` 13~14, 51~57, 66~95, 197~200, 230 | 전체 패널 목적지, 원래 크기 검사, 늘림 검사, PRESENT 기본 목적지 | 패널 크기 변수(`panel_*`)로. 시작값이 같아 동작 같음 |
| `display.c` 1084~1085, 1391~1407 | 원하는 모드 | `nwmode.want_*`(시작값 1920×1080@60) |
| `display.c` 1729~1734 | 목적지가 넘겨받은 모드 안에 있는지 | 그대로(지금 모드 기준) |
| `nwoas_agx_broker.c` 660~665 | "armed" 줄의 surface 1920x1080 | 그대로(시작값 출력) |
| ABI | `REG_WIDTH/HEIGHT/STRIDE`, `DEST_ORIGIN/SIZE`(PRESENT 때만), 모드를 묻거나 정하는 레지스터 없음 | 2장 |

### (e) Windows 드라이버(`port-j274/gpu/driver-p15`, 읽기만)

| 자리 | 지금 | 4K에 바뀌어야 하는 것 |
|---|---|---|
| `render-admission/src/display.c` 14~49 | 모든 모드의 신호 = 1080p60 공백(280×45) + 148.5 MHz 고정 | 모드마다 HV가 주는 HTotal·VTotal·픽셀 클럭(4K60 = 4400×2250, 594 MHz) |
| 같은 파일 79~121 | 자식 장치 1개, `D3DKMDT_VOT_INTERNAL` | `D3DKMDT_VOT_HDMI` |
| 같은 파일 146~165 | `QueryDeviceDescriptor` → `STATUS_GRAPHICS_CHILD_DESCRIPTOR_NOT_SUPPORTED` (EDID 없음) | HV EDID를 128 B 블록으로 |
| 같은 파일 335~354, 611~683, 1061~1119 | 대상·원본·모니터 모드 = "원래 크기 + 그 안에 드는 후보" | SETTABLE 패널 모드 + 지금의 늘림 후보 |
| 같은 파일 838~1029 `CommitVidPn` | 패널은 늘 원래 크기 | 패널 모드가 다르면 CMD_SET_MODE |
| 같은 파일 167~189 | 하드웨어 커서 없음(DWM이 그림) | 바꿀 것 없음 |
| `shared/include/apple_agx_fixed_panel_modes.h` 25~32 | 후보 12개(3840×2160 포함) 중 원래 크기 안에 드는 것만 | 원래 크기가 4K가 되면 저절로 늘어남 |
| `shared/src/apple_agx_scanout.c` 10~21, `lifecycle.c` 452~454 | 원래 크기 = POST 화면 크기, 한 번만 | 등록 뒤·모드 바꾼 뒤 CURRENT_SIZE로 다시 |
| `shared/src/apple_agx_scanout.c` 236~238, `scanout_windows.c` 1355~1373 | ABI 1·2만, 2가 아니면 소프트 경로 | 그래서 ABI 번호는 2로 둠 |
| `scanout_windows.c` 719~731 | 소프트 경로는 POST 1920×1080만 | 그대로 |
| `scanout_windows.c` 5 | 출력 명령 기한 2000 ms | 모드 바꾸기 60 s, 해제 30 s 이상 |
| 그 밖에 원래 크기 매크로를 쓰는 곳 | `scanout_windows.c` 40곳, `render_visible_scanout.c` 33곳, `apple_agx_fixed_panel.c` 13곳 등 | 과제 문서 B |

### (f) 맥북 없이 켜기(s264I)

| 자리 | 내용 |
|---|---|
| `standalone-s264/build-s264i.sh` | s264I = s264H + g262U 패치(+기본 설정 두 줄). 이번에 고친 파일 가운데 s264 패치가 건드리는 것은 `display.c`·`hv_agx_scanout_broker.c`(g262U 부분)뿐 [사실: 모든 s264 패치의 `+++` 줄] |
| `standalone-s264/out-s264I/hv2-s264H-to-s264I.patch` 129 | `c->agx_cfg_flags = 0x2` (C가 AGX 설정을 꾸림) [사실] |
| 패치가 들어가는지 | `m1n1-standalone-s264/src`의 임시 사본에 g262U → g283A → g284A 패치를 차례로 대 보니 걸림 없이 들어감(11-27, 사본은 지움) [사실]. s264I 빌드는 하지 않음 |
| 켜려면 | `agx_cfg_flags`를 0x2 → 0xa(모드) 또는 0x2847000a(+71×40 cm). 6장 |

## 2. 설계 — ABI v3 (= ABI v2 + `CAP_DISPLAY_MODES`)

정본은 `m1n1-gpu-hv2-s284/src-g284A/src/hv_agx_scanout_broker.h`와 `nwoas_display_modes.h`입니다. 레지스터 표 전체는 `BATON-TASK-P55-display-modes.md`에 옮겨 두었습니다.

| 항목 | 정한 것 | 까닭 |
|---|---|---|
| 판 번호 | `REG_ABI_VERSION` 2 그대로, `EXT_VERSION`(+0xa8) = 3 | 2787이 1·2 말고는 거절(1장 (e)) |
| 켜는 법 | 실행기 깃발 0x8(`NWOAS_DISPLAY_MODES=1`). 그때만 능력 비트 10(0x37f → 0x77f), 창 0xa8 → 0xf8 | 끄면 능력·창·기록 줄이 g283A와 같음. g283A는 이 깃발을 모르는 비트로 거절 → 옛 하이퍼바이저에서 조용히 무시되지 않음 |
| 모드 표 | DCP 목록에서 같은 (크기, 재생률) 빼고 최대 32개, 큰 것부터. 항목마다 크기·재생률·표준 타이밍·플래그 | 목록에 중복이 많고(45 → 29) 재연결 때 바뀔 수 있어 번호가 아니라 (크기, 재생률)로 고름 |
| SETTABLE | ≥1920×1080, ≤4096×2304, 너비 16배수·높이 짝수, 59.90~60.01 Hz, 풀에 4장 | 시작 화면을 줄여 보이지 않음(DCP 줄이기는 시험 안 됨), 표시 반영 판정이 17 ms 고정(60 Hz 한 장) |
| 모드 바꾸기 | `CMD_SET_MODE`(5) + REQUEST_SIZE/REFRESH. 받는 조건·끝맺음은 `CMD_SET_POWER`와 같음 + 화면 켜짐 + 풀 등록됨 | g262U 고침(반영 판정이 남아 다음 명령을 막던 일)을 되풀이하지 않게 |
| 하는 일 | 이미 실기에서 돈 "화면 켜기 순서"를 원하는 모드만 바꿔 돌림 | 새 DCP 명령 모양 없음 |
| 바꾸는 동안 보이는 것 | 지금 표면이 새 패널보다 작거나 같으면 그것을 패널 전체로, 크면 시작 화면(1920×1080)을 패널 전체로 | 패널보다 큰 원본은 보내지 않음 |
| EDID | 만든 것(제조사 NWO, 이름 NWOAS DCP, 크기 = 실행기 값). 원래 모드 = 1920×1080@60 (`NWOAS_DISPLAY_NATIVE=largest`면 가장 큰 SETTABLE) | DCP 목록은 모니터 원래 해상도가 아님(FHD 모니터도 4K를 보고). 4K를 원래 모드로 하면 Windows가 묻지 않고 바꿈 |
| 알림 | `MODE_GENERATION` + `IRQ_MODE_CHANGED`(게스트가 켰을 때만) | 2787은 모르는 비트를 거름(`apple_agx_scanout.c` 415) |

### 안전 장치 (모두 1920×1080 쪽으로 되돌아감)

| 경우 | 하는 일 |
|---|---|
| DCP가 새 모드를 받지 않음 | 이전 모드로 같은 순서를 다시 돌림 → `MODE_FAILED` + RESTORED (IRQ_ERROR 없음) |
| 되돌리기도 실패 | RESTORE_FAILED + IRQ_ERROR, 이전 모드 값을 유지하고 1초 재연결 감시가 다시 시도 |
| 드라이버가 풀을 풂(RELEASE) | 1920×1080@60 + 시작 화면으로 되돌린 뒤 풂. 실패하면 시작 화면을 지금 패널 전체에 |
| 모니터 재연결 뒤 그 모드가 없음 | 1920×1080@60으로, 크면 시작 화면으로, `IRQ_MODE_CHANGED` |
| 화면 꺼진 채 RELEASE | 다음 켜기에서 1920×1080@60 |
| Windows 쪽 | "변경 내용 유지"를 안 누르면 15초 뒤 이전 모드(Windows 기능) |
| 실행기 | `NWOAS_DISPLAY_MODES` 없이 다시 켜면 g283A와 같음 — 화면을 못 봐도 되는 되돌리기 |

## 3. 바뀐 것 (`hv2-g283A-to-g284A.patch`, 바탕 g283A)

| 파일 | 내용 |
|---|---|
| `src/nwoas_display_modes.h` (새) | 모드 표 만들기, 표준 타이밍, SETTABLE, 원래 모드 고르기, 바꿀 때 보일 표면 고르기, EDID 만들기. 하드웨어 접근 없음 |
| `src/hv_agx_scanout_broker.h/.c` | 패널 크기 변수, 비트 10·레지스터 0xa8~0xf4·명령 5·결과 12·13, 표 동기화(세대 번호로, 틱마다 비교 두 번), EDID 읽기 창 |
| `src/hv_agx_scanout_service.h/.c` | SET_MODE: 소유 확인 → `mode_begin` → `mode_poll` |
| `src/display.c` | `nwmode`(원하는 모드, 표, 단계). 타이밍 단계에서 원하는 모드·되돌아가기·표면 맞추기, 모드 바꾸기·되돌리기, RELEASE 때 1920×1080. 끄면 모든 값이 시작값이라 g283A와 같은 길 |
| `src/display.h` | 새 함수 4개 |
| `src/nwoas_agx.h`, `src/nwoas_agx_broker.c` | 깃발 0x8·0x10·크기 비트 16~31(모드 깃발 없이 오면 거절), 켜면 비트 10·창 0xf8, 기록 `NWOAS-AGX: G284A display modes armed …`, 틱 끝에 표 동기화 |

실행기 쪽(실행하지 않음): `agx_hv2_module_s284.py`(= S283 모듈 + `NWOAS_DISPLAY_MODES`·`NWOAS_DISPLAY_SIZE_CM`·`NWOAS_DISPLAY_NATIVE`, 기본은 S283과 같은 바이트), `make_s284.py`가 만든 `agxdcp-s284-guest-test.sh`(S283 + g284A + 이 모듈), `run-s284.sh`(S283 래퍼 + 화면 줄·`modes armed` 판정, 끝 줄 `S284 DONE … modes=<0|1>`).

## 4. 빌드와 호스트 시험 [빌드만]

| 판 | 크기 (B) | sha256 | 경고 수 |
|---|---|---|---|
| g283A (새 폴더에서 재현) | 2,326,528 | `08e0b81abb2e7d8e914d7d892ec0cd6117217346a3de58d6383b49bf9e832fd7` (기록과 같음) | 44 |
| g284A | 2,342,912 | `0de2f18d947f9decf6aa4d007791598e8d0885902905eaa6b21d94acbe772d09` | 44 (바뀐 파일에서 0) |

- 재현: `A_WORK=<g283A 작업 폴더> bash build-g284a.sh <새 폴더>`(없으면 g283A부터 다시 빌드). 두 번(`m1n1-gpu-hv2-s284/g284A-1`, `-2`) 빌드해 같았습니다(`logs/build-g284A-1.txt`, `-2.txt`의 "g284A reproduced"). `logs/build-g284A-pre-review-superseded.txt`는 검토 전 판의 기록입니다(그 바이너리는 쓰지 않음).
- 바이너리: `out/m1n1-g284A-agx-hv2-modes.bin`(+ `.elf`), 지문 `out/SHA256SUMS`. 평소 경로에는 넣지 않았습니다.

| 시험 | 결과 | 보는 것 |
|---|---|---|
| `hosttest/test_display_modes.c` | 100/100 | 11-27 목록 45개 → 29개, SETTABLE 5개, 타이밍(4K60 4400×2250 594 MHz VIC 97, 1080p60 = 드라이버의 280×45, 1440p CVT-RB 241.5 MHz), 원래 모드 고르기 두 가지, 표면 맞추기 9가지, EDID 두 블록 체크섬·제조사·크기 mm·DTD·범위·이름·VDB·HDMI·HF-VSDB |
| `hosttest/test_broker_modes.c` | 68/68 | 비트 없으면 새 레지스터 거절, 켜면 0x77f·ABI 2·창 0xf8, 표·EDID 읽기, SET_MODE 성공(RECEIPT=APPLIED=LATCHED), 4K 원래 크기·1080 늘림 PRESENT, 잘못된 것 거절, 꺼짐·미반영·미등록 BUSY, RESTORED(IRQ_ERROR 없음)·RESTORE_FAILED(있음), 되돌아감 동기화, PENDING 중 PRESENT BUSY |
| `hosttest/test_scanout_diff.c` | 같음 | 같은 게스트 레지스터 순서(창 전체 읽기·쓰기, 등록, PRESENT 12가지, 끄기·켜기, 명령 5·6, 해제, 재등록, 실패)를 g283A와 g284A(깃발 끔)의 브로커+서비스에 → 기록 356줄 바이트까지 같음 |
| `hosttest/test_module_blob_s284.py` | 23/23 | 기본은 S283 모듈과 설정 바이트·기록 같음, 켜면 바이트 44(·46·47)만 다름, 잘못된 값 10가지 거절 |
| `gpupool-s283/hosttest/test_pool_size.c` | 44/44 | g283A 풀 크기 그대로 |
| `hv-latch-g262U/hosttest/test_latch.c` | 18/18 | g262U 고침 그대로 |
| `tools-hv2/hosttest`(S251 밖) | 31 PASS·0 FAIL (g283A와 같음) | S251 부분은 g262U 때부터 끝없이 돌아 15초에서 자름(`gpupool-s283/README.md` 4장) |
| 목적 파일 비교 | 141개 중 6개 다름 | 바꾼 4개(`display.o`, `hv_agx_scanout_broker.o`, `hv_agx_scanout_service.o`, `nwoas_agx_broker.o`) + 판 이름 한 바이트('3'→'4')만 다른 `main.o`·`usb_dwc3.o` |

- 호스트 시험이 증명하는 범위: 브로커·서비스의 동일성과 새 동작, 순수 함수. **`display.c`의 깃발 끈 동작이 g283A와 같다는 것은 코드 읽기로만 확인**했고(새 값이 모두 시작값, 새 갈래는 `nwmode.enabled`일 때만), 모드 바꾸기·되돌리기·해제 때 되돌리기의 `display.c` 부분은 호스트 시험이 없습니다.

## 5. 실기 절차서 (지휘 세션용 — 이 문서를 쓴 에이전트는 실행하지 않았습니다)

기록 주의 [사실: gpupool-s283/README.md 5장]: 설정 단계 줄(`config: G284A display modes requested …`)은 남는 기록에 잡히지 않습니다. 판정은 실행기 기록(`$LOG`)의 `HVLOG: NWOAS-AGX …`와 `.vuart`의 설치·화면 줄로 합니다.

1. **새 하이퍼바이저 + 옛 드라이버(2787)로 평소와 같은지**
   - 1-가 (기능 끔): `bash display-s284/run-s284.sh <지금 .out> <지금 .link>`
     - `.vuart`: `DCP scanout service armed: ABI v2 caps 0x37f … surface 1920x1080`, `G284A` 줄 **없음**, `NWOAS-DCP-S284` 줄 없음. 래퍼: `modes armed=0`, `S284 DONE … modes=0 pool=1 … el2_exc=0`.
     - Windows: 지금과 같은 해상도 8개, 화면 정상. 이것이 "끄면 g283A와 같다"의 실기 증거입니다.
   - 1-나 (기능 켬, 옛 드라이버): `NWOAS_DISPLAY_MODES=1 NWOAS_DISPLAY_SIZE_CM=<가로>x<세로> bash display-s284/run-s284.sh …` (32인치 16:9면 약 71x40)
     - `$LOG`: `HVLOG: NWOAS-AGX S284 display modes flags=0x… size_cm=…x… native=1080 ret=1`.
     - `.vuart`: `caps 0x77f`, `NWOAS-AGX: G284A display modes armed: CAP_DISPLAY_MODES, window 0xf8 …`, 넘겨받은 뒤 `NWOAS-DCP-S284 timing[0..44] … pad …` 45줄, `NWOAS-DCP-S284 mode table #1: 29 modes from 45 DCP entries, 5 settable`과 그 5줄(29·5는 호스트 시험 입력으로 셈한 기대값 [계산]. DCP의 재생률 낱말이 시험 입력과 다르면 개수가 달라질 수 있음). `broker REFUSED`·`set mode` 줄 없음.
     - Windows: 1-가와 같음(옛 드라이버는 새 비트를 쓰지 않음). pad 45줄은 다음 판단의 자료입니다 — 같은 모드가 두 번 나온 줄(예: 16·25번 4K60)의 pad가 다르면, 중복을 하나로 줄이는 지금 규칙(먼저 나온 것)이 맞는지 다시 봐야 합니다 [가설: 같음].
2. **새 드라이버(P55) 설치** — 과제 문서대로 만든 판을 지금까지의 드라이버 설치 방법으로(S269 머리말: 설치는 풀 끈 부팅). 하이퍼바이저는 1-나 설정.
3. **해상도 바꾸기** — 디스플레이 설정에서 3840×2160 → 2560×1440 → 1920×1080, 또는 `p55` 시험 프로그램 `--set`.
   - `.vuart`: `NWOAS-DCP-S284 set mode 3840x2160@60.00 requested (now 1920x1080@60.00)` → `display: timing mode: valid=1 3840x2160 60.00 Hz` → `NWOAS-DCP-S251 modeset 3840x2160 60.00 Hz bpp=32 …` → `NWOAS-DCP-S284 set mode 3840x2160@60.00 done in … us (#1)` → 첫 4K 출력 뒤 `NWOAS-DCP-S253 scanout source 3840x2160 stride 15360 -> panel 3840x2160 at 0,0`.
   - 판정은 위 기록 줄로. 콘치님 눈으로는 화면이 가득 차고 글자가 선명한지만(버튼을 눌러야 하는 모니터 화면 정보 확인은 요청하지 않음). "변경 내용 유지".
   - 실패 줄: `set mode … FAILED, restoring …` → `restored …`(정상적인 되돌림), `restoring … FAILED; the reconnect watch retries`(화면 꺼질 수 있음), `present FAILED`, `S284 … falling back to 1920x1080@60`.
4. **되돌리기**
   - 화면이 검게 남으면 아무것도 누르지 말고 15초 기다림(Windows가 이전 모드로).
   - 그래도 검으면 화면 없이: `bash display-s284/run-s284.sh <.out> <.link>`(기능 끔, W4 재시작 작업으로 다시 켬). 기능을 끄면 하이퍼바이저는 넘겨받을 때 1920×1080@60만 고르고 명령 5를 거절하므로 [사실: 코드, 호스트 시험 `test_scanout_diff.c`의 명령 5], Windows가 무엇을 기억하든 신호는 1920×1080입니다. 평소로는 `bash bt-s268/run-s269.sh <.out> <.link>`.
   - 하이퍼바이저가 멈추거나 프록시 장치가 사라지면 전원 버튼 → `bash bt-s268/run-s269.sh idle -` (콘치님 손).
5. **위험 [가설]**
   - DCP가 4K60 RGB 8비트를 받는지: 색 모드는 타이밍과 따로 고르고(지금과 같은 규칙: bpp ≤ 32, RGB), HDMI 594 MHz가 필요합니다. 받지 않으면 3장의 되돌림 줄이 나옵니다.
   - 캐시 정리: 출력 서비스는 표시마다 표면 전체에 `dc civac`를 합니다(`display.c` 1747). 4K는 1080p의 4배(31.6 MiB)이고 HV 틱 안에서 돕니다. 화면이 끊기거나 HV 감시견 경고가 나면 `NWOAS_AGX_DCP_NO_CLEAN=1`(실행기 모듈에 있는 선택)을 시험합니다.
   - 모드 바꾸기·해제가 최악 24~48 s 걸릴 수 있습니다(1장 (b)). 드라이버 기한이 짧으면 Windows가 실패로 봅니다(과제 문서 C-5·C-7).
   - 4K 표면 여러 장이 952 MiB 풀을 씁니다. DWM 기본 화면 3~4장이면 약 127 MiB [계산].

## 6. 맥북 없이 켜기(s264I)에 필요한 것 [구현 안 함]

1. 하이퍼바이저: s264I 트리에 g283A 패치와 이 패치를 대고 다시 빌드(1장 (f): 임시 사본에서 걸림 없음).
2. 설정: `s264_default_config()`의 `agx_cfg_flags`(지금 0x2)를 0xa(모드), 크기까지면 `0x2 | 0x8 | 가로cm << 16 | 세로cm << 24`(71×40 cm = 0x2847000a). ESP 파일은 `s264i_make_cfg.py`에 그 칸만 바꾸는 선택을 더합니다.
3. 시험: `s264i_offline_test.py`·`s264i_compare.py`의 기대 바이트(AGX 512 B의 바이트 44·46·47).

## 7. 확인 못 한 것

- 알려 둔 한계 [사실: 코드]: 재연결 처리 중 들어온 모드 바꾸기는 해 보지 않고 RESTORED로 끝남(드라이버가 한 번 다시 보내게 과제 문서에 적음). 화면이 꺼진 채 해제하면 지금 모드 값이 다음 켜기까지 이전 모드로 남음. 모니터 재연결과 그때의 1920×1080 되돌아감은 케이블 뽑기 시험을 하지 않으므로 실기 미검증으로 남습니다.

- 실행 중 1920×1080이 아닌 모드 설정, 4K 표면 화면 전환, HDMI 4K60 연결, 그때 걸리는 시간 (실기 전).
- 해석 안 된 8바이트(타이밍마다)의 뜻과, 같은 모드 두 줄이 정말 같은지.
- 이 모니터의 실제 이름·물리 크기·원래 해상도(iBoot 통로에 없음). EDID의 제조사 코드 "NWO"가 PNP ID로 다른 회사에 배정돼 있는지 확인하지 않았습니다.
- 만든 EDID를 Windows가 받아 배율을 권장하는지, 독립된 EDID 해석기로 검사하지 않았습니다(맥북에 프로그램을 설치하지 않음. 호스트 시험의 해석만).
- `display.c`의 모드 바꾸기·되돌리기·해제 되돌리기 부분은 호스트 시험이 없습니다(m1n1 헤더에 묶임).

## 8. 실기 결과 (2026-11-27 19:50~19:54, 지휘 세션, 콘치님 재석) [사실]

| 단계 | 결과 |
|---|---|
| 1-가 g284A 기능 끔, 드라이버 2793 | `DCP scanout service armed: ABI v2 caps 0x37f … surface 1920x1080`, G284A·S284 줄 없음, `modes armed=0`, `pool armed=1`, EL2 예외 0, `S284 DONE`. 기록 `runs/wrap-1a-*.txt` |
| 1-나 기능 켬(`NWOAS_DISPLAY_MODES=1 NWOAS_DISPLAY_SIZE_CM=71x40`), 드라이버 2793 | `G284A display modes armed: CAP_DISPLAY_MODES, window 0xf8, monitor size 710 x 400 mm …, EDID synthesized`, `caps 0x77f`, `modes armed=1`, EL2 예외 0, `S284 DONE`. `.vuart`에 `NWOAS-DCP-S284` 51줄: timing[0..44] 45줄 + `mode table #1: 29 modes from 45 DCP entries, 5 settable` + 5줄(3840x2160@60.00 594000 kHz flags=0x6111, 3840x2160@59.94, 2560x1440@59.95 241500 kHz, 1920x1080@60.00, 1920x1080@59.94). `broker REFUSED`·`set mode` 줄 없음. 기록 `runs/wrap-1b-*.txt`, `logs/agxmed1g-s249-20261127-195220.i0i5Uo.vuart` |

기대값(5장 1)과 일치합니다(29개·5개도 호스트 시험과 같음). pad: 대부분 0이고 24·28·32·36·37·39·43·44번만 0이 아닙니다. 4K60이 여러 번 나온 줄(9~16, 25~30, 42·43) 가운데 28·43번만 pad가 다릅니다 — 중복 줄이기 규칙을 다시 볼 자료입니다. **모니터가 3840x2160@60을 알려 온다는 것(DCP 목록)까지가 사실이고, 실제로 4K 신호가 나가는지는 드라이버 P55를 설치해 모드를 바꿔 봐야 압니다(2·3단계, 아직 안 함).** `run-s284.sh`도 DONE 뒤에 끝나지 않으므로 결과 파일의 DONE 줄로 판정할 것.
