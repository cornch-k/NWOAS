# P53 실기 요청서 — 차례 2 (판 2787): Blender가 풀에 쥔 3,202 MiB의 내역

**순서:** 0 준비 → 1 설치 확인(`--pool-receipt`) → **2 B26(원래 무거운 장면, 여유분 기본 256 MiB)** → 3 P1(시험 15개) → 4 기본 시험.

결론: **2787은 2786과 같은 동작에 영수증 하나를 더한 판입니다.** Blender의 512 MiB 할당이 거절되는 순간, ICD가 살아 있는 BO를 Mesa 라벨별·크기별로 세어 `measure-wgl-census*` 줄로 남깁니다. 그 숫자가 "드라이버가 만든 낭비"(64 KiB 올림 등)의 크기를 정하고, 다음 차례가 그것으로 줄일 것을 고릅니다. KMD·D3D 동작은 2786과 같습니다. 모든 것은 [빌드만, 실기 전]입니다.

차례 1 결과(`P53-HW-RESULTS.md` 1·2차)는 반영했습니다. 끝 기준 2(EEVEE 그림자)는 지휘 세션의 2차 정정대로 충족으로 보고, 남은 것은 기준 1입니다. 지휘 세션이 맡은 풀 창 키우기에 대해서는 `PATCHES.md` P53 차례 2의 B절에 답을 적었습니다. 요점은 KMD가 이미 하이퍼바이저의 창 크기 레지스터를 따른다는 것입니다. 다만 이 기기의 Windows 기본 정책(RAM의 50%)으로는 구역이 6400 MiB에서 멈춥니다 [계산].

결과는 `P53-HW-RESULTS.md`에 "3차"로 원문 그대로(줄을 자르지 않고) 적어 주십시오.

## 0. 준비

- 패키지: `vm-share/media/nwoas/out/j274-full-20261127-0849-p53/package/` (8개 파일, DriverVer 30.0.2787.0). 설치 방법은 2786과 같습니다. 2786 폴더(`…-0814-p53`)는 차례 1 것입니다.
- 시험 프로그램: 같은 결과물 폴더 맨 위의 `nwgl_probe.exe` (P53 차례 2판, 시험 15개). `--pool-receipt`에 `pool-bounds` 줄이 더해졌습니다.
- `Wom1PoolAdmitMarginMiB`는 **없어야 합니다**(기본 256 MiB). 이번에는 거절을 일부러 다시 만들어 영수증을 받기 때문입니다.
- 추적은 지난번과 같이 `APPLE_AGX_UMD_REFUSALS_ONLY=1`, `APPLE_AGX_UMD_TRACE_FILE=<파일>`. 옛 추적 파일은 먼저 지워 주십시오.

## 1. 설치 확인

| 볼 것 | 통과 |
|---|---|
| 드라이버 판 | `30.0.2787.0` |
| 설치된 `AppleAgxOpenGL64.dll`의 sha256 | `PATCHES.md` P53 차례 2 빌드 표의 값 |
| `nwgl_probe.exe --pool-receipt` | `pool`, `pool-bounds`, `pool-last-refusal` 세 줄. `pool-bounds`의 `broker_mib`, `graphics_share_mib`, `policy_*`는 **값 그대로 적어 주십시오**(풀 창을 키울 때 어느 한도가 다음에 걸리는지 알려 줌). 예상은 `segment_mib=4096 graphics_share_mib=6671` [계산] |

## 2. B26 — 원래 무거운 장면 (B19/B22와 같은 순서, 장치 시작 직후 첫 GPU 시험)

1. `nwgl_probe.exe --pool-receipt > b26-receipt-before.txt`
2. 추적 `b26-trace.log`로 B22와 같은 순서(솔리드 → 재질 → 렌더 뷰포트 → EEVEE 렌더 → Cycles 렌더)
3. Blender가 끝난 직후 `nwgl_probe.exe --pool-receipt > b26-receipt-after.txt`
4. 추적에서 **`measure-wgl-census`로 시작하는 줄 전부**, `measure-memory-*`, `reject-*` 줄 전부

`measure-wgl-census*` 읽는 법(값은 모두 16진수, 크기는 KiB):

