# apps-s282 — 실무 프로그램·게임이 도는지 실기에서 재기 (2026-11-26 시작)

목표: Blender, Cinema 4D, After Effects 같은 실무 프로그램과 게임이 맥미니(M1)의 Windows 11 ARM에서 오류 없이 도는 것.
표기: [사실] 실기·기록 확인, [가설] 추측. 작업 파일은 `jobs/`, 결과 원문은 `runs/`, 보내는 도구는 `q.sh <작업> [기다릴 초]`.

## 1. 결론 (11-26 22:4x 기준)

- D3D11(기능 수준 11_1)과 D3D12(기능 수준 12_1)의 기본 그리기는 ARM64·x64 모두 됩니다 [사실].
- OpenGL·Vulkan 하드웨어 드라이버가 없어서 Blender는 그대로는 뜨지 못합니다 [사실]. 고치는 길은 둘이고 둘 다 진행합니다.
  - ARM64 OpenGL 드라이버를 직접 빌드(과제 문서 `port-j274/gpu/driver-p15/BATON-TASK-P47-opengl-icd.md`).
  - Microsoft의 "D3D12 위 OpenGL" 묶음을 올려 우리 D3D12의 빈 곳을 찾아 메우기(3장).

## 2. 실기 기록

| 시각 | 작업 | 결과 | 수준 |
|---|---|---|---|
| 21:52 | 평소 구성으로 다시 켬(21:10에 앞선 실행기가 Terminated로 끝나 있었음) | `S269 DONE … pool=1`, 드라이버 30.0.2780.0 | [사실] |
| 21:57 | A1 디스크 | C: 75.9 GB 중 여유 3.7 GB | [사실] |
| 21:59 | A3 자리 확보 | 설치 이미지 사본 5개(17.6 GB) 삭제, 최대 절전 끔 → 여유 25.3 GB. 되돌리기 `powercfg /h on` | [사실] |
| 22:16 | A4 평범한 `d3d12` 시험 전체 출력 | 16384×16384 렌더 타깃(1 GiB) 생성이 `reject-primary 0x80070057` → `runtime-set-error 0x8007000e` → 장치 제거(0x887a0020). 그 앞 단계(힙 6종 1~512 MiB, 텍스처 8192²까지)는 전부 성공 | [사실] |
| 22:28 | A5 `tex ui interop present` (arm64, x64) | 각 45/45 PASS, `d3d12 end removed_reason=0` | [사실] |
| 22:29 | B2 Blender 4.5.9 LTS ARM64 zip(공식, sha256 일치) | `C:\NWOAS\apps\blender-4.5.9-windows-arm64`, `--version` 동작 | [사실] |
| 22:31 | B3 Blender 화면 실행 | 소프트웨어 OpenGL 1.1을 잡고 `missing WGL_ARB_extensions_string` 반복, 오류 창 | [사실] |
| 22:32 | B4 Microsoft D3DMappingLayers 1.2404.1.0 arm64 appx(Microsoft 서명 Valid) 설치 | `ADD OK` | [사실] |
| 22:34 | B3 다시 | 84초 뒤 종료 코드 0xC0000409, 출력 없음 | [사실] |
| 22:36 | B5 드라이버 거절 기록 켜고 다시 | 150초 동안 창 제목 없이 실행 중, 드라이버 기록 1,426줄(= D3D12 위 OpenGL이 우리 드라이버까지 들어옴). 0이 아닌 줄은 자원 없는 SRV/UAV/RTV 생성의 `0x80004001` 영수증 | [사실] |
| 22:37 | B6 같은 실행, 10분 한도 | 30초 만에 `blender.exe`가 스스로 abort(드라이버 기록 `reject-abort-raw`, 스택이 blender.exe) = Blender가 그래픽을 "미지원"으로 판정하고 오류 창 뒤 종료. B5의 150초는 그 오류 창이 떠 있던 시간 | [사실] |
| 22:39 | B7 OpenGL 문자열 읽기(`src/glinfo.ps1`, ARM64 PowerShell) | `OpenGLOn12.dll` + `d3d12.dll` + 우리 UMD가 실리지만 **`wglCreateContext`가 NULL**(픽셀 포맷 27 설정은 성공) | [사실] |
| 22:39 | B8·B9 그때의 드라이버 호출 기록 전체(129줄, `runs/B9-trace-dump-*.txt`) | caps 질의 16번 → 큐·힙·PSO → 자원 없는 SRV 11·UAV 9·RTV 1 생성에서 끝남. 드라이버가 실패를 돌려준 호출은 없음(자원 없는 뷰의 `0x80004001` 영수증만) | [사실] |
| 22:40 | C1 Cinebench 2026 싱글(20초 설정) + 드라이버 거절 기록 | 7분 안에 안 끝나 정리(렌더링 단계까지 정상 진행 중이었음. 싱글 한 바퀴가 7분보다 김). Direct2D 오류 `0x88990015`는 0건 = 매번 나는 오류가 아님 | [사실] |

## 3. 알아낸 것

1. **`d3d12 end removed_reason=0x887a0020`은 D3D12 전체 고장이 아닙니다** [사실]. 시험 프로그램의 16384² 렌더 타깃 한 개 때문이었고, 11-20부터 K50에서 매번 났지만 판정식이 그 줄을 보지 않았습니다. 드라이버가 이 크기를 거절할 때 장치를 제거하지 않고 생성 실패만 돌려주는지(또는 받아들이는지)는 고칠 항목입니다.
2. **Blender가 요구하는 것은 OpenGL 4.3**이고, 소프트웨어 OpenGL로는 뜨지 않습니다 [사실].
3. Microsoft 묶음을 깔면 OpenGL 호출이 우리 D3D12로 들어오지만 **OpenGL 컨텍스트 생성이 실패**합니다 [사실]. 왜 실패하는지(어느 D3D12 기능·호출에서 포기하는지)는 Mesa 소스(`vm-share/mesa-ref/`)와 호출 기록을 대조해 분석 중입니다.
4. 작은 파일은 `push.sh <파일> <Windows 경로>`로 작업 통로를 통해 맥미니에 올릴 수 있습니다(gzip+base64, 3 KB씩).

