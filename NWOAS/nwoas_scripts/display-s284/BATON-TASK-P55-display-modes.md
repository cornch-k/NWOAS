# baton 과제 P55 — 모니터가 알려 온 해상도(3840×2160 등)를 Windows 디스플레이 설정에 내고, 고르면 실제 출력이 그 모드로 바뀌게 (실기에서 4K로 바뀔 때까지)

이 문서가 과제 전문입니다. 작업 저장소는 `~/Desktop/DEV/NWOAS/port-j274/gpu/driver-p15`(원격 없음)입니다. 이 문서 자체는 `~/Desktop/DEV/NWOAS/nwoas_scripts/display-s284/`에 있습니다(하이퍼바이저 쪽 결과물과 같은 폴더).
먼저 그 저장소의 `BATON-TASK-P47-opengl-icd.md`의 "빌드 환경"과 "지킬 것"을 읽으십시오. **그 규칙이 이 과제에도 그대로 적용됩니다**(맥미니 건드리지 않기, 푸시·원격 금지, 기존 폴더·파일 삭제 금지, kill 금지, VM 빌드는 한 번에 하나·시간 제한, 빌드 성공을 동작 성공으로 적지 않기, AI 도구 이름 넣지 않기). 하이퍼바이저 소스(`m1n1-gpu-hv2-s284/`)와 `nwoas_scripts/display-s284/`는 **읽기만** 합니다. `PATCHES.md`의 최신 절들의 빌드 방법을 따르고, 판 번호는 마지막 판 + 1부터(차례마다 새 판), 패치 이름은 P55입니다. P53(판 2786·2787)과 P54(진행 중) 절을 읽고, P54가 바꾸는 파일(D3D12 UMD)과 겹치지 않게 하십시오.

## 실기에서 확인된 사실 (2026-11-27 부팅, 드라이버 30.0.2787.0, 하이퍼바이저 g262U)

원문: `nwoas_scripts/logs/agxmed1g-s249-20261127-091813.JLoVYa.vuart` 946~1007, 1318~1322줄(읽기만).

1. 모니터는 32인치 4K, HDMI 하나입니다(콘치님 말씀). DCP가 알려 온 타이밍 모드는 45개, 색 모드는 35개입니다. 이 목록은 "DCP가 보고한 값"이지 모니터 사양이 아닙니다(11-16에 FHD 휴대 모니터도 3840×2160을 보고함, `port-j274/gpu/hv/README-dcp-s251.md` 11.1).

| 크기 | DCP가 보고한 재생률 (Hz) |
|---|---|
| 3840×2160 | 60.00, 59.94, 50.00, 30.00, 29.97, 25.00, 24.00, 23.98 (같은 값이 두 번씩) |
| 2560×1440 | 59.95 |
| 1920×1080 | 60.00, 59.94, 50.00, 30.00, 29.97, 24.00, 23.98 |
| 그 밖 | 1600×900·1280×1024·1280×800·1280×720·1024×768·800×600·720×576·720×480·640×480 |

2. 하이퍼바이저는 DCP를 넘겨받을 때 1920×1080@60을 고릅니다(`display: NWOAS-DCP-S251 modeset 1920x1080 60.00 Hz bpp=32 … in 103252 us`). 화면 켜기마다 같은 설정을 다시 하며 102~117 ms, 모니터 재연결 때 319 ms 걸렸습니다.
3. 지금 Windows 해상도 목록은 1920×1080 이하 8개이고, 작은 것은 DCP가 1920×1080 패널에 늘려 보여 줍니다(`HANDOFF-2026-11-16-evening.md` 3.9). 드라이버는 모니터 정보를 Windows에 알리지 않습니다(`DxgkDdiQueryDeviceDescriptor` → `STATUS_GRAPHICS_CHILD_DESCRIPTOR_NOT_SUPPORTED`, 출력 종류 `D3DKMDT_VOT_INTERNAL`).

## 하이퍼바이저 쪽 — 이미 만들어 둠: m1n1-g284A [빌드만, 실기 전]

