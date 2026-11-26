# P48 실기 요청서 (판 2782) — 지휘 세션이 맥미니에서 돌릴 시험

결론: **2782를 설치하고 `nwgl_probe.exe`를 강제 환경 변수 없이 한 번, 비교용 스위치를 켜고 두 번 더 돌린 뒤, Blender 4.5.9를 강제 환경 변수 없이 띄워 주십시오.** 아래 "통과 줄"이 모두 나오면 P48이 겨냥한 세 가지(판 2.1, `glBufferData`의 `GL_OUT_OF_MEMORY`, 보조 컨텍스트의 죽음)가 실기에서 풀린 것입니다. 지금까지는 [빌드만, 실기 전]입니다.

결과는 `P48-HW-RESULTS.md`에 원문 그대로(줄 자르지 않고) 적어 주십시오. 각 시험의 마지막 `result=` 줄과 `NWGL summary` 줄, 그리고 아래 표의 "볼 줄"이 필요합니다.

## 0. 준비

- 패키지: `vm-share/media/nwoas/out/j274-full-<stamp>-p48/package/` (8개 파일, DriverVer 30.0.2782.0). 설치 방법은 2781(I44)과 같습니다.
- 시험 프로그램: 같은 결과물 폴더 맨 위의 `nwgl_probe.exe` (ARM64, 소스는 `source/nwgl_probe/`). 예: `C:\NWOAS\apps\p48\nwgl_probe.exe`로 복사.
- 모든 실행은 **로그인한 사용자 세션**에서 합니다(P47·G1과 같은 방식). SYSTEM 세션에서는 픽셀 형식 고르기가 실패할 수 있습니다.
- 추적: 이번 ICD는 실패를 UMD 추적에 남깁니다. 프로세스 환경 변수 `APPLE_AGX_UMD_TRACE_FILE=<파일 경로>`만 주면 켜집니다(레지스트리 `HKLM\SOFTWARE\NWOAS\AgxUmdTrace`도 됨). G1·G2는 `G1 NO UMD TRACE`였으니 이번에는 반드시 켜 주십시오.
- 확인: `MESA_GL_VERSION_OVERRIDE`, `MESA_GLSL_VERSION_OVERRIDE`가 사용자·시스템 환경 변수에 남아 있지 않아야 합니다(B11에서 넣었던 것). `nwgl_probe.exe`의 `NWGL info env ...` 줄에 `-`로 나와야 합니다.

## 1. 설치 확인

| 볼 것 | 통과 |
|---|---|
| 장치 관리자/`pnputil` 드라이버 판 | `30.0.2782.0` |
| `HKLM\SYSTEM\CurrentControlSet\Control\Class\{4d36e968-e325-11ce-bfc1-08002be10318}\<번호>\OpenGLDriverName` | 드라이버 저장소의 `AppleAgxOpenGL64.dll` |
| 설치된 `AppleAgxOpenGL64.dll`의 sha256 | `PATCHES.md` P48 절 표의 값 |

## 2. 시험 P1 — 기본 실행 (강제 설정 없음, 두 프로세스로 나눔)

`buffers`의 5000개 동시 할당은 umd_* 장치의 할당 4096칸 한도(`umd_win32_screen.c` 1010)에 걸릴 것으로 코드상 예상됩니다. 그 거절이 백엔드를 막힌 상태로 만들면 뒤 시험이 모두 따라 실패하므로, `buffers`만 따로 둘째 프로세스로 돌립니다. 추적은 거절·측정 줄만 남기게 합니다(`APPLE_AGX_UMD_REFUSALS_ONLY=1`; 전체 추적은 할당마다 줄을 써서 스레드 경합을 스스로 줄이므로 P3의 비교를 흐립니다).

```
set APPLE_AGX_UMD_REFUSALS_ONLY=1
set APPLE_AGX_UMD_TRACE_FILE=C:\NWOAS\apps\p48\p1a-trace.log
C:\NWOAS\apps\p48\nwgl_probe.exe info cubemap shared xfb msaa compute --timeout 300 > C:\NWOAS\apps\p48\p1a.txt 2>&1
set APPLE_AGX_UMD_TRACE_FILE=C:\NWOAS\apps\p48\p1b-trace.log
C:\NWOAS\apps\p48\nwgl_probe.exe buffers --timeout 300 > C:\NWOAS\apps\p48\p1b.txt 2>&1
```

