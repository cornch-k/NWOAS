# P51 실기 요청서 (판 2785) — 지휘 세션이 맥미니에서 돌릴 시험

결론: **2785를 설치하고 `nwgl_probe.exe --isolate`를 강제 환경 변수 없이 한 번(P1), 2784 동작으로 되돌리는 스위치를 켜고 한 번(P2), Blender 4.5.9 무거운 장면(B16과 같은 순서)을 한 번(B19), 기본 장면(B15와 같은 순서)을 한 번(B20) 돌려 주십시오.** P1의 판정 줄이 모두 나오면 ① 층 여러 개 프레임버퍼에 그리기(`gl_Layer`), ② 2만 개 버퍼 뒤의 그리기, ③ 색 버퍼 0이 빈 프레임버퍼 그리기(B15의 `reject-batch 6 0x10`)가 실기에서 풀린 것입니다. 지금까지는 [빌드만, 실기 전]입니다.

**먼저 알려 드릴 것(코드로 확인):** Blender 4.5 EEVEE의 그림자는 OpenGL에서 `gl_Layer`를 쓰지 않습니다. `eevee_shadow.cc` 24·582줄이 `ShadowTechnique::ATOMIC_RASTER`로 고정하고(TILE_COPY는 `#if 0`), 그 방식은 첨부 없는 프레임버퍼(`render_fb_.ensure(fb_size)`, 8192x8192)에 그리면서 정점 셰이더가 `gl_ViewportIndex`만 쓰고(`eevee_material_info.hh` 273 `BUILTINS(VIEWPORT_INDEX)`, `eevee_surf_lib.glsl` 133~144), 조각 셰이더가 `imageAtomicMin`으로 R32UI 2D 배열 아틀라스에 씁니다. 그리고 B16 추적의 `reject-wgl-resource hr=0x8007000e 00000d07 00000400`을 값으로 풀면 "R32UI 2D 배열, 너비 1024" 텍스처의 할당 실패이고(`0x0d07` = 대상 7 `PIPE_TEXTURE_2D_ARRAY` | 형식 13 `PIPE_FORMAT_R32_UINT`, 너비 0x400), 이것은 그 아틀라스의 매개변수(`shadow_page_size_ 256 × SHADOW_PAGE_PER_ROW 4` = 1024)와 맞습니다 [추정: 매개변수 일치, 층 수는 잘린 값]. 기본 그림자 풀 512 MB면 1024x1024x128층 = 512 MiB이고, 만들기가 실패하면 Blender는 1x1x1 아틀라스로 바꿉니다(`eevee_shadow.cc` 626~630, "Could not allocate shadow atlas"). 그래서 B16 그림의 "태양 직사광·그림자 없음"은 층 그리기가 아니라 **이 512 MiB 할당 실패**일 가능성이 높습니다 [가설: B16 추적 원문의 나머지 값과 아래 `shadowatlas`의 `alloc` 줄이 가릅니다]. 할당이 왜 거절됐는지는 이번 작업으로 확정하지 못했습니다(아래 5장의 원문 요청).

결과는 `P51-HW-RESULTS.md`에 원문 그대로(줄 자르지 않고) 적어 주십시오.

## 0. 준비

- 패키지: `vm-share/media/nwoas/out/j274-full-20261127-0731-p51/package/` (8개 파일, DriverVer 30.0.2785.0). 설치 방법은 2784와 같습니다. 같은 판 번호의 앞선 시도 `j274-full-20261127-0659-p51`, `j274-full-20261127-0708-p51`, `j274-full-20261127-0717-p51`은 쓰지 마십시오(시험 프로그램과 ICD가 조금 다름, `PATCHES.md` P51 빌드 기록).
- 시험 프로그램: 같은 결과물 폴더 맨 위의 `nwgl_probe.exe` (ARM64, P51판: 시험 14개, 소스 `source/nwgl_probe/`). 예: `C:\NWOAS\apps\p51\nwgl_probe.exe`.
- 모든 실행은 로그인한 사용자 세션에서 합니다(P47~P50과 같음).
- 추적: `APPLE_AGX_UMD_REFUSALS_ONLY=1`, `APPLE_AGX_UMD_TRACE_FILE=<파일>`. 돌리기 전에 같은 이름의 옛 추적 파일을 지워 주십시오(자식 프로세스들이 이어 씀).
- `MESA_GL_VERSION_OVERRIDE`, `MESA_GLSL_VERSION_OVERRIDE`, `APPLE_AGX_ICD_*`가 환경에 없어야 합니다.

## 1. 설치 확인