- 위치: `nwoas_scripts/display-s284/README.md`(설계·시험·실기 절차), 바이너리 `display-s284/out/m1n1-g284A-agx-hv2-modes.bin`, 패치 `display-s284/hv2-g283A-to-g284A.patch`, 실행기 사본 `display-s284/run-s284.sh`.
- **ABI 정의의 원본은 하이퍼바이저 헤더 하나입니다**: `m1n1-gpu-hv2-s284/src-g284A/src/hv_agx_scanout_broker.h`(레지스터·명령·결과), `…/nwoas_display_modes.h`(MODE_FLAGS 비트, 타이밍 표, EDID 만드는 법). 드라이버의 `shared/include/apple_agx_scanout.h`는 지금처럼 이 값을 옮겨 적습니다(지금 헤더 머리말 "ABI v1 mirrors m1n1 src/hv_agx_scanout_broker.h"와 같은 방식). 아래 표는 그 헤더를 요약한 것입니다.
- 이 기능은 실행기가 `NWOAS_DISPLAY_MODES=1`을 줄 때만 켜집니다. 끄면 g283A와 같습니다.

### ABI v3 (= ABI v2 + `CAP_DISPLAY_MODES`)

`REG_ABI_VERSION`은 **2 그대로**입니다. 2787 드라이버는 1·2가 아니면 화면 출력을 거절하고(`shared/src/apple_agx_scanout.c` 236~238), 2가 아니면 소프트 경로로 갑니다(`render-admission/src/scanout_windows.c` 1371). 새 기능은 능력 비트와 0xa8 뒤의 레지스터로 알립니다.

| 항목 | 값 |
|---|---|
| 능력 비트 | `CAP_DISPLAY_MODES = 1u << 10` (기능을 켜면 능력 0x37f → **0x77f**) |
| 창 크기 | 비트가 있으면 0xf8(+0x400 기준), 없으면 0xa8 그대로(0xa8 뒤는 거절) |
| 새 명령 | `CMD_SET_MODE = 5` |
| 새 결과 | `RESULT_MODE_UNAVAILABLE = 12`(표의 SETTABLE 항목이 아님, 종결), `RESULT_MODE_FAILED = 13`(DCP가 받지 않음, `MODE_RESULT` 참고) |
| 새 인터럽트 | `IRQ_MODE_CHANGED = 1u << 2` — 게스트가 켠 때만 올라감. 게스트의 `CMD_SET_MODE`가 아닌 이유로 표나 현재 모드가 바뀜(모니터 재연결 뒤 목록이 달라짐, 1920×1080으로 되돌아감) |

| 오프셋(+0x400) | 폭 | R/W | 이름 | 뜻 |
|---|---|---|---|---|
| 0xa8 | u32 | R | EXT_VERSION | 3 |
| 0xac | u32 | R | MODE_COUNT | 모드 표 항목 수(최대 32, DCP를 넘겨받기 전 0) |
| 0xb0 | u32 | RW | MODE_INDEX | 아래 MODE_* 가 보여 줄 항목(≥ COUNT면 모두 0) |
| 0xb4 | u32 | R | MODE_SIZE | Width \| Height << 16 |
| 0xb8 | u32 | R | MODE_REFRESH | DCP가 보고한 재생률, 16.16 Hz |
| 0xbc | u32 | R | MODE_FLAGS | bit0 SETTABLE, bit1 CURRENT, bit2 DEFAULT(1920×1080@60), bit3 PREFERRED(EDID의 원래 모드), bit4 CEA(VIC는 bit 8~15), bit5 GUESSED(표에 없는 타이밍이라 추정) |
| 0xc0 | u32 | R | MODE_TOTAL | HTotal \| VTotal << 16 (표준 타이밍 값, DCP의 실제 값이 아님) |
| 0xc4 | u32 | R | MODE_PIXEL_KHZ | 그 타이밍의 픽셀 클럭(kHz) |
| 0xc8 | u32 | R | CURRENT_SIZE | 지금 패널 모드 |
| 0xcc | u32 | R | CURRENT_REFRESH | 지금 재생률 16.16 |
| 0xd0 | u32 | RW | REQUEST_SIZE | CMD_SET_MODE 인자 |
| 0xd4 | u32 | RW | REQUEST_REFRESH | CMD_SET_MODE 인자 — MODE_REFRESH 값 그대로(59.94는 59.94의 그 값) |
| 0xd8 | u32 | R | MODE_GENERATION | 표나 현재 모드가 바뀔 때마다 +1 |
| 0xdc | u32 | R | MODE_RESULT | 마지막 CMD_SET_MODE의 자세한 결과(아래) |
| 0xe0 | u32 | R | EDID_SIZE | 0(표 없음) 또는 256 |
| 0xe4 | u32 | RW | EDID_OFFSET | 8의 배수, 256 미만(아니면 쓰기 거절) |
| 0xe8 | u64 | R | EDID_DATA | EDID_OFFSET부터 8바이트, 0번 바이트가 bit 0~7 |
| 0xf0 | u32 | R | PHYSICAL_SIZE | 가로 mm \| 세로 mm << 16 — **실행기가 준 값**(0 = 모름) |
| 0xf4 | u32 | R | DISPLAY_FLAGS | bit0 표 있음, bit1 EDID는 만든 것(늘 1), bit2 크기를 실행기가 줌 |