## 4. 바뀐 것 (맥미니 Windows)

- 삭제: `C:\NWT\T1~T3.swm`, `C:\S231RC\install.swm`, `install2.swm` (11-15 설치 때의 이미지 사본, 맥북의 ISO로 다시 만들 수 있음). `C:\NWT\si.txt`, `fc1.txt`는 남김.
- `powercfg /h off`.
- 새 폴더 `C:\NWOAS\apps`(Blender zip과 푼 폴더, 시험 출력).
- 사용자 계정에 `D3DMappingLayers` 앱 패키지 설치(지우기: `Get-AppxPackage *D3DMappingLayers* | Remove-AppxPackage`).

## 5. 맥북 쪽

- Parallels "Windows 11" VM: 창 없이 실행(`--startup-view headless`, 창 닫아도 계속 실행). 맥의 `vm-share/media/nwoas`는 VM에서 `\\Mac\Home\Desktop\DEV\NWOAS\vm-share\media\nwoas`로 보입니다(옛 `\\Mac\media`는 안 열림).
- GPU 드라이버 소스 폴더에 원격 없는 로컬 저장소를 만들었습니다(`port-j274/gpu/driver-p15/.git`).

## 6. Microsoft "D3D12 위 OpenGL" 묶음 갈래 — 보류 (11-27 01:3x)

결론: 이 갈래는 원인을 끝까지 못 잡은 채 보류하고, Blender는 우리 OpenGL 드라이버(P47)로 풉니다. 우리 드라이버가 등록되면 Windows는 이 묶음 대신 그것을 씁니다.

- 분석(Mesa 소스 `vm-share/mesa-ref/` 대 호출 기록 129줄): 기록은 Mesa의 화면 초기화(`d3d12_init_screen`) 끝(null RTV)까지이고, 컨텍스트 생성의 첫 드라이버 호출(샘플러 디스크립터 힙)은 오지 않았습니다 [사실]. 우리 드라이버가 실패를 돌려준 호출은 없습니다 [사실]. caps 16줄은 모두 hr=0 [사실].
- B6의 Blender 기록에는 null 뷰 뒤에도 제출 완료 줄(`measure-d3d12-wait` 등)과 `measure-present-destroy` 2번이 있어, Blender는 컨텍스트를 만들고 제출까지 한 뒤 스스로 abort했습니다 [사실]. 무엇을 보고 거절했는지(GL 판·확장)는 모릅니다.
- B7의 `wglCreateContext` NULL은 창을 STATIC 클래스로 만든 제 시험의 문제일 수 있다는 지적에 따라 진짜 창(WinForms)으로 고친 `src/glinfo2.ps1`(B10)로 다시 쟀지만 **여전히 NULL, 오류 2000(ERROR_INVALID_PIXEL_FORMAT)** 이었습니다(pf=43, generic 아님, SetPixelFormat 성공) [사실]. 그래서 "시험 프로그램만의 문제"로도 확정되지 않았습니다.
- 남은 확인 방법(하지 않음): 디버거 고리로 OutputDebugString 잡기, `APPLE_AGX_UMD_TRACE_CAPS=1`로 CheckFormatSupport 시점 찍기, 영수증 없이 장치를 제거하는 경로(`agx_d3d12_ddi.cpp:1200-1523`, `:2063`, `:7702`)에 영수증 붙이기.
- 분석이 짚은 드라이버 개선 후보(D3D12, [코드 읽기만]): ① 자원 없는 뷰의 영수증을 S_OK로(거짓 거절 줄 제거) ② null UAV의 PBE를 null PBE로 ③ 0번 렌더 타깃 칸이 null이면 그리기를 버리는 조건(`RecordDraw` 사유 5) 완화 ④ 장치 제거 경로에 영수증.
- 주의: 이 묶음은 OpenCL도 D3D12 위로 올리므로 다른 앱 동작에 영향을 줄 수 있습니다. C1의 Cinebench 기록에 D3D12 줄이 섞인 것이 그 예입니다 [사실]. 문제가 보이면 4장의 명령으로 지웁니다.

## 7. 판 2781(P47) = ARM64 OpenGL 드라이버 실기 (11-27 02:1x~02:3x)

결론: 우리 OpenGL 드라이버가 실기에서 실리고 그립니다 [사실]. 남은 것은 판이 2.1로 알려지는 것과 Blender가 밟는 버퍼 할당 실패이며, 다음 과제 `port-j274/gpu/driver-p15/BATON-TASK-P48-opengl-version-buffers.md`로 넘겼습니다.

| 시각 | 작업 | 결과 | 수준 |
|---|---|---|---|
| 02:16~02:20 | `run-2781-install.sh`: 풀 끈 부팅 → I44 설치 → 평소 부팅 | VC 30.0.2781.0, `S269 DONE … pool=1`, 장치 OK, `OpenGLDriverName` = 드라이버 저장소의 `AppleAgxOpenGL64.dll`(있음) | [사실] |
| 02:21 | G1 `nwgl_smoke.exe` | `vendor="Mesa" renderer="Apple M1 (G13G)" version="2.1 Mesa 26.3.0-devel"`, 4.3 코어 요청은 `error=0xcb` | [사실] |
| 02:21 | G2 같은 것 + `MESA_GL_VERSION_OVERRIDE=4.6`, `MESA_GLSL_VERSION_OVERRIDE=460` | 4.6 코어 컨텍스트, FBO 삼각형 `centre=0,255,0,255 corner=0,0,255,255`, `result=PASS` | [사실] |
| 02:22 | B11 Blender 4.5.9 + 같은 강제 설정 | 초기화 뒤 종료: `GL_OUT_OF_MEMORY in glBufferData` 10번, `GL_INVALID_ENUM in glDisable(GL_RASTERIZER_DISCARD)` 2번, `Win32 Error# (1400)` 4번, 끝은 `GPU_fence_wait` ← `GPUSecondaryContext`의 접근 위반 | [사실] |
| 02:3x | A5 D3D 시험 다시(2781) | 아래 표 | [사실] |

