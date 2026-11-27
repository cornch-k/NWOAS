# baton 과제 P54 — D3D12: Godot 4.7 엔진이 시작하면 장치가 제거되는 문제 (실기에서 Godot D3D12가 돌 때까지)

이 문서가 과제 전문입니다. 작업 저장소는 `~/Desktop/DEV/NWOAS/port-j274/gpu/driver-p15`(원격 없음)입니다.
먼저 그 저장소의 `BATON-TASK-P47-opengl-icd.md`의 "빌드 환경"과 "지킬 것"을 읽으십시오. **그 규칙이 이 과제에도 그대로 적용됩니다**(맥미니 건드리지 않기, 푸시·원격 금지, 기존 폴더·파일 삭제 금지, kill 금지, VM 빌드는 한 번에 하나·시간 제한, 빌드 성공을 동작 성공으로 적지 않기, AI 도구 이름 넣지 않기). `PATCHES.md`의 최신 절들의 빌드 방법을 따르고, 판 번호는 마지막 판 + 1부터(차례마다 새 판), 패치 이름은 P54입니다.

## 실기에서 확인된 사실 (2026-11-27, 맥미니 M1, 드라이버 30.0.2786.0)

원문: `~/Desktop/DEV/NWOAS/nwoas_scripts/apps-s282/README.md` 16장, `runs/D2-godot-*.txt`, `runs/D3-*.txt`, `runs/D4-*.txt`(읽기만).

1. Godot 4.7.2 공식 배포(ARM64·x64, 서명 Valid)로 작은 시험 프로젝트(`apps-s282/src/godot/`: 움직이는 메시 400개, 태양 + 그림자 있는 점 조명 6개, 12초)를 실행:

| 실행 | 결과 |
|---|---|
| ARM64, `--rendering-driver opengl3`(우리 OpenGL ICD) | 정상, 33.0 프레임/초, 화면 맞음 |
| ARM64, `--rendering-driver d3d12 --rendering-method forward_plus` | `ERROR: CreateResource failed with error 0x887a0005`가 줄줄이 나온 뒤 종료 코드 0xC000001D |
| ARM64, d3d12 + `mobile` | 같은 실패 |
| x64(에뮬레이션), d3d12 + `mobile` | 같은 실패, 종료 코드 0xC0000005 |
| ARM64, `vulkan`(Microsoft 호환 묶음의 D3D12 위 Vulkan) | `Couldn't create Vulkan image … (VkResult error -2)` 뒤 종료 |
| x64, `opengl3` | Microsoft 호환 묶음(D3D12 위 OpenGL 4.2)으로 10.8 프레임/초 — 우리 D3D12 위에서 동작 |

2. D3D12 forward_plus 실행의 UMD 추적(거절·측정 줄만, 670줄): 첫 `reject-cxx-throw`(D3D12Core가 0x887a0005를 던짐)는 436번째 줄이고, 그 앞에 실패 hr이 찍힌 줄은 `measure-d3d12-rtv hr=0x80004001 00000001 0000003e 00000003`(자원 없는 뷰 영수증) 하나뿐입니다. 던지기 직전 14줄은 `measure-d3d12-volume-query-input/-output` 여섯 쌍(입력 `00000004 00000004 00000000 00000004 00000004 00000001 0000001b 00000001 …`)과 `measure-d3d12-heap-sizes … 00000001 00000004 00000004 00000115 00000000`, `measure-d3d12-create-heap-resource … 00000001 00000004 00000004 00000115 00000002`입니다. **즉 4×4(×4?) 볼륨(3D) 텍스처를 만드는 자리에서, 거절 영수증 없이 장치가 제거됩니다.**
3. 이미 알려진 것: 16384×16384 렌더 타깃을 만들면 `reject-primary hr=0x80070057` → `runtime-set-error hr=0x8007000e`로 장치가 제거됩니다(`render-admission/umd/src/umd.c:860` 경로, README 2·3장). 앞선 분석이 짚은 "영수증 없이 pfnSetErrorCb를 부르는 경로": `drivers/apple-agx/d3d12/agx_d3d12_ddi.cpp` 1200~1523, 2063, 7702 근처(판이 바뀌어 줄 번호는 다를 수 있음).

