# P54 실기 요청서 (판 2788) — Godot 4.7.2 D3D12가 시작하면 장치가 제거되는 문제

**순서:** 0 준비 → 1 설치 확인 → **2 시험 프로그램 G1(arm64·x64)** → **3 Godot G2~G5** → 5 기본 시험(D3D 45/45, A4 평범한 d3d12, GravityMark D3D12, Blender 4.5.9) → 6 G6(선택, 맨 마지막: 풀을 채우는 `--oom-rt`).

결론: **2786에서 Godot가 장치를 잃은 원인은 코드로 확정했고 고쳤습니다: Godot의 할당기가 기본 3D 텍스처(4×4×4)를 힙 안에 배치했는데, 우리 UMD가 배치 3D 텍스처를 영수증 없이 거절했고(`E_NOTIMPL`), 런타임이 그것을 장치 제거로 바꿨습니다.** 2788은 배치 1D·3D 텍스처를 받아들이고, 장치를 제거시키는 모든 자리에 `reject-d3d12-device-error` 한 줄을 남깁니다. 16384² 렌더 타깃은 이제 장치를 제거하지 않고 만들어지거나 `E_OUTOFMEMORY`로만 실패합니다. **Godot가 3D 텍스처 다음 단계(셰이더·PSO·그리기)를 지나는지는 이 실기가 처음 봅니다.** 그래서 이번에는 발췌가 아니라 **추적 파일 전체를 `runs/`에 저장**해 주십시오(다음 막힘이 어디든 한 차례에 고치기 위해). 모든 것은 [빌드만, 실기 전]입니다.

결과는 `P54-HW-RESULTS.md`에 원문 그대로(줄 자르지 않고) 적어 주십시오.

## 0. 준비