- 되돌리기: `agx-s248/jobs/R44-rollback-2780.cmd` 뒤 다시 시작(W4).
- `src/glinfo2.ps1`은 우리 드라이버에서도 컨텍스트를 못 만들었으므로(같은 오류 2000) 그 스크립트 자체의 결함입니다(6장의 "여전히 NULL"은 이 결함 탓일 수 있음). 판정에는 `nwgl_smoke.exe`를 씁니다.
- 2781 설치 직후(풀 끈 부팅) 장치가 `CM_PROB_FAILED_POST_START`로 보였고 다시 시작한 뒤 OK였습니다 [사실].

## 8. GravityMark 1.89(ARM64, Tellusim 서명 Valid)로 잰 D3D11·D3D12 (11-27 02:35~03:31, 판 2781)

결론: **D3D12는 초당 60장(화면 출력 상한에 걸림), D3D11은 초당 4.7장**입니다 [사실]. D3D11이 느린 까닭은 프레임마다 GPU 제출이 약 190번 일어나기 때문이고, 드라이버가 남긴 사유는 "버퍼를 CPU가 건드릴 때마다 내보내고 기다림"입니다 [사실: 기록, 원인 코드 위치는 미확인]. 다음 과제(P49)입니다.

조건: 창 1280×720, 소행성 5만, 시간적 AA, 한 바퀴(약 167초). 설치는 `msiexec /a`로 `C:\NWOAS\apps\gm`에 풀기만 함.

| 실행 | API | 드라이버 기록 | 점수 | 초당 프레임 |
|---|---|---|---|---|
| H5 02:35 | D3D11 | 켬 | 770 | 4.6 |
| H5 02:38 | D3D12 | 켬 | 9,766 | 58.5 |
| H7 03:21 | D3D11 | 끔, `-vsync 0` | 782 | 4.7 |
| H7 03:24 | D3D12 | 끔, `-vsync 0` | 10,015 | 59.9 |
| H7 03:31 | OpenGL | — | — | 프로그램이 "unknown platform OpenGL"(ARM64 판에 OpenGL 없음, 드라이버와 무관) |

- D3D11 기록 요약(P1, 줄 단위로 흘려 읽음): 771프레임 동안 `measure-umd-submit` 146,483번(프레임당 약 190번), `reject-seterror fn=QueryGetData line=571 hr=0x887b0001` 260번.
- 성능 사유 줄 4,098개를 글자로 푼 분포(P2, 앞 24자만 남음, 표본 제한이 있어 비율만 봄): `Flushing due to: Memory…` 416, `Sync reader due to: Wind…` 383, `Flush reader due to: Wri…` 287, `Sync writer due to: Wind…` 266, `Flush reader due to: Win…` 158, `Flush writer due to: Rea…` 77, `Flushing due to: Windows…` 86.
- D3D12의 59.9는 `-vsync 0`을 줘도 60을 넘지 못한 값이라 GPU의 실제 여력은 이 숫자로 알 수 없습니다 [사실]. 화면 출력 상한은 로드맵에 이미 있는 항목입니다.

### 사고 기록: 02:41, 03:02 Windows 멈춤 2번 — 제 작업 스크립트 탓

- 원인 [사실]: D3D12 실행에 드라이버 기록을 켜 두어 348만 줄(477 MB)이 쌓였고, 작업 끝의 PowerShell이 그것을 `Get-Content`로 통째로 읽어 메모리를 다 썼습니다. GravityMark는 02:41:38에 정상 종료, Windows의 마지막 기록은 02:44:51, 다음 부팅에 Kernel-Power 41. 증거를 읽으려던 X1 작업도 같은 파일을 읽어 한 번 더 멈췄습니다.
- 복구: 하이퍼바이저와 통신하는 맥북 쪽 파이썬에 SIGTERM → `LAUNCHER EXIT 143` → USB 장치 다시 보임 → `bash bt-s268/run-s269.sh idle -` (02:59, 03:16 두 번 모두 `S269 DONE`).
- 고친 것: 큰 기록은 `C:\NWOAS\apps\big`으로 옮김. 큰 파일은 `[IO.File]::ReadLines`로 줄 단위로만 읽고, 벤치마크에는 기록을 켜지 않습니다.
- 02:41은 콘치님이 모니터를 끄신 무렵이라 하이퍼바이저의 화면 출력 줄도 그때 끊겼지만, 멈춤과는 무관했습니다 [사실].

## 9. 판 2782(P48) 실기 (11-27 03:44~03:55)

결론: **OpenGL 4.6이 강제 설정 없이 나옵니다**(코어·호환, GLSL 4.60, 확장 212개, 멀티샘플 4배) [사실]. 공유 컨텍스트·변환 피드백·멀티샘플·컴퓨트·버퍼 시험도 통과입니다. Blender를 막는 것은 하나로 좁혀졌습니다: 큐브맵 텍스처를 읽어 오는 경로의 커널 요청 거절(`reject-private-escape hr=0x80070057 … 00002020 00000006 00000001`) 뒤 드라이버가 실패 상태로 굳는 것. 다음 과제 `BATON-TASK-P50-opengl-readback-limits.md`(baton 3회차 진행 중).

