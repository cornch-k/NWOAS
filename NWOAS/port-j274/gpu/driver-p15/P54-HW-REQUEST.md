# P54 실기 요청서 — 차례 11 (판 2798): 배열 텍스처 읽기 보기 고침(mobile 3D), 속도 고침 둘

**순서:** 0 준비 → 1 설치 확인 → **2 M mobile 상자 하나 장면** → **3 S forward_plus 장면 9 속도(스위치 켬·끔)** → 4 G2·G3 정식(arm64·x64) → 5 G1 시험 프로그램(105단계) → 6 기본 시험 → 7 거절 줄 세기 → 8 `APPLE_AGX_DXIL_TEXTURE_GAPS=0` 비교.

결론 (`PATCHES.md` P54 차례 11):
- **mobile 3D가 비던 원인을 고쳤습니다.**
  - 원인: 셰이더가 `Texture2DArray`로 읽는 층 하나짜리 텍스처를 2D 보기로 묶었습니다.
  - 2797 G1의 `x-sm6-tonemap-*-2da-*` FAIL 셋이 이것입니다.
  - 이제 보기 대상이 셰이더를 따릅니다.
- 속도 고침이 둘 있습니다(기본 켬).
  - 큐 GPU 대기: 실행마다 CPU가 GPU 끝을 기다리지 않음.
  - 그리기 사이 샘플러 보기 재사용.
- 큐 GPU 대기는 **처음 실기에 켜는 경로**입니다. 그래서 아래 모든 시험이 이것을 켠 상태로 정확성을 함께 봅니다.

모든 것은 [빌드만, 실기 전]입니다. 결과는 `P54-HW-RESULTS.md`에 원문 그대로 적어 주십시오.

## 0. 준비

- 패키지: `vm-share/media/nwoas/out/j274-full-20261127-2343-p54/package/` (8개 파일, DriverVer 30.0.2798.0). 설치 방법은 2797과 같습니다.
- 배달 목록: 같은 폴더의 `delivery-p54.json`(패키지 8개 + `nwd3d12_godotinit-arm64.exe`·`-x64.exe`).
- 추적은 `APPLE_AGX_UMD_REFUSALS_ONLY=1`, `APPLE_AGX_UMD_TRACE_FILE=<파일>`입니다.
- 각 실행 밖에서는 `APPLE_AGX_D3D12_*`·`APPLE_AGX_DXIL_*`·`NWGI_DIAG_SWAP`이 환경에 없어야 합니다.

새 끄기 스위치(각각 `=0`이면 2797 동작):

| 스위치 | 끄면 |
|---|---|
| `APPLE_AGX_D3D12_SRV_VIEW_FORM` | 보기 대상이 자원을 따름(mobile 빈 화면이 돌아와야 함) |
| `APPLE_AGX_D3D12_GPU_WAIT` | 실행마다 CPU가 GPU 끝을 기다림 |
| `APPLE_AGX_D3D12_VIEW_CACHE` | 그리기마다 보기를 새로 만듦 |

## 1. 설치 확인

| 볼 것 | 통과 |
|---|---|
| 드라이버 판 | `30.0.2798.0` |
| 설치된 `AppleAgxRenderAdmissionUmdArm64.dll`·`UmdX64.dll`의 sha256 | `PATCHES.md` P54 차례 11 빌드 기록 표의 값 |
| 바탕화면, Edge | 2797과 같음 |

## 2. M — mobile 상자 하나 장면 (Godot ARM64 d3d12 `--rendering-method mobile`, `NWGD_SCENE=2`, 8초)

| 실행 | 환경 변수 | 볼 것 | 맞으면 |
|---|---|---|---|
| M0 | 없음 | 캡처 크기, 화면 | 4,334바이트가 아님, 초록 상자가 보임 |
| M2 | `APPLE_AGX_D3D12_DIAG=0x100`, `APPLE_AGX_D3D12_DIAG_TAG=fb8223ee` | `measure-d3d12-rt-average` 줄 | 칸 12(다른 화소 수)가 0이 아님(2797은 0) |
| M5 | `APPLE_AGX_D3D12_SRV_VIEW_FORM=0` | 캡처 크기 | 4,334바이트(고침을 끄면 다시 빔 = 차이가 이 고침 때문) |
| M9 | 없음, `NWGD_SCENE=9` | 프레임/초, 캡처, 화면 | 400개 물체가 보임 |

x64 Godot로 M0·M9를 한 번씩 더 돌려 주십시오. `reject-` 줄은 모든 실행에서 받습니다.

## 3. S — forward_plus 장면 9 속도 (Godot ARM64 d3d12 forward_plus, `NWGD_SCENE=9`, 8초, 진단 없음)