| 줄 | 칸 (0부터) |
|---|---|
| `measure-wgl-census` | 0 살아 있는 BO, 1 셈한 BO, 2 할당 합 KiB, 3 Mesa가 요청한 합 KiB, **4 올림 낭비 KiB(2 − 3)**, 5·6 캐시 개수·KiB, 7·8 가상 BO 개수·예약 MiB, 9 가져온 것, 10 실행(셰이더), 11 LOW_VA, 12 CPU 매핑, 13 GPU 전용, 14 라벨 수, 15·16 라벨 밖 개수·KiB |
| `measure-wgl-census-size` | 0 구간(0: ≤64K, 1: ≤256K, 2: ≤1M, 3: ≤4M, 4: ≤16M, 5: ≤64M, 6: ≤256M, 7: 그보다 큼), 1 개수, 2 할당 KiB, 3 요청 KiB |
| `measure-wgl-census-label-<라벨>` | 0 개수, 1 할당 KiB, 2 요청 KiB, 3 캐시, 4 실행, 5 CPU 매핑. 라벨 예: `Executable`(셰이더 변형), `Texture`, `Render_target`, `Vertex_buffer`, `Index_buffer`, `Constant_buffer`, `Batch_pool` |

처음 두 번의 거절에서만 나옵니다(첫 시도와 BO 캐시를 비운 뒤의 재시도). 줄이 하나도 없으면 ICD가 이 판이 아닌 것이니 sha256을 다시 봐 주십시오.

이 결과로 가르는 것:

| 본 값 | 뜻 |
|---|---|
| 넷째 칸(올림 낭비)이 수백 MB, 또는 `Executable` 줄의 할당 − 요청이 큼 | 작은 BO 묶기로 줄일 수 있는 확실한 낭비. 다음 차례가 고침 |
| 올림 낭비가 수십 MB 이하 | 드라이버 낭비가 아니라 앱이 실제로 쥔 양. 풀이 모자란 것으로 확정(필요 크기는 `PATCHES.md` B절) |
| 구간 7(>256M)에 512 MiB짜리가 있음 | 렌더 뷰포트의 EEVEE가 쥔 아틀라스가 최종 렌더와 겹치는지 [가설 확인] |

## 3. 시험 P1 — 기본 실행 (시험 15개, B26 뒤에)

```
set APPLE_AGX_UMD_REFUSALS_ONLY=1
set APPLE_AGX_UMD_TRACE_FILE=C:\NWOAS\apps\p53\p1-trace.log
C:\NWOAS\apps\p53\nwgl_probe.exe --isolate --timeout 600 > C:\NWOAS\apps\p53\p1.txt 2>&1
```

| 시험 | 통과 줄 |
|---|---|
| P51의 14개 | 2785 실기와 같은 `result=PASS` |
| poolramp | `NWGL poolramp judged_2g=1 after_release=1 draw=1 gl_errors=0 result=PASS` |
| 끝 | `NWGL summary isolate=1 ... poolramp=PASS passed=15 failed=0` |

`poolramp`의 줄(단계마다 `held_mib`·`atlas128`, `memory`, `pool`, `pool-last-refusal`, `ramp peak_held_mib=… first_atlas_failure_held_mib=…`, `churn`)은 판정과 상관없이 전부 적어 주십시오. 차례 1에서는 이 시험을 돌리지 않았습니다. 3.75 GiB까지 쌓으며 스스로 승인 한도 거절을 만들므로 B26 뒤에 돌립니다. 이 거절에도 `measure-wgl-census` 줄이 나옵니다(시험 프로그램이 쥔 것: 16 MiB 텍스처와 64 KiB 버퍼 — 라벨과 크기 칸이 맞게 세는지의 점검이 됨).

## 4. 기본 시험

Blender 4.5.9·5.0.1 기본 시험, D3D 기본 시험(arm64·x64 45/45)을 지난 판과 같이 돌려 주십시오(끝 기준 3).

## 5. 판단은 지휘 세션 몫 (참고)

- 여유분을 낮추는 실험(2차: 64 MiB에서 거절 0, 장치 제거 없음)은 한 번의 관찰입니다. 낮춘 값을 기본으로 하려면 같은 값으로 `poolramp`와 D3D12 큰 힙 채우기(2774 fill2와 같은 것)도 거쳐야 합니다. 근거와 더 안전한 대안(가장 큰 빈 범위를 보고 승인)은 `PATCHES.md` P53 차례 2의 C절에 있습니다.
- 풀 창을 키울 때는 창 크기, 하이퍼바이저 중개 표(구역 + 256 MiB 이상), Windows 정책 `SystemPartitionCommitLimitPercentage`(8 GiB 구역이면 64 이상, 재부팅)를 함께 맞춰야 합니다. 그 뒤 `--pool-receipt`의 `pool-bounds`로 확인합니다.