| 시험(`nwgl_probe.exe`, 사용자 세션) | 결과 |
|---|---|
| info | 4.6 (Core Profile) Mesa 26.3.0-devel, gate 3.0~4.6 missing 없음, PASS |
| shared(컨텍스트 24개, 다른 스레드의 공유 컨텍스트, fence) | PASS |
| xfb / msaa / compute | PASS / PASS / PASS |
| buffers | 64 KiB~256 MiB PASS, 500번 반복 PASS, 동시에 5,000개는 4,088개에서 실패(4,096칸 한도) |
| cubemap(Blender 시작 검사와 같은 순서) | FAIL: `glGetTexImage`에서 0x505, 그 뒤 같은 프로세스의 모든 자원 생성 실패 |
| Blender 4.5.9(강제 설정 없음) | 같은 첫 실패 줄, 300초 뒤 창 없이 실행 중 |
| D3D 시험(A5, 2782) | 아래 한 줄 |

원문: `runs/G3-p1a-*.txt`, `G3-p1c-*.txt`, `G3-p1b-*.txt`, `B13-*.txt`, 저장소의 `P48-HW-RESULTS.md`. 설치는 `run-2782-install.sh`(I45). baton 2회차는 구현 1차례 + 검토 통과로 끝났고, 원인(Windows용 화면 생성 코드가 OpenGL에서도 멀티샘플·컴퓨트·스트림 출력·질의 버퍼 기능을 꺼 둠)은 `PATCHES.md` P48 절에 있습니다.

## 10. 판 2783(P50) 실기 — Blender가 뜸 (11-27 04:58~05:05)

결론: **Blender 4.5.9(ARM64)가 강제 설정 없이 우리 OpenGL 드라이버(4.6 코어)로 뜨고, 뷰포트 4가지 방식과 Workbench·EEVEE·Cycles(CPU) 렌더가 모두 끝까지 됩니다** [사실]. 기본 장면의 EEVEE 렌더(GPU)는 Cycles CPU 렌더와 같은 그림입니다(지휘 세션이 두 그림을 눈으로 비교).

| 시험 | 결과 |
|---|---|
| `nwgl_probe --isolate` (11개) | 10 PASS: info, cubemap, readback(134가지), layered(층마다 지우기 6/6), recover, blenderinit, shared, xfb, msaa, compute |
| 같은 것의 실패 1개 | buffers: 버퍼 2만 개는 만들어지나 그 뒤 그리기가 검게 나옴(`reject-batch … 00000494 00000146 00000100`) |
| 층에 한 번에 그리기(`gl_Layer`) | 커널 드라이버가 거절, 그 배치만 버려지고 이후 그리기는 정상 |
| B14 Blender 시작 → 캡처 → 종료 | 정상, 거절 0줄. 캡처 `runs/B14-blender-2783-screenshot.jpg` |
| B15 뷰포트 솔리드·와이어·재질 미리보기·렌더 | 캡처 4장 정상 |
| B15 렌더 960×540 | Workbench 0.4초, EEVEE 4.6초, Cycles CPU(16표본) 3.2초. `runs/B15-r-eevee.jpg`, `B15-r-cycles.jpg` |
| B15 추적 | `reject-batch hr=0x80004005 00000006 00000010` 8줄(원인 미확인) |

- 원인과 고침은 저장소 `PATCHES.md` P50 절: 큐브맵 밉을 층으로 붙인 프레임버퍼의 `glClear`가 "층 6개짜리 렌더"가 되는데 커널 드라이버는 층 1개만 받음 → OpenGL 드라이버가 층마다 지우게 함. 한 번의 거절이 드라이버를 실패 상태로 굳히던 것과 동시 할당 4,096칸 한도도 고침.
- 도구: `pull-image.sh <Windows 그림 경로> <로컬 jpg>`로 맥미니의 그림을 가져옵니다.
- baton: 2회차(P48)·3회차(P50) 모두 구현 1차례 + 검토 통과. 4회차(P49, D3D11 성능) 진행 중.

## 11. Blender 무거운 장면 (B16, 11-27 05:05~05:08, 판 2783)

결론: 136만 면 장면이 돌고 렌더도 끝나지만, **EEVEE 그림에 태양 그림자와 직사광이 없습니다**(Cycles CPU 기준 그림과 비교, `runs/B16-r-eevee.jpg` 대 `runs/B16-r-cycles.jpg`) [사실]. EEVEE의 그림자가 쓰는 "층에 한 번에 그리기"를 커널 드라이버가 아직 거절하는 것과 같은 뿌리로 봅니다 [가설]. 다음 OpenGL 과제 `BATON-TASK-P51-opengl-layered-render.md`.

장면: `src/bl_heavy.py` — 구·토러스·원숭이 36개(세분화 2단계), 재질 5종(무광, 금속, 유리, 발광 등), 태양, 하늘, 물체마다 회전 애니메이션. 평가된 면 1,366,273개.

| 항목 | 값 |
|---|---|
| 뷰포트 솔리드 (프레임/초) | 23.3 |
| 뷰포트 재질 미리보기 (프레임/초) | 9.5 |
| 뷰포트 렌더(EEVEE) (프레임/초) | 9.5 |
| EEVEE 렌더 960×540 (초) | 10.5 |
| Cycles CPU 32표본 960×540 (초) | 25.3 |

- 뷰포트 속도는 프레임마다 CPU에서 세분화를 다시 계산하는 장면이라 GPU만의 숫자가 아닙니다.
- 추적의 거절 줄 4개: `reject-screen-create … 00000fc5`, `… 00000fef`, `reject-wgl-resource … 00000d07 00000400`, `reject-batch … 00000005 00000005`(원인 미확인, P51에 포함).