| MODE_RESULT | 이름 | 뜻 |
|---|---|---|
| 0 | NONE | 아직 없음 |
| 1 | SET | 요청한 모드가 지금 패널 모드 |
| 2 | UNCHANGED | 이미 그 모드였음(DCP 명령 없음) |
| 3 | NOT_IN_TABLE | 표에 없는 (크기, 재생률) |
| 4 | NOT_SETTABLE | 표에는 있지만 SETTABLE 아님 |
| 5 | RESTORED | DCP가 받지 않아 하이퍼바이저가 이전 모드로 되돌림(IRQ_ERROR 없음) |
| 6 | RESTORE_FAILED | 되돌리기도 실패. 화면이 꺼져 있을 수 있음, 하이퍼바이저의 1초 감시가 다시 시도. **이때만 IRQ_ERROR** |

- **SETTABLE 규칙**(하이퍼바이저가 정함): 너비 ≥ 1920·높이 ≥ 1080(시작 화면 표면을 줄여 보이지 않게), 너비 ≤ 4096·높이 ≤ 2304, 너비 16의 배수·높이 짝수, 재생률 59.90~60.01 Hz(표시 반영 판정이 60 Hz 한 장(17 ms) 기준이라), 그 크기 표면 4장이 952 MiB 표면 풀에 들어감. 11-27 목록이면 3840×2160@60·59.94, 2560×1440@59.95, 1920×1080@60·59.94의 5개가 됩니다 [계산: 호스트 시험 `display-s284/hosttest/test_display_modes.c`의 입력은 기록의 소수 두 자리 값을 16.16으로 바꾼 것이라, DCP의 실제 낱말에 따라 개수가 달라질 수 있음].
- **CMD_SET_MODE 받는 조건**: CMD_SET_POWER와 같음(READY 또는 ACTIVE, ACTIVE면 LATCHED == APPLIED) + 화면 켜짐(REG_POWER 1) + 풀 등록됨. 아니면 `BUSY`(종결 아님, 다시 보내면 됨). 받으면 상태 PENDING → 끝나면 RECEIPT = APPLIED = 그 순서 번호, ACTIVE였으면 LATCHED도 같은 값. PENDING 동안 PRESENT는 `BUSY`.
- **모드가 바뀐 뒤 화면 검사**: "원래 크기"는 지금 패널 모드입니다. 원래 크기 표면은 목적지가 패널 전체(DEST 0, CURRENT_SIZE)여야 하고, 작은 표면은 `CAP_SCALED_SOURCE` 규칙대로 패널 안에 늘려 보입니다. 패널보다 큰 표면은 거절(`INVALID_SURFACE`, 종결).
- **모드가 살아 있는 동안**: 풀 등록 동안입니다. `CMD_RELEASE`를 받으면 하이퍼바이저가 1920×1080@60으로 되돌린 뒤 시작 화면을 보이고 풀을 풉니다(그래서 RELEASE도 모드 설정 한 번만큼 오래 걸릴 수 있음). 화면 끄기·켜기, 모니터 재연결 때는 하이퍼바이저가 그 모드를 다시 설정하고, 재연결한 모니터 목록에 그 모드가 없으면 1920×1080@60으로 되돌린 뒤 IRQ_MODE_CHANGED를 올립니다.
- **알려 둔 한계** [사실: 코드]:
  - 하이퍼바이저가 모니터 재연결을 처리하는 동안 들어온 CMD_SET_MODE는 해 보지 않고 `MODE_FAILED` + RESTORED로 끝납니다. RESTORED인데 CURRENT_SIZE가 그대로면 1초 뒤 한 번 다시 보내십시오.
  - 화면이 꺼진 채 RELEASE하면 CURRENT_SIZE는 다음 켜기까지 이전 모드로 남고, 켤 때 1920×1080@60이 되며 IRQ_MODE_CHANGED가 올라갑니다.