| 볼 것 | 통과 |
|---|---|
| 드라이버 판 | `30.0.2785.0` |
| 설치된 `AppleAgxOpenGL64.dll`의 sha256 | `PATCHES.md` P51 절 표의 값 |
| D3D 쪽 | 2784 때와 같은 확인(바탕화면, Edge). KMD 소스는 바뀌지 않았습니다 |

## 2. 시험 P1 — 기본 실행

```
set APPLE_AGX_UMD_REFUSALS_ONLY=1
set APPLE_AGX_UMD_TRACE_FILE=C:\NWOAS\apps\p51\p1-trace.log
C:\NWOAS\apps\p51\nwgl_probe.exe --isolate --timeout 300 > C:\NWOAS\apps\p51\p1.txt 2>&1
```

| 시험 | 통과 줄 | 실패하면 볼 줄 |
|---|---|---|
| info, cubemap, readback, blenderinit, shared, xfb, msaa, compute | 2783 실기(P50-HW-RESULTS)와 같은 `result=PASS` | 그 시험의 줄 전부 |
| recover | `after-*` 줄 모두 `ok=1`, `result=PASS`. 층 그리기 단계는 이제 그려지므로 `step=layered-draw ... faces_ok=6/6`이고 `provoked=`는 1 또는 2(2783은 2: 4 GiB 텍스처 `0x505` + 층 그리기 거절; 3.5 GiB 버퍼는 그때 풀에 자리가 있으면 성공) | `after-*`가 `ok=0`인 줄 |
| buffers | `live wanted=20000 made=20000 ...`, **`after alloc=0x0 draw=0x0 centre=0,255,0,255 ok=1`**, `result=PASS` | `after ... ok=0`이면 추적의 `reject-batch hr=0x80004005 00000003 ...` 줄 원문(넷째 값 `00000100`이면 아직 UMD 제출 전 검사, 셋째 값은 `agx_win32_gpuva.c`의 줄) |
| layered | `clear ... faces_ok=6/6`, 아래 여덟 줄 모두 `ok=1`, `step=after-layered ... ok=1`, `NWGL layered cases=8 skipped=0 failed_checks=0 ... result=PASS` | `ok=0`인 줄의 `faces=` 원문, 추적의 `reject-wgl-layered-draw`(일곱째 값 = 되풀이 못 한 까닭, 아래 표), `measure-wgl-layered-draw` |
| shadowatlas | `case=atomic fb=1024 ... ok=1`, `case=atomic fb=8192 ... ok=1`, `case=atomic fb=16384 ...`(판정 안 함, 값만), `case=empty-layered ... ok=1`, `case=alloc size=1024x1024x32/64/128 ... ok=1`, `case=alloc-pressure held_mib=...`와 `case=alloc-slots held_buffers=...` 각각 그 다음 `alloc ...x128` 줄(판정 안 함, 값을 적어 주십시오), `result=PASS` | `ok=0`인 줄 원문. `atomic`의 `vN=in/out/zN`: in = 덮인 모서리 값(100·200·300·400이어야 함), out = 안 덮인 모서리(`ffffffff`), z = 0으로 바뀐 텍셀 수(층 범위 밖 쓰기가 새면 0보다 큼). 추적의 `reject-private-escape`(셋째·넷째 값 = 렌더 너비·높이), `reject-screen-create`, `reject-wgl-resource` |
| layercopy | `case=blit-array`, `blit-layered`(층째 붙인 두 프레임버퍼: `layers=0.255.0/0.0.0/0.0.0`, GL은 층 0만), `blit-cube`, `copyimage-cube`, `copyimage-array`, `mipmap-cube`, `mipmap-array` 모두 `ok=1`, `result=PASS` | `ok=0` 줄의 `layers=` 원문 |
| drawbuf0none | `case=both-attached ... attachment1=0.255.0 attachment0=0.0.255 ... ok=1`, `case=only-attachment1 ... attachment1=0.255.0 ... ok=1`, `result=PASS` | 그 줄 원문과 추적의 `reject-batch hr=0x80004005 00000006 00000010 ...` |
| 끝 | `NWGL summary isolate=1 info=PASS buffers=PASS cubemap=PASS readback=PASS layered=PASS recover=PASS blenderinit=PASS shared=PASS xfb=PASS msaa=PASS compute=PASS shadowatlas=PASS layercopy=PASS drawbuf0none=PASS passed=14 failed=0` | `exit=`가 0x0이 아닌 시험 |

`layered`의 여덟 경우:

| 줄 | 하는 일 | 통과 |
|---|---|---|
| `case=vs-layer` | 큐브맵 6면, 정점 셰이더가 `gl_Layer = gl_InstanceID`, 층마다 다른 색 | `faces_ok=6/6 faces=0.255.0/0.0.255/255.255.0/0.255.255/255.0.255/255.255.255` (2783: 0/6) |
| `case=gs-layer` | 지오메트리 셰이더가 층마다 한 번씩 내보냄 | 위와 같은 6색 |
| `case=fs-layer` | 정점 셰이더가 층을 쓰고 조각 셰이더가 `gl_Layer`로 색을 고름 | 위와 같은 6색 |
| `case=no-layer` | `gl_Layer` 없는 보통 그리기 | `faces=0.255.0/0.0.0/0.0.0/0.0.0/0.0.0/0.0.0` (층 0만, GL 규칙) |
| `case=array-layer` | 2D 배열 4층, vs-layer와 같은 셰이더 | `faces=0.255.0/0.0.255/255.255.0/0.255.255` |
| `case=viewport` | 층 없이 뷰포트 둘, `gl_ViewportIndex = gl_InstanceID` | `left=0.255.0 right=0.0.255` |
| `case=scissor-clear` | 층 큐브에 가위 영역(4x4) `glClear` — Mesa가 인스턴스 사각형으로 그림(P50이 남긴 경우) | `inside_ok=6/6 outside_ok=6/6` |
| `case=shared-context` | vs-layer 프로그램을 공유하는 둘째 컨텍스트에서 링크하고 먼저 그린 뒤, 메인 컨텍스트에서 그림(Blender처럼 다른 컨텍스트가 만든 셰이더) | vs-layer와 같은 6색 |

**층 변형 코드는 VM에서 컴파일만 됐고 실행된 적이 없습니다.** `layered`나 `shadowatlas`가 예외(`exit=`가 0x0·0x1이 아님)나 감시 타이머(`0x3`)로 끝나면, 같은 시험을 `set APPLE_AGX_ICD_LAYERED=0`으로 한 번 더 돌려 그 줄을 함께 적어 주십시오(되풀이를 끈 2784 길과 가름).

추적에서 볼 줄:

| 줄 | 뜻 | 통과 |
|---|---|---|
| `measure-wgl-p51 hr=0x00000000 00000001 00000001` | 색 버퍼 0 빈 그리기 허용 켬, 층 되풀이 켬 | 프로세스마다 이 값 |
| `measure-wgl-layered-draw {층 수, 단계 \| 쓰는 셰이더<<4 \| 읽는 셰이더<<5, 되풀이 횟수, mode \| instances<<8, draws, 색 버퍼 수 \| 깊이<<8}` | 층 여러 개 프레임버퍼 그리기를 층마다 나눠 그림(처음 16번) | `layered`·`shadowatlas`(empty-layered)에서 나옴 |
| `reject-wgl-layered-draw {..., 까닭}` | 나누지 못하고 2784처럼 보냄. 까닭: 0 스위치 꺼짐, 1 변환 피드백 묶임, 2 층 2048개 넘음, 3 층 쓰는 셰이더를 바꾸지 못함, 4 층 읽는 조각 셰이더를 바꾸지 못함 | P1에서 없어야 함 |
| `reject-private-escape ... 00000006 ...`(여섯째 값 = 층 수) | 층 여러 개 렌더를 KMD가 거절 | P1에서 없어야 함 |
| `reject-batch hr=0x80004005 00000006 00000010 ...` | 색 버퍼 0이 빈 그리기를 버림 | P1에서 없어야 함 |
| `reject-batch hr=0x80004005 00000003 00000494 00000146 00000100` | 2만 개 뒤 제출 거절(2783) | 없어야 함 |

## 3. 시험 P2 — 2784 동작으로 되돌리는 스위치

```
set APPLE_AGX_ICD_LAYERED=0
set APPLE_AGX_ICD_SPARSE_COLOR=0
set APPLE_AGX_UMD_TRACE_FILE=C:\NWOAS\apps\p51\p2-trace.log
C:\NWOAS\apps\p51\nwgl_probe.exe --isolate --timeout 300 layered drawbuf0none shadowatlas > C:\NWOAS\apps\p51\p2.txt 2>&1
```