## 12. Blender 5.0.1(ARM64) (B18, 11-27 05:10, 판 2783)

결론: 5.0.1도 강제 설정 없이 뜨고 뷰포트 4방식·Workbench(0.4초)·EEVEE(4.1초)·Cycles CPU(2.9초) 렌더가 끝까지 됩니다 [사실]. 공식 배포 zip, sha256 일치, `C:\NWOAS\apps\blender-5.0.1-windows-arm64`.
추적에 새 거절 줄: `reject-private-escape hr=0xd000009a` 16줄(+ 짝이 되는 `reject-batch 3 0x3f5` 16줄), `reject-batch 6 0x10` 8줄. 화면에 어떤 영향이 있는지는 미확인이며 P51에서 원인을 봅니다.

## 13. 판 2784(P49) 실기 — D3D11 성능 (11-27 06:05~06:30)

결론: **같은 조건에서 D3D11이 14.0 → 35.4 프레임/초(2.5배)** 가 됐습니다 [사실]. 프레임당 GPU 제출은 약 190 → 약 33번. GravityMark를 기본 조건(화면 정보 표시 켬)으로 돌리면 여전히 5.8인데, 그것은 통계 쿼리(그린 도형 수 세기)의 느린 경로 탓으로 따로 남았습니다(정보 표시만 꺼도 35.4) [사실: 측정, 원인 코드는 미확인].

| GravityMark 1.89 ARM64, 창 1280×720, 소행성 5만, `-vsync 0`, 추적 끔 | 점수 | 프레임/초 |
|---|---|---|
| D3D11, 판 2781, 정보 표시 켬 | 782 | 4.7 |
| D3D11, 판 2784, 정보 표시 켬 | 970 | 5.8 |
| D3D11, 판 2784, 정보 표시 끔, 고침 2개 끔 | 2,346 | 14.0 |
| D3D11, 판 2784, 정보 표시 끔(기본) | 5,916 | 35.4 |
| D3D12, 판 2784, 정보 표시 끔 | 10,327 | 61.8 (화면 출력 상한) |

- 원인(저장소 `PATCHES.md` P49 절): ① D3D11 컴퓨트 실행(Dispatch)마다 메모리 장벽을 불러 제출을 끊음 ② 버퍼 복사마다 제출하고 CPU가 GPU를 기다림. 둘 다 스위치(`APPLE_AGX_D3D11_DISPATCH_KEEP_BATCH`, `APPLE_AGX_D3D11_GPU_BUFFER_COPY`, 0이면 예전 동작)로 끌 수 있습니다.
- 2784는 P50(OpenGL) 위에 빌드돼 OpenGL 고침을 포함합니다. D3D 기본 시험 arm64·x64 45/45, Blender 4.5.9 시작도 다시 확인(아래 실행 기록).
- 다음 후보: 통계 쿼리 경로, 프레임마다 남은 기다림(`Sync writer due to: Unsynchronized CPU t…`, `Windows staging buf…`), 화면 출력 상한 60.

## 14. 판 2785(P51) 실기 (11-27 07:43~07:58)

결론: OpenGL 시험 14개가 전부 통과하고 Blender 5.0.1은 거절 0줄로 깨끗해졌습니다 [사실]. **EEVEE 그림자 누락의 원인은 "층에 한 번에 그리기"가 아니었습니다**(11장의 제 가설은 틀림: Blender 공식 소스상 EEVEE의 OpenGL 그림자는 `gl_Layer`를 쓰지 않음). 실제 원인은 Blender 안에서 512 MiB 그림자 아틀라스(1024×1024×128층) 할당이 메모리 부족으로 실패하는 것이며 [사실: 추적 원문 `reject-screen-create … 20000000 … 8007000e`], 시험 프로그램에서는 같은 크기가 할당됩니다. 다음 과제 P53(baton 6회차, 실기에서 그림자가 나올 때까지를 완료 기준으로 둠).

| 시험 | 결과 |
|---|---|
| `nwgl_probe --isolate` 14개 | 전부 PASS (층 그리기 8가지 6/6, 색 버퍼 0이 빈 그리기, 버퍼 2만 개 뒤 그리기, 512 MiB 할당, 8192 렌더). 남은 거절: 16384×16384 첨부 없는 렌더 1건 |
| B19 Blender 4.5.9 무거운 장면 | 2783과 같음: 512 MiB 할당 실패 4줄, EEVEE 그림자 없음. 솔리드 23.3 / EEVEE 9.4 프레임/초 |
| B21 Blender 5.0.1 기본 시험 | 전부 됨, 거절 0줄(2783 때 40줄) |
| D3D 기본 시험 | arm64·x64 45/45 |

- P51이 고친 것(저장소 `PATCHES.md` P51 절): 층 프레임버퍼에 그리기를 층마다 되풀이(셰이더 변형), 색 버퍼 0이 비고 뒤 칸이 붙은 그리기를 버리던 것(`reject-batch 6 0x10`), 할당 4096칸을 넘긴 뒤 제출이 거절되던 것.

## 15. 정정 — EEVEE 그림자는 정상이었음 (11-27 08:40~08:55, 판 2786)

결론: **11장·14장의 "EEVEE 그림에 태양 그림자와 직사광이 없다"는 제(지휘 세션) 잘못된 판단이었습니다.** 드라이버 결함이 아닙니다 [사실].