- **걸리는 시간**: 1920×1080에서 실측 102~117 ms(위 사실 2). 그 밖의 모드는 재 본 적이 없습니다. **최악**(하이퍼바이저 코드의 시간 한도): HPD 10번 × (0.5 s + 0.1 s) + 켜기 5 s + 0.1 s + 모드 목록 0.5 s × 2 + 모드 설정 5 s + 0.5 s + 다시 5 s + 화면 전환 약 1.5 s ≈ **24 s**, 실패해서 되돌리면 그만큼 한 번 더 ≈ **48 s**. RELEASE의 되돌리기도 ≈ 24 s.
- **EDID**: iBoot DCP 통로에는 EDID·모니터 이름·물리 크기를 주는 호출이 없습니다(9개 호출: AsahiLinux/m1n1, Asahi Linux `ibootep.c`, LiberNT `dcp.c` 모두 같음). 그래서 하이퍼바이저가 SETTABLE 모드로 EDID 1.4 + CTA-861 확장(256 B)을 **만듭니다**: 제조사 "NWO", 제품 0x0284, 이름 "NWOAS DCP", 크기는 실행기 값, 원래 모드는 1920×1080@60(실행기 `NWOAS_DISPLAY_NATIVE=largest`면 가장 큰 모드), 4K60이 있으면 HDMI Forum VSDB(600 MHz). 모니터 실제 이름이 아닙니다.

### 섞여도 지금처럼 동작하는 규칙 (끝났다는 기준 5에서 실기로 확인)

| 하이퍼바이저 | 드라이버 | 해야 하는 동작 |
|---|---|---|
| g262U·g283A, 또는 g284A + 기능 끔 | 새 드라이버(P55) | 능력에 비트 10이 없음 → **2787과 똑같이** 1920×1080 + 늘림 8개. 0xa8 뒤를 읽지 않음 |
| g284A + 기능 켬 | 2787 | 2787은 모르는 능력 비트를 무시(`(caps & want) == want`), IRQ_STATUS를 `IRQ_MASK`로 거름 → 지금과 같음 [코드로 확인, 실기 전] |
| g284A + 기능 켬 | 새 드라이버 | 이 과제의 동작 |
| 소프트 출력 경로(`SoftActive`) | 새 드라이버 | 지금처럼 원래 크기 하나만(모드 기능 쓰지 않음) |

## 할 일

A. **ABI 옮겨 적기와 클라이언트** — `shared/include/apple_agx_scanout.h`에 위 값(비트·레지스터·명령·결과·MODE_RESULT·MODE_FLAGS·DISPLAY_FLAGS, `APPLE_AGX_SCANOUT_MMIO_SIZE_MODES 0xf8`)을 넣고, `shared/src/apple_agx_scanout.c`에 다음을 더합니다(기존 함수의 동작은 바꾸지 않음):
   - `AppleAgxScanoutReadModes(Client, Table*)`: 능력 비트가 없으면 0개. EXT_VERSION이 3이 아니면 0개. MODE_INDEX를 0..COUNT-1로 쓰며 SIZE·REFRESH·FLAGS·TOTAL·PIXEL_KHZ를 읽고, 끝에 MODE_GENERATION을 다시 읽어 처음과 다르면 처음부터 다시(최대 3번).
   - `AppleAgxScanoutReadEdid(Client, Buffer, Size)`: EDID_SIZE 바이트를 8바이트씩. 두 블록의 체크섬(합 0)을 확인하고 틀리면 실패로.
   - `AppleAgxScanoutSetMode(Client, Width, Height, Refresh, DeadlineMs, *Detail)`: REQUEST_SIZE·REQUEST_REFRESH 쓰고 CMD_SET_MODE, 영수증을 기다림(`AppleAgxScanoutWaitForReceipt`에 새 종류: 결과 OK면 APPLIED == 순서 번호, 상태는 명령 전 상태). 결과 12·13이면 MODE_RESULT를 `*Detail`로.
