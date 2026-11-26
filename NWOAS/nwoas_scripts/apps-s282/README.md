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