- 원인: 비교 장면(`src/bl_heavy.py`)의 하늘 텍스처에는 낮은 고도의 태양이 들어 있어 Cycles에서는 긴 그림자를 만들지만, EEVEE는 기본 설정에서 하늘 태양의 그림자를 만들지 않습니다. 두 엔진의 설정 차이를 드라이버 결함으로 읽었습니다.
- 확인 1: 작은 장면에서 태양·점·스폿·면 광원 각각의 EEVEE 그림자가 Cycles CPU 그림과 일치(`runs/B23-shadow-montage.jpg`, 윗줄 EEVEE·아랫줄 Cycles).
- 확인 2: 하늘을 단색으로 바꾸고 태양 등을 낮게 둔 136만 면 장면(`src/bl_heavy_nosky.py`)에서 EEVEE의 긴 그림자가 Cycles와 같은 방향·모양(`runs/B25-nosky-eevee.jpg` 대 `B25-nosky-cycles.jpg`). 남은 차이(유리 굴절, 발광 번짐)는 렌더 방식 차이.
- 확인 3: 풀 승인 여유분을 64 MiB로 낮춰 512 MiB 할당이 들어가게 해도 원래 장면의 EEVEE 그림은 같았음(실험 뒤 값 삭제, 다시 시작으로 원복).

그 과정에서 찾은 **실제 한계**는 그대로입니다: 뷰포트 3방식을 거친 뒤 렌더하면 Blender가 GPU 메모리 약 3.2 GiB를 쥐고 있어, 512 MiB 추가 요청이 풀 승인 한도(풀 4,096 MiB − 여유 256 = 3,840 MiB)를 12 MiB 넘겨 거절됩니다(풀 영수증 `reason=6 reserved_mib=3340 required_mib=3852`). Windows 메모리는 그때 4 GiB 넘게 남아 있었습니다. 풀 창(4 GiB 고정)을 키우는 것이 근본 해결이며 baton 6회차(P53)와 하이퍼바이저 쪽에서 준비합니다.

배운 것: 두 렌더 엔진의 그림 차이를 결함으로 판정하기 전에, 같은 광원만 있는 작은 장면으로 먼저 가른다.

## 16. Godot 4.7.2 엔진 (D1~D4, 11-27 08:54~09:00, 판 2786)

결론: **OpenGL 렌더러는 우리 드라이버에서 정상(초당 33프레임, 화면 맞음), D3D12 렌더러는 시작 직후 장치가 제거돼 실패**합니다 [사실]. D3D12 실패 자리는 볼륨(3D) 텍스처 생성이고, 드라이버가 거절 기록 없이 장치를 제거합니다. 다음 과제 `BATON-TASK-P54-d3d12-godot.md`.

공식 GitHub 배포(sha512 일치, 서명 Valid: Prehensile Tales B.V.), `C:\NWOAS\apps\godot`. 시험 프로젝트 `src/godot/`: 움직이는 메시 400개, 태양 + 그림자 있는 점 조명 6개, 1280×720, 12초, 수직 동기 끔.

| 실행 | 결과 | 프레임/초 |
|---|---|---|
| ARM64, OpenGL(우리 ICD, 4.6) | 정상, 캡처 `runs/D2-godot-arm64-opengl3.jpg` | 33.0 |
| ARM64, D3D12 forward_plus | `CreateResource failed 0x887a0005` 뒤 종료(0xC000001D) | — |
| ARM64, D3D12 mobile | 같은 실패 | — |
| x64(에뮬레이션), D3D12 mobile | 같은 실패(0xC0000005) | — |
| x64, OpenGL | Microsoft 호환 묶음(D3D12 위 OpenGL 4.2)으로 동작 | 10.8 |
| ARM64, Vulkan(호환 묶음의 D3D12 위 Vulkan) | 이미지 생성 실패(VkResult -2) 뒤 종료 | — |

- x64 프로그램에는 우리 OpenGL 드라이버(ARM64 전용)가 실리지 않아 Microsoft 묶음이 대신 받았습니다. x64·x86용 OpenGL 드라이버는 남은 과제입니다.
- D3D12 추적(`runs/D4-godot-trace-read-*.txt`): 첫 장치 제거 직전이 3D 텍스처(4×4, 형식 0x1b) 질의·생성 줄들이고 거절 줄이 없습니다.

## 17. 판 2787(P53) 실기 — Blender 큰 장면의 GPU 메모리 (11-27 09:19~09:45)

결론: 뷰포트 3방식을 거친 뒤 렌더하는 무거운 장면에서도 512 MiB 그림자 아틀라스가 **최종 할당됩니다** [사실]. 첫 시도는 풀 승인 한도에 걸리지만(필요 3,855 MiB > 한도 3,840 MiB), 지운 메모리를 즉시 반영하고 다시 시도하는 고침으로 들어갑니다. OpenGL 시험 15/15, Blender 4.5.9·5.0.1 기본 시험 거절 0줄, D3D 45/45. baton 6회차는 구현 3차례 + 검토 통과.

풀 한계 숫자(MiB, 풀 영수증과 구현 담당의 코드 조사):

| 항목 | 값 |
|---|---|
| 풀 창(하이퍼바이저, 지금 고정) | 4,096 |
| 승인 한도(풀 − 여유 256) | 3,840 |
| 하이퍼바이저 중개 표가 허용하는 구역 상한 | 4,352 |
| Windows 그래픽 메모리 정책(RAM의 50%)이 허용하는 구역 상한 | 6,415 |
| Blender 무거운 장면의 최고 사용 | 3,802 |