B. **원래 크기 = 지금 패널 모드** — `AppleAgxScanoutNative`(P28)는 지금 POST 화면(1920×1080)으로 한 번 정해집니다. 풀 등록 뒤 CURRENT_SIZE로, 그리고 SetMode가 끝날 때마다 새 크기로 다시 정합니다(`AppleAgxScanoutNativeAdopt`). 이 값을 쓰는 자리를 모두 확인합니다: `scanout_windows.c`(40곳, 특히 1560~1580 `FallbackLease` 크기 비교, 1093~1172 복사 경로, 1825~1834 `AdmissionScanoutCommit`), `render_visible_scanout.c`(33곳), `shared/src/apple_agx_fixed_panel.c`(13곳), `apple_agx_scanout.c`(13곳), `display.c`(4곳), `lifecycle.c` 546~548, `memory_runtime_windows.c` 865. 소프트 경로(`SoftActive`, `scanout_windows.c` 719~795)는 1920×1080 하나로 둡니다. UMD의 기본 화면·직접 뒤집기 검사(`apple_agx_fixed_panel_modes.h`를 같이 씀)가 4K 기본 화면을 받는지 확인합니다.
C. **Windows에 모니터와 모드 알리기** — `render-admission/src/display.c`:
   1. `AdmissionDdiQueryChildRelations`: 기능이 켜진 브로커면 출력 종류를 `D3DKMDT_VOT_HDMI`로(지금 `D3DKMDT_VOT_INTERNAL`은 노트북 패널 흉내). 기능이 없으면 지금 그대로.
   2. `AdmissionDdiQueryDeviceDescriptor`: EDID가 있으면 `DescriptorOffset`·`DescriptorLength`(128바이트 블록 단위)대로 복사해 `STATUS_SUCCESS`, 범위 밖이면 `STATUS_MONITOR_NO_MORE_DESCRIPTOR_DATA`. 없으면 지금 그대로.
   3. 신호 정보(`AdmissionFillSignalInfo`): 패널 모드는 그 항목의 값으로 — `TotalSize` = MODE_TOTAL, `PixelRate` = MODE_PIXEL_KHZ × 1000, `HSyncFreq` = PixelRate / HTotal, `VSyncFreq` = PixelRate / (HTotal × VTotal)(분자·분모 그대로 두어 59.94가 1000/1001로 정확히 나오게). 3840×2160@60 = 4400×2250, 594,000,000 Hz. 지금의 1080p60 고정 타이밍(280×45 공백, 148.5 MHz)은 기능이 없을 때와 1920×1080@60 항목에서 그대로 나와야 합니다(같은 값, 호스트 시험으로 확인).
   4. 대상 모드 집합(`EnumVidPnCofuncModality`, `IsSupportedVidPn`, `RecommendMonitorModes`): SETTABLE 패널 모드 전부(PREFERRED 항목이 `D3DKMDT_MP_PREFERRED`) + 지금의 늘림 크기들(rc110, 1920×1080 아래 후보들)은 1920×1080@60 패널 위의 모드로 지금 그대로. 원본 모드 집합: 고른 대상이 패널 모드면 그 크기(그대로) 또는 그보다 작은 후보(늘림, `CAP_SCALED_SOURCE`). 
   5. `AdmissionDdiCommitVidPn`: 고정된 대상의 패널 모드가 지금과 다르면 — (1) 화면 출력을 감춤(`AppleAgxFixedPanelSetVisible(FALSE)`, 이 사이 들어온 주소는 지금처럼 미뤄 둠) (2) `AppleAgxScanoutSetMode`, 기한 **60 s 이상**(위 최악 48 s), PASSIVE에서 1 ms씩 쉬며 (3) 성공: 원래 크기 다시 정하고 `AppleAgxFixedPanelCommitMode`, 다시 보임 (4) `MODE_FAILED` + RESTORED: 이전 모드가 그대로이므로 이전 상태로 되돌리고 `STATUS_GRAPHICS_VIDPN_MODALITY_NOT_SUPPORTED`(Windows가 이전 설정으로 돌아감) (5) RESTORE_FAILED: 실패를 돌려주되 화면 출력을 영구 고장으로 표시하지 않음.
   6. 인터럽트(`AdmissionScanoutProcessInterrupt`, `AppleAgxScanoutConsumeInterrupt`): 기능이 있으면 IRQ_ENABLE에 `IRQ_MODE_CHANGED`를 더하고, 그 비트를 받으면(DPC) 작업 항목으로 PASSIVE에서 표·EDID를 다시 읽고 `DxgkCbIndicateChildStatus`(연결 끊김 → 연결)로 Windows가 모니터를 다시 읽게 합니다. `IRQ_ERROR`가 왔을 때 MODE_RESULT가 RESTORE_FAILED면 영구 고장으로 두지 않고 MODE_GENERATION이 바뀌길 기다립니다(지금 2787은 IRQ_ERROR면 영구 고장 — `hv-latch-g262U/README.md` 1장 한계).
   7. 멈춤·내리기(`AppleAgxFixedPanelStop` → RELEASE): 패널이 1920×1080@60이 아니면 기한을 30 s 이상으로(하이퍼바이저가 되돌리는 모드 설정을 함).
   8. 커서: 지금처럼 하드웨어 커서 없음(`SetPointerShape` → `STATUS_NOT_SUPPORTED`, DWM이 그림). 바꾸지 않습니다.