| 시험 | 통과 줄(예상) | 실패하면 볼 줄 |
|---|---|---|
| 시작 | `NWGL start core-request=4.6 ok=1` (4.6이 안 되면 4.5/4.4/4.3 중 처음 `ok=1`) | `core-request=... ok=0 error=0x...` 전부 |
| info | `NWGL info version="4.6 (Core Profile) Mesa 26.3.0-devel" glsl="4.60" GL_MAJOR=4 GL_MINOR=6 ... override=0 result=PASS` (4.3 이상이면 PASS) | `NWGL info gate=X.Y missing=...` 열한 줄 전부, `NWGL info limit MAX_SAMPLES=...` 등 limit 줄 전부 |
| buffers (P1b) | `size=... ok=1` 일곱 줄, `ubo data=0x0 size_got=65536 sub=0x0`, `churn cycles=500 first_failure=-1`. `live`는 코드상 `made`가 4096보다 조금 적은 값(다른 BO가 칸을 먼저 씀)에서 `error=0x505`로 멈출 것으로 예상합니다 — 이것은 2781부터 있던 알려진 한도이고 회귀가 아닙니다. 그래서 P1b는 `result=FAIL`이 예상값이며, 볼 것은 `live` 앞의 줄이 모두 `ok=1`인지와 `made` 값입니다 | `size=... ok=0` 줄(크기 한도), `ubo ...`가 0x505면 Blender의 실패와 같은 것 |
| cubemap | `NWGL cubemap status=0x8cd5 ... gl_errors=0 result=PASS` (Blender 시작 검사와 같은 순서) | `NWGL cubemap step=... gl_error=0x505` 줄(어느 호출에서 OUT_OF_MEMORY인지) |
| shared | `NWGL shared contexts wanted=24 made=24 current_fail=0`, `step=create ctx=1`, `step=current-main-thread ok=1 ... restore=1`, `step=worker main_fence_wait=0x911a`(또는 `0x911c`) `main_buffer_verify=1 program=1 worker_allocs_failed=0 main_allocs_failed=0`, `step=main-uses-worker ... centre=255,0,255,255`, `result=PASS` | 위 줄들의 `error=`(GetLastError) 값. 2781 ICD였다면 17번째부터 만들기가 실패했을 것입니다(`made=16`) [가설: draw hook 표 16칸, 실행해 보지 않음] |
| xfb | `NWGL xfb enable=0x0 disable=0x0 generated=4 written=4 ... values=1`, `overflow_query overflowed=1`, `result=PASS` | `enable=0x500`이면 `GL_RASTERIZER_DISCARD`가 아직 없음(Blender의 INVALID_ENUM과 같은 것) |
| msaa | `NWGL msaa max_samples=4 status=0x8cd5 samples=4 resolve=0x0 centre=0,255,0,255 corner=0,0,255,255 edge_mixed=` (1 이상) `result=PASS` | 그 줄 전체 |
| compute | `NWGL compute dispatch=0x0 v0=1 v255=766 wrong=0`, `result=PASS` | 그 줄 전체 |
| 끝 (P1a) | `NWGL summary info=PASS cubemap=PASS shared=PASS xfb=PASS msaa=PASS compute=PASS passed=6 failed=0` | `NWGL watchdog ...`(멈춤), `NWGL <시험> exception code=... module="..."+0x...`(죽음) |

추적 파일(`p1a-trace.log`, `p1b-trace.log`)에서 볼 줄:

| 줄 | 뜻 | 통과 |
|---|---|---|
| `measure-wgl-p48 hr=0x00000000 00000001 00000001 00000001` | 잠금 설치, GL caps, 다중 표본 | 셋 다 1 |
| `measure-wgl-serial-create ...` / `-destroy` | 값 6개: 살아 있는 컨텍스트, 최대, 만든 수, 잠금이 겹친 횟수, 거절, 설치 | 거절(다섯째) 0. 넷째(겹침)가 0보다 크면 실제로 두 스레드가 동시에 드라이버에 들어왔다는 증거 |
| `reject-wgl-resource ...` | 자원 만들기 실패(아래 풀이) | 없어야 함 |
| `reject-batch ...` 첫째 값 5 | winsys가 KMD 할당을 거절(둘째 값 결과 코드, 셋째 4 KiB 단위 크기) | 없어야 함 |
| `reject-wgl-serial-context` | 64개 넘는 컨텍스트 | 없어야 함 |