- 풀을 키우려면: 하이퍼바이저의 풀 창과 중개 표를 함께 키워야 하고, 기본 Windows 정책에서는 약 6,400 MiB가 상한, 8 GiB는 정책 값 변경 + 재부팅이 필요합니다. 커널 드라이버는 창 크기를 이미 읽어 따릅니다(변경 불필요).
- 정정(구현 담당): 1차에 적은 "남은 커밋 약 13 GiB"는 총 커밋 한도였고, 거절 순간 실제로 남은 커밋은 약 1.3 GiB, Blender의 사설 커밋은 약 6.3 GiB였습니다. 풀을 키우면 Windows 커밋(페이지 파일)이 다음 한도가 될 수 있습니다.
- 풀이 정말 모자랄 때는 16 MiB 이상 할당 거절마다 최대 1초 늦어집니다(`APPLE_AGX_ICD_ALLOC_RETRY_MS`로 조절).

## 18. 그 밖에 보인 것 (11-27 09:55~10:05, 판 2787) — 미해결

1. **쉬고 있을 때도 C: 디스크에 입출력이 계속됩니다** [사실]. 작업 통로가 쉬는 동안 따로 잰 값: 초당 600~760번, 약 5.5 MB/s, 캐시 데이터 비우기 초당 약 600~730번, System 프로세스 입출력 초당 약 143번, 물리 디스크 "쉬는 시간" 7~8%(작업 관리자에는 활성 96%로 보임). 같은 6초 동안 NTFS 변경 기록(USN)의 다음 번호는 그대로였습니다(바뀐 파일 0개). BitLocker 없음, 페이지 파일 사용 8 MB·페이지 입출력 0, 메모리 여유 9 GB. 원인 미확인 — 파일 수준이 아니라 그 아래에서 나는 활동으로 보이며 [가설], Windows 디스크 추적(wpr의 DiskIO)으로 따로 조사해야 합니다. SSD 수명과 디스크 응답에 영향이 있을 수 있습니다. 작업: `jobs/S2`~`S10`, 표본 스크립트 `src/usn_sample.ps1`.
2. **해상도가 1920×1080까지만** 나옵니다(콘치님 모니터는 32인치 4K). 화면 장치가 알려 온 모드는 45개(3840×2160@60 포함)인데, 하이퍼바이저의 모드 고르기(1920×1200 이하 우선, `m1n1-gpu-hv2/src/display.c:132`), 출력 서비스(1920×1080 고정, `:1083`·`:1403`), Windows 드라이버의 해상도 목록(1080 이하 8개)이 막고 있습니다 [사실: 부팅 기록과 코드]. 모니터 정보(EDID)를 Windows에 넘기는 일도 남았습니다.
3. Windows 시계가 맥북보다 약 6분 늦습니다(화면 09:51일 때 맥북 09:57) [사실, 원인 미확인].
4. Cinebench 2026의 "싱글 코어" 시험이 비활성인 것은 정상입니다(SMT가 없는 CPU에서는 Maxon이 비활성화). GPU 시험은 CUDA·HIP 전용이라 켜지지 않습니다.
5. 하이퍼바이저의 풀 창 확대판 g283A가 준비됐습니다(`gpupool-s283/README.md`, 빌드와 호스트 시험만). 실기는 콘치님이 집에 오신 뒤.

## 19. 작업 표시줄 멈춤과 쉬는 중 디스크 입출력 — 한 원인 (11-27 10:09~10:36, 판 2787)

결론: 18장의 1번(쉬는 중 디스크 입출력)과 3번("시계가 6분 늦다"고 잘못 읽은 것)은 **같은 사건**이었습니다. 콘치님이 "작업 표시줄이 9시 51분에서 멈췄다"고 알려 주셔서 드러났습니다. 탐색기의 D3D11 장치가 "자원 열기가 사용 중" 오류(`0x800700aa`)로 제거되고 새 장치도 같은 자리에서 다시 제거되는 고리가 초당 약 8번 돌았고, 그때마다 커널 드라이버의 레지스트리 기록·비우기가 디스크 입출력을 만들었습니다 [사실]. 탐색기를 다시 시작하자 작업 표시줄·CPU·디스크가 모두 정상으로 돌아왔습니다. 발단은 모릅니다(콘치님이 Cinebench를 돌리며 작업 관리자를 연 무렵).