예상: `layered`에서 viewport와 clear 줄만 `ok=1`이고 vs-layer·gs-layer·fs-layer·no-layer·array-layer·scissor-clear·shared-context는 `ok=0`(층 프레임버퍼의 그리기가 모두 층 렌더가 되어 2783처럼 거절됨; no-layer도 층 6개 렌더라 층 0도 그려지지 않음), 추적에 `reject-wgl-layered-draw ... 00000000`(일곱째 값 = 까닭 0)과 `reject-private-escape ... 0000000N ...`; `shadowatlas`의 empty-layered `ok=0`(atomic·alloc은 스위치와 상관없음); `drawbuf0none`이 FAIL이고 추적에 `reject-batch ... 00000006 00000010`; `measure-wgl-p51 ... 00000000 00000000`. `buffers`의 고침은 스위치가 없습니다(UMD의 제출 전 검사, `PATCHES.md` P51 B 표의 둘째 줄).

## 4. Blender

B19 — 무거운 장면(B16과 같은 `src/bl_heavy.py`, 같은 순서, 강제 설정 없음). 지휘 세션이 `r-eevee` 그림을 `r-cycles` 그림과 눈으로 비교해 **태양 그림자(물체마다 길게 드리운 그림자)와 직사광이 생겼는지** 적어 주십시오. 추적에서:

| 볼 줄 | 뜻 |
|---|---|
| `reject-wgl-resource hr=0x8007000e 00000d07 00000400 ...`(줄 전체, 9개 값) | 아틀라스 할당 실패가 아직 있음. 셋째 값 = 높이 \| 깊이<<16, 넷째 = 층 수 \| 밉<<16 \| 표본<<24, 일곱째 = 백엔드 상태, 여덟째 = 살아 있는 BO 수 |
| 그 바로 앞의 `reject-screen-create ...`(줄 전체, 7개 값) | 첫 값 살아 있는 칸, 둘째 클래스, 셋째·넷째 바이트(하위·상위), **다섯째 `LastScreenError`(왜 거절됐는지)**, 여섯째 장치 상태, 일곱째 플래그 |
| `reject-batch hr=0x80004005 00000005 ...`(줄 전체) | 같은 할당의 winsys 쪽 기록: 결과 코드 5 = 화면 버퍼 만들기 콜백 거절(`agx_win32_native_device.h`), 셋째 값 = 4 KiB 페이지 수 |
| `reject-wgl-layered-draw`, `measure-wgl-layered-draw` | Blender가 층 그리기를 쓰는지(EEVEE OpenGL 그림자는 쓰지 않음 — 위 결론) |

아틀라스 할당이 여전히 실패하면, 같은 장면을 그림자 풀 256 MB로 한 번 더(`scene.eevee.shadow_pool_size = '256'`) 렌더해 그림자가 생기는지 봐 주십시오. 생기면 원인은 층 그리기가 아니라 512 MiB 할당이라는 것이 실기로 확정됩니다.

B20 — 기본 장면(B15와 같은 순서). 추적에 `reject-batch hr=0x80004005 00000006 00000010`이 없어야 합니다(색 버퍼 0이 빈 그리기, `PATCHES.md` P51 B 표의 첫 줄).

## 5. 원문 요청 (이번 작업에서 가르지 못한 것)

지휘 세션의 요약 줄은 값이 잘려 있어, 아래 줄의 **전체 값**이 필요합니다.

| 줄 | 어디서 | 왜 |
|---|---|---|
| B16 `reject-screen-create hr=0x80004005 00000fc5 00000001 …`와 `… 00000fef 00000001 …` | 맥미니 `b16-trace.log` | 다섯째 값 `LastScreenError`와 바이트 수: 512 MiB 아틀라스가 크기 한도에서 막혔는지, 풀(메모리)이 모자랐는지 |
| B16 `reject-batch hr=0x80004005 00000005 00000005 …`, `reject-wgl-resource …`(9개 값) | 같은 파일 | 위와 같은 할당의 크기·백엔드 상태 |
| B18 `reject-private-escape hr=0xd000009a 00000001 d000009a …`(첫 줄 하나면 충분) | `C:\NWOAS\apps\p50\b18-trace.log` | 셋째·넷째 값(렌더 너비·높이), 다섯째(타일), 여섯째(층), 일곱째(표본): KMD가 장면 저장소를 만들지 못한(STATUS_INSUFFICIENT_RESOURCES) 렌더의 크기. `shadowatlas`의 fb=8192/16384 줄과 맞춰 봅니다 |
| B15/B18 `reject-batch hr=0x80004005 00000006 00000010 …`(셋째·넷째 값) | `b15`/`b18` 추적 | 색 버퍼 수 \| 깊이<<8, 정점 수 — `PATCHES.md` P51 B 표 첫 줄의 고침이 맞는 경우인지 |