| 실행 | 환경 변수 | 받을 것 |
|---|---|---|
| S1 | 없음(둘 다 켬) | 프레임/초, 캡처 크기, 화면(그림이 2797 `runs/D29-2797-scene9-d3d12.jpg`와 같은지) |
| S2 | `APPLE_AGX_D3D12_GPU_WAIT=0` | 프레임/초 |
| S3 | `APPLE_AGX_D3D12_VIEW_CACHE=0` | 프레임/초 |
| S4 | 둘 다 `=0` | 프레임/초(2797의 12.1과 비교) |
| S5 | `NWGD_SCENE=5`(400개, 그림자 없음), 없음 / 둘 다 `=0` | 프레임/초 둘(2797 44.5) |

S1에서는 전체 추적(`APPLE_AGX_UMD_TRACE_FILE`, `REFUSALS_ONLY` 없이)도 한 번 켜 주십시오. 받을 것:
- 마지막 1초의 `measure-d3d12-owner-time`, `measure-d3d12-execute`, `measure-d3d12-view-cache`, `measure-d3d12-queue-wait` 줄.
- 프로세스 첫 `measure-d3d12-queue-sync` 줄. `00000001 00000001`이면 GPU 대기가 켜진 것입니다.

## 4. G2·G3 — Godot 정식 (D2와 같은 시험 프로젝트, 12초, 진단 없음)

| 실행 | Godot | 렌더러 | 볼 것 |
|---|---|---|---|
| G2 | ARM64 | `d3d12` `forward_plus` | `NWGD frames=…`, 캡처 크기, 화면, **`reject-d3d12-device-error` 0줄** |
| G3 | ARM64 | `d3d12` `mobile` | 같음(이제 3D가 보여야 함) |
| G2x | x64 | `d3d12` `forward_plus` | 같음 |
| G3x | x64 | `d3d12` `mobile` | 같음 |

## 5. G1 — 시험 프로그램 105단계 (arm64·x64)

2797과 같은 명령으로 돌립니다. 끝 줄이 `NWGI summary passed=105 failed=0 removed=0x00000000 result=PASS`이고 `reject-` 0줄이면 통과입니다.

| 단계 | 2797 실기 | 2798에서 통과 줄 |
|---|---|---|
| `x-sm6-tonemap-rgb10a2-2da-srv2d`, `-2da-srv2da`, `-rgba16f-2da-srv2d` | FAIL(지운 색) | `inst0=1.000,0.000,0.000,1.000 inst1=0.000,1.000,0.000,1.000 corner=0.200,0.30x,0.451,1.000` |
| `x-sm6-tonemap-godot-order` (새) | — | 같음, 단 corner 알파 `0.000` |
| `x-sm6-tonemap-array2-l1-2d`, `-l1-2da` (새) | — | 같음 |
| `x-perf-400-draws` (새) | — | PASS, 줄의 `median=` 값을 주십시오 |

`x-perf-400-draws`는 스위치를 바꿔 세 번 더 돌려 주십시오(각 수 초). 각 실행의 그 단계 줄을 주십시오.
- `APPLE_AGX_D3D12_GPU_WAIT=0`
- `APPLE_AGX_D3D12_VIEW_CACHE=0`
- 둘 다 `=0`

## 6. 기본 시험 (스위치 기본값)

| 시험 | 통과 |
|---|---|
| `nwgpuprobe18 tex ui interop present` arm64 | 45/45, `d3d12 end removed_reason=0` |
| `nwgpuprobe18 tex ui interop present` x64 | 45/45, `d3d12 end removed_reason=0` |
| GravityMark 1.89 D3D12 (`-info 0 -fps 0`) | 2796의 9,720점 / 58.2 프레임/초 이상 |
| Blender 4.5.9 기본 시험 | 거절 0줄 |
| Edge | 바탕화면·영상 정상 |

어느 것이든 장치 제거·멈춤·그림 깨짐이 나면 `APPLE_AGX_D3D12_GPU_WAIT=0`으로 한 번 더 돌려 주십시오. 그것으로 GPU 대기 탓인지 가릅니다.

## 7. 거절 줄 세기

G2·G3(arm64)을 `APPLE_AGX_UMD_REFUSALS_ONLY=1` 추적으로 돌려 `reject-d3d12-device-error` 줄 수를 세 주십시오(기준: 0줄).

## 8. `APPLE_AGX_DXIL_TEXTURE_GAPS=0` 비교 (forward_plus 상자 하나, `NWGD_SCENE=2`, 8초)

```
set APPLE_AGX_DXIL_TEXTURE_GAPS=0
(같은 명령, 캡처 s2-off.png)
set APPLE_AGX_DXIL_TEXTURE_GAPS=
```

4,334바이트면 2796의 forward_plus 개선이 텍스처 빈 칸 고침 때문이라는 뜻입니다.