자세한 관찰 표와 원문 목록: `ANALYSIS-taskbar-freeze-20261127.md`. 고치는 과제: `BATON-TASK-P56-d3d11-map-busy-device-loss.md`. 증거: 맥미니 `C:\NWOAS\apps\frozen-taskbar\`(explorer 전체 덤프 202 MB, UMD 기록 16 MiB).

정정: 10:09에 "이번 부팅에 GPU 오류·초기화 기록이 있다"고 한 것은 11-20의 옛 영수증을 잘못 읽은 것이었습니다(드라이버가 부팅 때 지우지 않음).

## 20. 판 2788(P54 1차) 실기와 작업 표시줄 문제 재현 (11-27 11:00~11:45)

| 항목 | 결과 |
|---|---|
| Godot 4.7.2 D3D12(ARM64 forward_plus / mobile, x64 mobile) | 12초 끝까지 돎, 장치 제거 없음, 13.2 / 17.8 / 11.9 프레임/초. **그러나 화면은 배경색만**(그리기 호출은 모두 받아들여졌는데 보이지 않음, `runs/D6-godot-arm64-d3d12-fp.jpg`) — baton 7회차 2차로 넘김 |
| D3D12 Godot 시작 순서 시험 | 32/33(남은 것: 배치 1D 텍스처의 크기 질의 값) |
| 기본 시험 | D3D arm64·x64 45/45, Blender 4.5.9 정상, GravityMark D3D12 60.8 프레임/초 |
| 작업 표시줄 문제 재현(T1) | Cinebench + 작업 관리자 여닫기 90초에 explorer 장치 제거 4번(`reject-flush-retire 0x800700aa` 1단계 → `reject-seterror fn=ResourceMap`), 이번엔 매번 회복. 재현 방법을 P56 과제에 넣음 |

## 21. 모니터 전원을 껐다 켜면 화면이 안 들어옴 (2026-11-27 20:27, 콘치님 보고) [사실 + 임시 복구]

- 증상: 모니터(32인치 4K, HDMI) 전원을 껐다 켜면 신호 없음. 낮(15:38)에도 같았던 것으로 보임(그때는 마침 재시작 중이라 가려짐).
- 관찰: 그 시각 `.vuart`에 `NWOAS-DCP-S254` 줄이 0개 — 하이퍼바이저의 다시 연결 감시(`display.c` S254: 1초마다 GET_HPD, HPD 낮음→높음 또는 타이밍 수 변화)가 아무 변화도 못 봄. 즉 이 모니터는 전원을 꺼도 DCP가 보는 HPD·모드 수가 그대로임.
- 임시 복구(확인됨): Windows가 화면을 껐다 켜면(KMD SET_POWER off → on) 하이퍼바이저가 모드 설정을 다시 함. 작업 `jobs/M3-display-cycle.cmd`(사용자 세션에서 SC_MONITORPOWER 2)로 끄고, 콘치님이 Shift를 눌러 켜지자 `display power on requested` → `modeset 1920x1080` → 화면 복귀.
- 남은 일(근본): 모니터 전원 복귀를 알아챌 신호 찾기(DCP의 다른 상태, HDMI 링크 상태, 주기적 확인 등) — 미착수.

## 22. 판 2795(진단 판)에서 기본 시험 유지 확인 (2026-11-27 21:10~21:25) [사실]

| 시험 | 결과 | 원문 |
|---|---|---|
| GravityMark 1.89 ARM64 D3D11 `-info 0` | 5,993점, 35.9 프레임/초 | `runs/H10-gm-d3d11-noinfo-*.txt`(최신) |
| GravityMark D3D12 `-info 0` | 10,060점, 60.2 프레임/초 | `runs/H13-gm-d3d12-2788-*.txt`(최신) |
| Blender 5.0.1 방식 전환 + Workbench/EEVEE/Cycles | 전부 ok, `REJECTLINES 34` | `runs/B27-blender5-modes-2787-*.txt`(최신) |
| nwgpuprobe18 d3d12 (A4) | clear_readback·compute PASS, 512 MiB 버퍼 ok | `runs/A4-d3d12-plain-*.txt`(최신) |

## 23. Godot D3D12 빈 화면 좁히기 요약 (자세한 것은 `port-j274/gpu/driver-p15/P54-HW-RESULTS.md` 1~9차)

- Godot 시험 장면을 `NWGD_SCENE` 환경 변수로 단계화(`src/godot/main.gd`, 원래 장면 사본 `main-full-20261127.gd`): 0 = 2D만(그려짐), 2 = 상자 하나(안 그려짐), 10~18 = 재질·카메라·인덱스 변형(전부 안 그려짐).
- 상자 하나 장면에서 VS·PS를 통째로 단색 셰이더로 바꾸면(DIAG 0x1c5) 화면 전체가 자홍 — 그리기 경로는 정상. Godot 3D VS를 그대로 두면 위치를 덮어써도 빈 화면.
- 그려지는 VS는 묶인 텍스처 0~2개, 안 그려지는 3D VS 넷만 11개(가설: VS 텍스처 여러 개 처리).

## 24. 남은 일에 추가 (2026-11-27 콘치님 보고)

- **작업 관리자의 GPU "3D" 사용률이 계속 0%.** [가설] 제출이 KMD의 전용 escape 통로로 가서 VidSch가 노드 실행 시간을 모름. 확인할 것: KMD의 `DxgkDdiSubmitCommand`/`QueryStatistics`·노드 수·엔진 정보 보고 경로, 작업 관리자가 읽는 카운터(GPU Engine `Utilization Percentage`)가 무엇으로 채워지는지. 과제 미작성.
- 모니터 전원 껐다 켜기(21장) — g285A가 기록 중.

## 25. 판 2796: Godot D3D12 forward_plus가 그려짐 (2026-11-27 21:50~22:20) [사실]

- 원인(구현 담당의 코드 풀이, 실기로 확인): DXIL 경로에서 셰이더가 선언만 하고 안 읽는 텍스처 칸이 빠지면서 남은 텍스처 수가 줄고, Asahi가 텍스처 색인을 그 수로 잘라 Godot 3D 정점 셰이더가 엉뚱한 버퍼(칸 1)를 읽었음. 고침 = 빈 칸을 자리 채움으로 메움. **`APPLE_AGX_DXIL_TEXTURE_GAPS=0`(고침 끔)으로 돌리면 다시 빈 화면(4,334바이트)** — 고침이 원인을 맞혔다는 실기 증거.
- 400개 장면: ARM64 forward_plus 11.5프레임/초(캡처 443,090바이트, 그림 `runs/D29-2796-scene9-d3d12.jpg`), **x64(에뮬레이션) forward_plus 7.6프레임/초(442,831바이트)**. OpenGL 33.
- mobile 방식의 3D는 여전히 빈 화면. 원래 장면에서 점 조명 6개의 빛이 빠짐.
- 장면 23(그림자 켠 스포트 조명)에서 장치 제거: 직전 줄 `measure-d3d12-clear-rect hr=0x80004001 … 00000800 00000000 00000c00 00000400 00001000 00001000` → `reject-d3d12-device-error hr=0x80004001 0000001f 80004001 00000001 00000047 …`. 사각형을 지정한 깊이 지우기(그림자 아틀라스 칸)가 미구현. 원문 `runs/D34-23-*.txt`.
- 조명 단계 장면: `NWGD_SCENE` 20(점 조명), 21(+그림자), 22(스포트), 23(+그림자), 24(태양 그림자 + 점 조명).