## 할 일

A. **장치를 제거시키는 모든 경로에 영수증을 답니다.** D3D12 UMD가 `pfnSetErrorCb`(또는 그에 준하는 것)를 부르는 모든 자리에 `reject-d3d12-device-error {자리 번호, hr, 관련 값}` 영수증을 넣어, 다음부터는 추적 한 줄로 원인 자리를 알 수 있게 합니다.
B. **볼륨(3D) 텍스처 경로의 결함을 코드로 찾아 고칩니다**(위 2의 값으로 재현 조건을 풀고: 형식 0x1b, 4×4, 플래그 0x115가 무엇인지). Godot의 D3D12 드라이버가 시작 때 만드는 자원(공식 소스 `drivers/d3d12/rendering_device_driver_d3d12.cpp` — VM에서 원문을 받아 읽어도 됨)을 따라가며, 3D 텍스처·큐브맵·배열·밉·MSAA·BC 압축·R11G11B10·깊이 형식, placed/committed/reserved 자원, 디스크립터 힙, 루트 시그니처 1.1, `CreateCommandList1`, `EnhancedBarriers`(쓰는지 확인) 등 Godot이 요구하는 것 가운데 우리 UMD가 거절·미구현(`AGX_REJECT`)인 것을 표로 만들고 차례로 메웁니다.
C. **16384×16384 렌더 타깃**: 장치를 제거하지 말고, 받아들일 수 있으면 받아들이고(풀 크기 안에서), 아니면 그 생성만 실패(E_OUTOFMEMORY)로 돌려주게 합니다.
D. **시험 프로그램**: Godot 시작 순서를 재현하는 D3D12 시험(ARM64·x64 exe, 새 폴더 `nwoas-tests/p54-d3d12-godotinit/`): 위 B의 자원들을 Godot과 같은 서술자로 만들고, 3D 텍스처에 쓰고 읽고, 간단한 그리기·컴퓨트까지. 단계마다 `GetDeviceRemovedReason`을 찍고 `result=PASS|FAIL`. VM에서는 WARP로 PASS 확인.
E. **패키지·기록**: 차례마다 새 판(8개 파일), `PATCHES.md` P54 절, `P54-driver.diff`, `P54-HW-REQUEST.md`(지휘 세션이 돌릴 것: 시험 프로그램, Godot ARM64·x64의 d3d12 forward_plus·mobile, 그리고 `APPLE_AGX_UMD_REFUSALS_ONLY=1` 추적에서 볼 줄).

## 끝났다는 기준 (실기 결과로 판정)

**이 과제는 빌드만으로 끝나지 않습니다.** 지휘 세션이 실기 결과를 `P54-HW-RESULTS.md`에 적습니다. 그 파일에 아래가 기록돼 있어야 끝이며, 아니면 검토자는 실기 결과에 따라 다음 고침을 지시해야 합니다(결과 파일이 아직 없으면 "지금 판을 빌드까지 마치고 요청서를 쓴 뒤 차례를 넘기라").

1. Godot 4.7.2 ARM64가 `d3d12` + `forward_plus`와 `mobile`로 12초 시험을 끝까지 돌고(`NWGD frames=… fps=…` 줄), 화면 캡처가 OpenGL 실행의 그림과 같은 장면이라고 지휘 세션이 적음. x64(에뮬레이션)도 `d3d12`로 돎.
2. 그 실행의 추적에 `reject-d3d12-device-error` 0줄, 장치 제거 없음.
3. D3D 기본 시험(`nwgpuprobe18 tex ui interop present`, arm64·x64 45/45)과 GravityMark D3D12 유지, Blender 4.5.9 기본 시험 유지.
4. 저장소: `PATCHES.md` P54 절(원인과 근거 파일:줄, Godot 요구 표), `P54-driver.diff`, 작업 트리 깨끗.