D. **시험** — 
   1. 호스트 시험(`shared/tests/` 새 파일): 드라이버 클라이언트를 **하이퍼바이저 브로커·서비스 C 소스 그대로**(`m1n1-gpu-hv2-s284/src-g284A/src/hv_agx_scanout_broker.c`·`hv_agx_scanout_service.c`, 가짜 플랫폼은 `display-s284/hosttest/fake_platform.h`·`test_broker_modes.c`를 본뜸)에 붙여: 표 읽기, EDID 읽기·체크섬, SetMode 성공·RESTORED·RESTORE_FAILED·BUSY, 모드 바뀐 뒤 4K 원래 크기 PRESENT와 1080 늘림 PRESENT, 능력 비트 없는 브로커(g283A 소스)에서 2787과 같은 레지스터 순서(`tools-hv2/hosttest`의 방식), 1920×1080@60 신호 정보가 지금 값과 같음.
   2. Windows 시험 프로그램(ARM64 exe, 새 폴더 `nwoas-tests/p55-display-modes/`): `EnumDisplaySettingsEx`로 목록, `QueryDisplayConfig` + `DisplayConfigGetDeviceInfo(GET_TARGET_NAME)`로 모니터 이름·출력 종류, 레지스트리의 EDID(`HKLM\SYSTEM\CurrentControlSet\Enum\DISPLAY\*\Device Parameters\EDID`) 첫 블록, `GetDpiForMonitor`, 그리고 `--set WxH@Hz`(먼저 `CDS_TEST`, 그다음 실제, 10초 뒤 원래로), `--power-cycle`(`SC_MONITORPOWER` 2로 끄고 10초 뒤 -1로 켬, 손 쓰지 않는 끄기·켜기 시험). 줄 형식 `NWDISP <항목> … result=PASS|FAIL`. VM에서는 화면 출력 경로가 없으니 실행되어 목록을 찍는 것까지만 확인합니다.