- 패키지: `vm-share/media/nwoas/out/j274-full-20261127-1040-p54/package/` (8개 파일, DriverVer 30.0.2788.0). 설치 방법은 2787과 같습니다. **같은 날의 `j274-full-20261127-1012-p54`·`-1023-p54` 폴더는 앞선 시도이니 쓰지 마십시오.**
- 시험 프로그램: 같은 결과물 폴더 맨 위의 `nwd3d12_godotinit-arm64.exe`, `nwd3d12_godotinit-x64.exe` (소스 `source/nwd3d12_godotinit/`). 예: `C:\NWOAS\apps\p54\`.
- Godot: `C:\NWOAS\apps\godot`의 4.7.2 공식 배포(ARM64·x64)와 `apps-s282/src/godot/` 시험 프로젝트(D2와 같은 것, 12초).
- 모든 실행은 로그인한 사용자 세션에서 합니다. 추적은 `APPLE_AGX_UMD_REFUSALS_ONLY=1`, `APPLE_AGX_UMD_TRACE_FILE=<파일>`(돌리기 전에 같은 이름의 옛 파일을 지움). `APPLE_AGX_D3D12_*`, `MESA_*_OVERRIDE`는 환경에 없어야 합니다.

## 1. 설치 확인

| 볼 것 | 통과 |
|---|---|
| 드라이버 판 | `30.0.2788.0` |
| 설치된 `AppleAgxRenderAdmissionUmdArm64.dll`·`UmdX64.dll`의 sha256 | `PATCHES.md` P54 절 표의 값 |
| 바탕화면, Edge | 2787과 같음 |

## 2. G1 — 시험 프로그램 (Godot 시작 순서 재현, 33단계)

```
set APPLE_AGX_UMD_REFUSALS_ONLY=1
set APPLE_AGX_UMD_TRACE_FILE=C:\NWOAS\apps\p54\g1-arm64-trace.log
C:\NWOAS\apps\p54\nwd3d12_godotinit-arm64.exe --timeout 180 > C:\NWOAS\apps\p54\g1-arm64.txt 2>&1
set APPLE_AGX_UMD_TRACE_FILE=C:\NWOAS\apps\p54\g1-x64-trace.log
C:\NWOAS\apps\p54\nwd3d12_godotinit-x64.exe --timeout 180 > C:\NWOAS\apps\p54\g1-x64.txt 2>&1
```

출력 전문과 추적 파일 전문을 `runs/`에 저장해 주십시오.

| 단계 | 통과 줄 | 무엇을 보는가 |
|---|---|---|
| `caps` | `result=PASS`, 값 전부 | `fl` `sm` `binding_tier` `tiled_tier` `heap_tier` `enhanced_barriers` `relaxed_casting` `rs` — Godot가 고르는 경로(Enhanced barriers 1이면 Godot는 `CreateResource3`·`Barrier` 경로) |
| `heaps` | `uav_atomics=0x00000000` | Godot의 UAV 텍스처 힙 플래그 `ALLOW_SHADER_ATOMICS` |
| `placed-3d` | **`result=PASS`** | **2786에서 장치를 잃은 바로 그 자원** |
| `placed-*` 19개 | 모두 PASS | 2D·깊이·큐브·밉·BC·R11G11B10·RGBA16F·D32·D24S8·1D·UAV 3D·RGBA8 렌더 타깃 |
| `committed-3d`, `reserved-2d`, `views` | PASS | |
| `copy-3d`, `copy-2d` | `bad=0` | 배치 3D 텍스처에 쓰고 다시 읽기 |
| `draw` | `pso=stream bad=0` | 루트 시그니처 1.1 + Godot처럼 파이프라인 상태 스트림으로 만든 PSO + 3D 텍스처 샘플링 |
| `compute` | `bad=0` | `RWTexture3D` 쓰기 |
| `big-rt` | `hr=0x00000000`(만들어짐) 또는 `hr=0x8007000e`, 둘 다 PASS. **`removed=0x00000000`** | 과제 C. `0x8007000e`이면 위 G6 표의 "함께 나오는 줄"이 나오며 실패가 아님 |
| `list1` | PASS | |
| `placed-msaa4-rgba8`, `msaa4-clear` (맨 끝) | PASS 또는 `skipped=1`(4x를 알리지 않을 때) | MSAA 4x 배치; 앞 단계를 가리지 않게 마지막. VM의 Parallels 드라이버는 여기서 장치를 잃었습니다 |
| 끝 | `NWGI summary passed=33 failed=0 removed=0x00000000 result=PASS` | |
| 추적 | **`reject-d3d12-device-error` 0줄** | 아래 4의 풀이표 |

VM(WARP)에서는 arm64·x64 모두 33/33 PASS였습니다(`build-logs/p54-probe-vm-warp.txt`). VM에는 우리 드라이버가 없으므로 이것은 시험 프로그램 자체가 맞다는 확인뿐입니다. 한 단계에서 장치가 제거되면 그 뒤 단계는 모두 FAIL로 나오니, **처음 FAIL인 단계와 그때의 추적 줄**이 중요합니다.

## 3. G2~G5 — Godot 4.7.2 (D2와 같은 시험 프로젝트, 12초)

| 실행 | 명령(D2와 같은 실행기, 렌더러 인자만) | 추적 파일 |
|---|---|---|
| G2 | ARM64 `--rendering-driver d3d12 --rendering-method forward_plus` | `g2-trace.log` |
| G3 | ARM64 `--rendering-driver d3d12 --rendering-method mobile` | `g3-trace.log` |
| G4 | x64 `--rendering-driver d3d12 --rendering-method mobile` | `g4-trace.log` |
| G5 | x64 `--rendering-driver d3d12 --rendering-method forward_plus` | `g5-trace.log` |

각 실행마다 `APPLE_AGX_UMD_REFUSALS_ONLY=1`과 위 추적 파일, D2처럼 `NWGD_SHOT`으로 6초 화면 캡처를 받아 주십시오. 저장할 것: **Godot 출력 전문, 추적 파일 전문, 캡처**(`runs/G2-*.txt` 등).

| 볼 것 | 통과 (과제 끝 기준) |
|---|---|
| Godot 출력 | `NWGD driver=D3D12 ...` 줄과 `NWGD frames=… seconds=… fps=…` 줄, `ERROR:` 없음 |
| 캡처 | D2 OpenGL 실행의 그림(`runs/D2-godot-arm64-opengl3.jpg`)과 같은 장면(메시 400개, 그림자) — 지휘 세션이 판정 |
| 추적 | `reject-d3d12-device-error` 0줄, `reject-cxx-throw` 0줄 |

끝까지 돌지 않으면 그것이 이번 판의 다음 막힘입니다. 그 경우 같은 실행을 Godot `--verbose`를 더해 한 번 더 돌린 출력 전문도 부탁드립니다. **그 실행의 추적 파일 전문**이 있으면 다음 차례가 원인 자리를 바로 찾습니다. 특히 아래 줄의 원문 전부:

## 4. 추적에서 볼 줄 (`APPLE_AGX_UMD_REFUSALS_ONLY=1`에서도 모두 기록됨: `reject-`·`measure-` 이름, `umd_runtime_device.c` 308~310·454~459)

| 줄 | 뜻 | 칸 (`qpc=` 뒤, 0부터) |
|---|---|---|
| `reject-d3d12-device-error` | **장치를 제거시키는(또는 목록을 실패시키는) 자리** | 0 자리 번호(`PATCHES.md` P54 B의 표), 1 hr, 2~4 자리별 값, 5 호출 자리(이 판 DLL 안 위치, 결과물 `symbols/`의 링크 맵·PDB로 함수를 찾음; 자리 50은 배치 값), 6 몇 번째 |
| `reject-d3d12-create-resource` | 힙·자원 생성 실패 하나 | 0 종류(0 힙, 1 커밋, 2 배치, 3 예약), 1 hr, 2 잡힌 소유자 오류, 3 형(2 1D, 3 2D, 4 3D), 4 너비, 5 높이, 6 깊이·층, 7 밉, 8 DXGI 형식, 9 표본, 10 플래그, 11 배치, 12 힙 플래그, 13 CPU 페이지, 14 힙 크기>>16, 15 잡힌 오류의 호출 자리 |
| `reject-d3d12-ddi-failure` | 실패한 HRESULT DDI 하나(장치 제거일 수도 아닐 수도) | 0 표 종류, 1 표 안 위치, 2 표 크기, 3 hr, 4 진입점 위치, 5 몇 번째 |
| `reject-d3d12-replay-list-error` | 재생 중 목록 오류(런타임에 가지 않음) | device-error와 같음 |
| `runtime-set-error`, `reject-primary` | D3D10/11 공유 코드의 오류 콜백(D3D12에서는 자리 30으로도 나옴) | |
| `measure-d3d12-rejected` | 미구현 DDI | 표, 위치 |
| `reject-cxx-throw` | 런타임이 던진 예외(장치 제거 뒤에 나옴) | |
| 개수 | `reject-`로 시작하는 줄 수(이름별) | |

## 5. 기본 시험 유지

기본 시험과 Edge도 `APPLE_AGX_UMD_REFUSALS_ONLY=1` 추적을 켜고, `reject-d3d12-create-resource`·`reject-d3d12-ddi-failure`·`reject-d3d12-device-error` 줄이 있으면 원문 전부를 적어 주십시오. 이번 판은 힙·커밋·예약 자원의 생성 실패를 `E_OUTOFMEMORY`로 바꿔 돌려주는데, 그것이 원래 되던 프로그램에 닿았는지는 이 줄(둘째 칸 = 바꾸기 전 hr)로만 보입니다. 과제 끝 기준 2가 세는 것은 `reject-d3d12-device-error`뿐입니다.

| 시험 | 통과 |
|---|---|
| `nwgpuprobe18 tex ui interop present` arm64·x64 | 각 45/45, `d3d12 end removed_reason=0` |
| A4 평범한 `d3d12` 시험 | **`committed_texture rgba8=16384x16384 rt=1`이 `hr=0x00000000` 또는 `0x8007000e`**, 그 뒤 `clear_readback`·`compute`가 장치 제거 없이 진행, `d3d12 end removed_reason=0` (2786: `0x887a0005` → `0x887a0020`) |
| GravityMark 1.89 D3D12 | 8장의 2781 값 수준, 장치 제거 없음 |
| Blender 4.5.9 기본 시험 | 2787과 같음(거절 0줄) |

시험 프로그램 판정에 영향이 있는지 확인한 것: 이번 판은 힙·커밋·예약 자원 생성이 실패하면 `E_OUTOFMEMORY`를 돌려줍니다(전에는 `E_NOTIMPL`·`E_INVALIDARG`가 그대로 갔음). 지휘 세션 시험 `nwgpuprobe`(`nwoas_scripts/gpucov/probe/`, 읽기만)에서 생성 HRESULT 값을 판정에 쓰는 곳은 찾지 못했습니다(`d3d12 heap_summary … first_fail_hr`는 찍기만 함; 그 `default_all_needs_heap_tier2`의 `0x80070057`이 런타임에서 왔는지 DDI에서 왔는지는 [미확인], DDI였다면 `0x8007000e`로 바뀜).

## 6. G6 — 선택, 맨 마지막에: 16384² 렌더 타깃이 모자랄 때의 거절

`big-rt`는 1 GiB 하나가 풀에 들어가면 만들어지고 끝나서, "못 받으면 그 생성만 `E_OUTOFMEMORY`" 갈래를 지나지 않습니다. 그 갈래는 아래 한 번으로 봅니다. **잠깐 GPU 풀(승인 한도 3,840 MiB)을 채우므로** 다른 시험이 다 끝난 뒤, 다른 GPU 프로그램 없이 돌려 주십시오.

```
set APPLE_AGX_UMD_REFUSALS_ONLY=1
set APPLE_AGX_UMD_TRACE_FILE=C:\NWOAS\apps\p54\g6-trace.log
C:\NWOAS\apps\p54\nwd3d12_godotinit-arm64.exe --oom-rt --timeout 300 > C:\NWOAS\apps\p54\g6.txt 2>&1
```

| 볼 것 | 통과 |
|---|---|
| `NWGI step=oom-rt` | `result=PASS`: `refused=1`이면 `hr=0x8007000e`, `removed_at_refusal=0x00000000`, `after=0x00000000`. 예상 `made_gib`는 3 정도 [계산: 한도 3,840 MiB에서 다른 프로세스 몫을 뺀 양] |
| 추적 | `reject-d3d12-device-error` 0줄. 깨끗한 거절 한 번에 함께 나오는 줄(실패가 아님): `reject-d3d12-create-resource`(종류 1, 둘째 칸 = 바꾸기 전 hr), 같은 실패의 `reject-d3d12-ddi-failure`(감싼 진입점), winsys의 `reject-screen-create`·`reject-batch`(종류 5). 이 줄들 원문 전부를 적어 주십시오 |
| 그 뒤 | 바탕화면·Edge가 정상(풀이 비워졌는지) |

