# P50 실기 요청서 (판 2783) — 지휘 세션이 맥미니에서 돌릴 시험

결론: **2783을 설치하고 `nwgl_probe.exe --isolate`를 강제 환경 변수 없이 한 번(P1), 비교용 스위치를 켜고 두 번(P2), 그리고 Blender 4.5.9를 강제 설정 없이 한 번(B14) 돌려 주십시오.** 아래 "통과 줄"이 모두 나오면 P50이 겨냥한 세 가지가 실기에서 풀린 것입니다: ① 층 여러 개를 붙인 프레임버퍼 지우기가 KMD에 거절되던 것(`reject-private-escape ... 00002020 00000006 00000001`, Blender 시작 검사와 같은 것), ② 한 번의 거절로 백엔드가 영구히 막히던 것, ③ 살아 있는 할당 4096개 한도. 지금까지는 [빌드만, 실기 전]입니다.

결과는 `P50-HW-RESULTS.md`에 원문 그대로(줄 자르지 않고) 적어 주십시오. 각 시험의 마지막 `result=` 줄, `NWGL isolate test=... exit=...` 줄, `NWGL summary` 줄, 그리고 아래 표의 "볼 줄"이 필요합니다.

## 0. 준비

- 패키지: `vm-share/media/nwoas/out/j274-full-20261127-0444-p50/package/` (8개 파일, DriverVer 30.0.2783.0). 설치 방법은 2782와 같습니다. 같은 판 번호의 앞선 시도 `j274-full-20261127-0427-p50`은 쓰지 마십시오(시험 프로그램과 ICD가 조금 다름, `PATCHES.md` P50 빌드 기록).
- 시험 프로그램: 같은 결과물 폴더 맨 위의 `nwgl_probe.exe` (ARM64, 소스는 `source/nwgl_probe/`, P50판: 시험 11개). 예: `C:\NWOAS\apps\p50\nwgl_probe.exe`로 복사.
- 모든 실행은 **로그인한 사용자 세션**에서 합니다(P47·P48과 같은 방식).
- 추적: `APPLE_AGX_UMD_REFUSALS_ONLY=1`과 `APPLE_AGX_UMD_TRACE_FILE=<파일>`(P48과 같음). P50이 새로 넣은 추적 줄은 실패 때만 나옵니다(`reject-wgl-layered-draw`, `measure-wgl-recover`, `reject-wgl-recover`, `reject-wgl-live-slots`). 시작 때 한 번 나오는 `measure-wgl-p50`만 예외입니다.
- `MESA_GL_VERSION_OVERRIDE`, `MESA_GLSL_VERSION_OVERRIDE`, `APPLE_AGX_ICD_*`가 환경에 남아 있지 않아야 합니다(`NWGL info env ...` 줄이 모두 `-`).

## 1. 설치 확인

| 볼 것 | 통과 |
|---|---|
| 장치 관리자/`pnputil` 드라이버 판 | `30.0.2783.0` |
| `OpenGLDriverName` (2782와 같은 위치) | 드라이버 저장소의 `AppleAgxOpenGL64.dll` |
| 설치된 `AppleAgxOpenGL64.dll`의 sha256 | `PATCHES.md` P50 절 표의 값 |

## 2. 시험 P1 — 기본 실행 (강제 설정 없음, 시험마다 새 프로세스)

`--isolate`는 시험 하나하나를 `nwgl_probe.exe`의 새 프로세스로 돌립니다(한 시험의 실패가 뒤 시험을 끌고 가지 않음). 자식의 줄 다음에 `NWGL isolate test=<이름> exit=0x0`(PASS) / `0x1`(FAIL) / `0x3`(감시 타이머) / 그 밖(예외 코드)이 붙고, 마지막에 `NWGL summary isolate=1 ...`이 나옵니다. 추적 파일은 자식들이 같은 파일에 이어 씁니다(UMD 추적은 `FILE_APPEND_DATA`·`OPEN_ALWAYS`로 열어 프로세스 사이에서도 덧붙임: `umd_runtime_device.c` 343~350 `AdmissionUmdTraceHandle`). 그래서 돌리기 전에 같은 이름의 옛 추적 파일을 지워 주십시오.