`reject-wgl-resource`의 값 9개: ① target | format<<8 ② width ③ height | depth<<16 ④ array_size | last_level<<16 | nr_samples<<24 ⑤ bind ⑥ flags | usage<<24 ⑦ 백엔드 상태 Failed=1, GpuvaReady=2, EncoderAllocationIntent=4, NextVirtual=8 ⑧ 살아 있는 BO 수 ⑨ BO 캐시 수. ⑦에 1이 있으면 백엔드가 그 전 실패로 막힌 상태(아래 PATCHES P48 B "한 번의 실패가 모든 할당 실패로"; 그 앞의 첫 `reject-batch` 줄이 원인), ⑧이 4096 근처면 할당 개수 한도, 4나 8이 있으면 다른 스레드의 진행 중 상태가 섞인 것입니다.

## 3. 시험 P2·P3 — 원인 가르기(비교용 스위치)

P1a와 같은 명령(같은 `APPLE_AGX_UMD_REFUSALS_ONLY=1`)에 환경 변수 하나씩만 더합니다. 각각 새 출력·추적 파일로.

| 시험 | 더할 환경 변수 | 예상 | 무엇을 가르는가 |
|---|---|---|---|
| P2 | `APPLE_AGX_ICD_GL_CAPS=0` | `info`가 2781처럼 `version="2.1 ..."`(core-request 전부 `ok=0`, 이후 시험은 레거시 컨텍스트에서 대부분 FAIL), `gate=3.0 missing=... GL_EXT_transform_feedback`, `MAX_SAMPLES=0` | 판이 2.1이던 원인이 이 스위치가 되돌리는 것(다중 표본 꺼짐 + compute·스트림 출력·질의 버퍼 caps 꺼짐)이라는 것 |
| P3 | `APPLE_AGX_ICD_SERIALIZE=0` | 2781과 같은 잠금 없음. `shared`·`buffers`에서 실패·죽음·멈춤이 나올 수 있음(감시 타이머가 300초에 끝냄) | P1과 P3의 `shared`·`buffers` 차이가 곧 잠금의 효과. P3도 PASS면 이 시험 부하로는 경합이 드러나지 않았다는 뜻(잠금이 원인이 아니라는 뜻은 아님) |

## 4. 시험 B13 — Blender 4.5.9 (강제 설정 없음)

B11과 같은 방법(사용자 세션, 기본 백엔드, 300초, 화면 캡처, 종료)으로, 다만 `MESA_GL_VERSION_OVERRIDE`/`MESA_GLSL_VERSION_OVERRIDE` 없이, `APPLE_AGX_UMD_REFUSALS_ONLY=1`, `APPLE_AGX_UMD_TRACE_FILE=C:\NWOAS\apps\p48\b13-trace.log`를 주고 띄웁니다. 이어서 B12와 같은 읽기를 합니다.

| 볼 것 | 통과 |
|---|---|
| Blender 출력의 `GL_OUT_OF_MEMORY` 수 | 0 (B12: 10 + Cubemap End9 1) |
| `GL_INVALID_VALUE in glBufferSubData` 수 | 0 (B12: 6) |
| `GL_INVALID_ENUM in glDisable(GL_RASTERIZER_DISCARD)` / `Cubemap Workaround Start` | 0 (B12: 2 / 1) |
| `Win32 Error# (1400)` 수 | 0이면 좋음 (B12: 4). 남으면 그 앞뒤 줄 원문 |
| `EXCEPTION_ACCESS_VIOLATION`, `blender.crash.txt` | 없음 |
| 창·화면 캡처 | Blender 기본 화면(시작 화면 또는 기본 큐브) |
| 추적의 `reject-wgl-resource`, `reject-batch`, `measure-wgl-serial-*` | `reject-` 없음. serial 줄의 최대 컨텍스트 수(둘째 값)와 겹침 수(넷째 값)를 적어 주십시오 |

Blender가 여전히 죽으면 B12처럼 `blender.crash.txt`의 스택, 출력의 처음 오류 10줄(순서 그대로), 추적 파일의 `reject-` 줄 전부를 적어 주십시오.

## 5. 적지 않아도 되는 것

- D3D 쪽(DWM, Edge, D3D12 시험)은 동작을 바꾸지 않았으므로 평소 확인 외에 새로 돌릴 것은 없습니다. 다만 2782의 D3D UMD 바이너리는 다시 빌드된 것이라(소스 차이는 0인 분기 하나와 구조체 칸 하나) 평소 하던 일상 확인(K70 등)은 그대로 해 주십시오.