E. **패키지·기록** — 차례마다 새 판, `PATCHES.md` P55 절, `P55-driver.diff`, `P55-HW-REQUEST.md`(지휘 세션이 할 순서: `display-s284/README.md` 5장의 2~4단계, 볼 줄: 하이퍼바이저 `.vuart`의 `NWOAS-DCP-S284`·`NWOAS-DCP-S251 modeset`·`NWOAS-DCP-S253 scanout source` 줄과 위 시험 프로그램 출력).

## 끝났다는 기준 (실기 결과로 판정)

**이 과제는 빌드만으로 끝나지 않습니다.** 아래가 `P55-HW-RESULTS.md`(지휘 세션이 실기에서 적는 파일)에 기록돼 있어야 끝입니다. 그 파일이 없거나 아래를 채우지 못했으면 끝나지 않은 것이며, 검토자는 그 경우 "지금 판을 빌드까지 마치고 실기 요청서를 갱신한 뒤 차례를 넘기라"거나 "실기 결과에 따라 다음 고침을 하라"는 지시를 내야 합니다.

1. g284A + `NWOAS_DISPLAY_MODES=1 NWOAS_DISPLAY_SIZE_CM=<콘치님 모니터 값>` + 새 판으로 Windows가 켜지고, 디스플레이 설정의 해상도 목록에 3840×2160, 2560×1440, 1920×1080이 있음(시험 프로그램 출력과 화면).
2. 3840×2160@60을 고르면 하이퍼바이저 기록에 `NWOAS-DCP-S284 set mode 3840x2160@60.00 … done`, `NWOAS-DCP-S251 modeset 3840x2160 60.00 Hz`, `NWOAS-DCP-S253 scanout source 3840x2160 stride 15360 -> panel 3840x2160 at 0,0`이 있고(판정은 이 줄로), 콘치님 눈으로 화면이 가득 차고 글자가 1080일 때보다 선명함을 확인(버튼을 눌러야 하는 모니터 화면 정보 확인은 하지 않음 — 해 주시면 덧붙여 적음), "변경 내용 유지" 뒤 10분 동안 `present FAILED` 0줄, 블루스크린 없음.
3. 2560×1440, 1920×1080으로 바꾸기와 되돌리기가 됨. "변경 내용 유지"를 누르지 않으면 Windows가 15초 뒤 이전 모드로 돌아가고 하이퍼바이저 기록에 그 모드 설정 줄이 있음.
4. Windows가 모니터 이름 "NWOAS DCP"와 실행기에 준 크기를 보고, 배율 권장값이 나옴(값을 기록. 실행기에 크기를 주지 않았을 때와 비교).
5. 섞임 규칙: 같은 새 판을 `NWOAS_DISPLAY_MODES=0`(g284A)과 g283A에서 켜면 지금처럼 1920×1080 + 늘림 8개로 동작. 2787을 g284A + `NWOAS_DISPLAY_MODES=1`에서 켜면 지금과 같음(`display-s284/README.md` 5장 1단계, 지휘 세션 몫이지만 결과를 이 파일에 옮겨 적음).
6. 4K 상태에서 화면 끄기·켜기(시험 프로그램이 `SC_MONITORPOWER`로 끄고 10초 뒤 켬, 손 쓰지 않음) 뒤 하이퍼바이저 기록에 `display power on done`과 `modeset 3840x2160 60.00 Hz`가 있고 화면이 4K로 돌아옴. 모니터 케이블 뽑기 시험은 하지 않습니다 — 재연결과 그때의 1920×1080 되돌아감은 실기 미검증으로 `P55-HW-RESULTS.md`에 적습니다.
7. D3D 기본 시험(arm64·x64 45/45) 유지, `nwgl_probe --isolate` 전부 PASS, 저장소: `PATCHES.md` P55 절(근거는 파일:줄), `P55-driver.diff`, 작업 트리 깨끗.

막히면: 막힌 지점의 오류 원문과 시도한 것을 `P55-NOTES.md`에 적고 차례를 넘기십시오. 하이퍼바이저 쪽 고침이 필요하면(ABI가 모자람, 하이퍼바이저 기록이 이상함) 그 근거를 적어 지휘 세션에 넘기십시오 — 하이퍼바이저 소스는 이 과제에서 고치지 않습니다.