```
set APPLE_AGX_UMD_REFUSALS_ONLY=1
set APPLE_AGX_UMD_TRACE_FILE=C:\NWOAS\apps\p50\p1-trace.log
C:\NWOAS\apps\p50\nwgl_probe.exe --isolate --timeout 300 > C:\NWOAS\apps\p50\p1.txt 2>&1
```

| 시험 | 통과 줄(예상) | 실패하면 볼 줄 |
|---|---|---|
| info | `NWGL info version="4.6 (Core Profile) ..." ... result=PASS` (P48과 같음) | `gate=` 줄 전부 |
| buffers | `size=... ok=1` 일곱 줄, `churn cycles=500 first_failure=-1`, **`live wanted=20000 made=20000 first_failure=-1 error=0x0`**, `live_ms=`(값을 적어 주십시오), **`after alloc=0x0 draw=0x0 centre=0,255,0,255 ok=1`**, `result=PASS` | `live ... made=`의 값과 `error=`, 추적의 `reject-screen-create`(첫 값 = 그때 살아 있던 칸 수), `reject-batch` 첫 값 5(둘째 값 결과 코드), `reject-wgl-live-slots`(표를 넓히지 못함) |
| cubemap | `NWGL cubemap status=0x8cd5 read=1.000,0.500,0.000,0.000 matches_clear=1 gl_errors=0 result=PASS` | `step=gettexteximage gl_error=0x505`(2782와 같은 실패), 추적의 `reject-private-escape` |
| readback | `NWGL readback case=... ok=1` 줄들(2D·큐브 6면·배열 3층·3D 4장·밉 1~2, RGBA8/RGBA16F/R32F/D24S8/RGBA32UI/R32I, 방법 셋: `readpixels`, `gettexteximage`, `gettexturesubimage`), `case=3d-upload ... ok=1`, `case=2d-draw ... ok=1`, `NWGL readback checks=... failed=0 gl_errors=0 result=PASS` | `ok=0` 줄 전부(`want=`/`got=`), 추적의 `reject-` 줄 |
| layered | **`NWGL layered clear status=0x8cd5 layers=6 faces_ok=6/6 ... gl_error=0x0`**, `layered_draw ran=1 ... judged=0`(아래), `step=after-layered ... ok=1`, `result=PASS` | `faces_ok=`가 6이 아니면 그 줄의 `faces=` 원문 |
| recover | `step=huge-texture ... gl_error=0x505`(4 GiB: 일반 버퍼 최대 4 GiB − 64 KiB를 넘음), `step=huge-buffer ... gl_error=`(3.5 GiB: 그때 풀에 자리가 있으면 `0x0`도 정상), `step=layered-draw ran=1 faces_ok=0/6`, 그 뒤 `step=after-huge-buffer`·`after-huge-texture`·`after-layered-draw`가 모두 `ok=1`, `step=after-alloc made=100/100`, `NWGL recover provoked=2`(또는 3) `result=PASS` | `after-*`가 `ok=0`이면 그 줄 원문과 추적의 `reject-batch`·`reject-wgl-recover`·`reject-wgl-resource` 줄 |
| blenderinit | `step=wgl-extensions pixel_format=1 create_context=1 profile=1 choose=1`, `step=main-context version=4.6 ... ok=1`, `step=caps ... failed=0`, `step=mip-render-workaround cubemap=PASS`, `step=secondary-create window=1 dc=1 ctx=1 current=1 ... released=1 ... restored=1`, `step=secondary-worker done=1 current=1 ... compiled=1 ... ok=1`, `step=frame centre=0,255,0 swap=1 ... ok=1`, `result=PASS` | 실패한 `step=` 줄의 `error=`(GetLastError) 값. Blender에서 보던 `Win32 Error# (1400)`이 어느 단계에서 나오는지 |
| shared, xfb, msaa, compute | P48 실기(P1c)와 같은 `result=PASS` 줄. 이번에는 cubemap 다음에 돌아도(각자 새 프로세스) PASS여야 합니다 | 그 시험의 줄 전부 |
| 끝 | `NWGL summary isolate=1 info=PASS buffers=PASS cubemap=PASS readback=PASS layered=PASS recover=PASS blenderinit=PASS shared=PASS xfb=PASS msaa=PASS compute=PASS passed=11 failed=0` | `exit=`가 0x0이 아닌 시험 |

`layered`의 둘째 줄(`layered_draw`)은 판정에 넣지 않습니다. 정점 셰이더가 `gl_Layer`를 쓰는 그리기는 여전히 층 6개짜리 렌더가 되고, KMD가 그것을 거절합니다(`PATCHES.md` P50 A의 "남은 것"). 예상은 `layered_draw ran=1 layers=6 faces_ok=0/6`이고, 추적에 `reject-wgl-layered-draw`, `reject-private-escape ... 00000006 00000001`, `reject-batch hr=0x80004005 00000003 ...`이 나오지만 **`reject-batch ... 00000004 000404..`(백엔드 Failed 표시)는 나오지 않아야** 하며 바로 뒤 `after-layered ... ok=1`이어야 합니다(이것이 P50 B). 만약 `faces_ok=6/6`이 나오면 그 사실 자체를 적어 주십시오(예상과 다름).

추적 파일(`p1-trace.log`)에서 볼 줄:

| 줄 | 뜻 | 통과 |
|---|---|---|
| `measure-wgl-p50 hr=0x00000000 00000001 00040000 00000000 00040000` | 회복 켬, 살아 있는 BO 용량 262144, 칸 표 예약 결과 S_OK, 예약된 칸 수 | 이 값 그대로(시험 프로세스마다 한 줄) |
| `reject-private-escape ... 00000006 ...`(여섯째 값 = 층 수) | 층 여러 개 렌더를 KMD가 거절 | `layered`·`recover`의 그리기에서만 나와야 함. cubemap·readback·blenderinit 프로세스에서 나오면 실패 |
| `reject-batch hr=0x80004005 00000004 ...` | 백엔드가 Failed가 됨(2782의 번짐 시작점) | 없어야 함 |
| `reject-wgl-resource ... 0000000x ...`(일곱째 값의 1 비트) | 백엔드가 막힌 뒤의 자원 만들기 실패 | 1 비트가 켜진 줄이 없어야 함 |
| `measure-wgl-recover {버린 배치, 남은 배치, 백엔드 상태, 회복 횟수, 배치 하나만 버린 거절 수}` | 고장 난 컨텍스트를 되살림 | 나와도 됨(실패 뒤에만 나옴). 그 값 원문을 적어 주십시오 |
| `reject-wgl-recover ...` | 되살리지 못함(셋째 값: 1 Failed, 2 Terminal, 4 Closing, 8 회복 켬) | 없어야 함 |
| `reject-wgl-layered-draw {층 수, 색 버퍼 수 | 깊이<<8, 대상, 형식, mode | instances<<8, draws}` | 층 여러 개 프레임버퍼에 그리기(위의 알려진 거절) | `layered`·`recover`에서만 |

## 3. 시험 P2 — 비교용 스위치(2782 동작으로 되돌림)

각각 새 출력·추적 파일로, `--isolate` 없이 한 프로세스에서.

```
set APPLE_AGX_UMD_REFUSALS_ONLY=1
set APPLE_AGX_ICD_RECOVER=0
set APPLE_AGX_UMD_TRACE_FILE=C:\NWOAS\apps\p50\p2a-trace.log
C:\NWOAS\apps\p50\nwgl_probe.exe recover layered --timeout 300 > C:\NWOAS\apps\p50\p2a.txt 2>&1
set APPLE_AGX_ICD_RECOVER=
set APPLE_AGX_ICD_LIVE=0
set APPLE_AGX_UMD_TRACE_FILE=C:\NWOAS\apps\p50\p2b-trace.log
C:\NWOAS\apps\p50\nwgl_probe.exe buffers --timeout 300 > C:\NWOAS\apps\p50\p2b.txt 2>&1
set APPLE_AGX_ICD_LIVE=
```

| 시험 | 예상 | 무엇을 가르는가 |
|---|---|---|
| P2a (`APPLE_AGX_ICD_RECOVER=0`) | `measure-wgl-p50`의 첫 값 0. `recover`의 `after-layered-draw`가 `ok=0`이 되고, 뒤 `layered`도 실패하며 추적에 `reject-batch ... 00000004`와 그 뒤 `reject-wgl-resource ... 00000003 ...`이 이어짐(2782와 같은 번짐) | P1과의 차이가 곧 B(실패 고정 없애기)의 효과. P2a도 `after-*`가 `ok=1`이면, 그 거절은 처음부터 고정되는 종류가 아니었다는 뜻이니 그대로 적어 주십시오 |
| P2b (`APPLE_AGX_ICD_LIVE=0`) | `measure-wgl-p50`의 둘째 값 0. `live wanted=20000 made=` 4096보다 조금 작은 값(2782: 4088), `error=0x505`, 추적 `reject-screen-create hr=0x80004005 00001000 ...`. 그 뒤 `after ... ok=1`(한도 거절은 2782에서도 고정되지 않았음, P48 실기 P1b의 상태 값 2) | P1의 `made=20000`이 C(칸 표 넓힘)의 효과라는 것 |

## 4. 시험 B14 — Blender 4.5.9 (강제 설정 없음)

B13과 같은 방법(사용자 세션, 기본 백엔드, 300초, 화면 캡처, 종료)에 `APPLE_AGX_UMD_REFUSALS_ONLY=1`, `APPLE_AGX_UMD_TRACE_FILE=C:\NWOAS\apps\p50\b14-trace.log`.

| 볼 것 | 통과 |
|---|---|
| 추적의 첫 `reject-` 줄 | B13의 첫 줄 `reject-private-escape ... 00002020 00000006 00000001`(시작 검사의 층 지우기)이 **없어야** 함 |
| 추적의 `reject-batch ... 00000004`, `reject-wgl-resource`의 일곱째 값 1 비트 | 없어야 함(있으면 그 앞의 첫 `reject-` 줄이 새 원인) |
| 창 제목·화면 캡처 | Blender 기본 화면(시작 화면 또는 기본 큐브) |
| Blender 출력의 `GL_OUT_OF_MEMORY`, `Cubemap Workaround` 근처 오류 | 0 |
| `blender.crash.txt` | 없음. 있으면 스택 원문 |
| `reject-wgl-layered-draw`, 층 수가 1이 아닌 `reject-private-escape` | 나오면 Blender가 `gl_Layer` 그리기를 쓴 것(알려진 남은 것). 몇 번, 어느 때(시작 직후/뷰포트 전환 등) 나오는지 |

Blender가 여전히 죽거나 멈추면 B13처럼 출력의 처음 오류 10줄(순서 그대로), 추적의 `reject-`·`measure-wgl-recover` 줄 전부, `blender.crash.txt`를 적어 주십시오.

## 5. 적지 않아도 되는 것

- D3D 쪽: 소스 차이는 0으로 남는 칸 몇 개와 그 칸이 0일 때 2782와 같은 줄을 지나는 분기, umd_* 칸 표의 포인터 하나(D3D 장치는 2782와 같은 4096칸 안쪽 표), 구성 표 찾기의 범위 줄이기(결과 같음)입니다(`PATCHES.md` P50 "D3D 경로"). 새로 돌릴 시험은 없고, 평소 하던 일상 확인(K70 등)만 그대로 해 주십시오.
