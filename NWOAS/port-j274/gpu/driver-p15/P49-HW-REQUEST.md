# P49 실기 요청서 (판 2784) — 지휘 세션이 맥미니에서 돌릴 시험

결론: **2784를 설치하고 ① 시험 프로그램 `nwd3d11_copy`(ARM64·x64)를 기본값과 스위치 끔으로, ② GravityMark 1.89 D3D11을 2781 H7과 같은 조건으로 기본값·스위치 끔·추적 켬으로 돌려 주십시오.** P49는 D3D11에서 Dispatch마다 배치를 끝내던 장벽과, 버퍼 복사마다 CPU가 GPU를 기다리던 것을 없앴습니다(`PATCHES.md` P49). 그림이 맞는지(시험 프로그램 `result=PASS`, GravityMark 화면)와 제출 수·초당 프레임이 얼마나 바뀌는지는 실기에서만 알 수 있습니다. 빌드만 했고 실기 전입니다.

결과는 `P49-HW-RESULTS.md`에 원문 그대로(줄 자르지 않고) 적어 주십시오.

## 0. 준비

- 패키지: `vm-share/media/nwoas/out/j274-full-20261127-0550-p49/package/` (8개 파일, DriverVer 30.0.2784.0). 설치 방법은 2783과 같습니다. sha256은 `PATCHES.md` P49 절의 표에 있습니다.
- 시험 프로그램: 같은 결과물 폴더 맨 위의 `nwd3d11_copy-arm64.exe`와 `nwd3d11_copy-x64.exe`(소스 `source/nwd3d11_copy/`). 같은 판 번호의 앞선 시도 `j274-full-20261127-0528-p49`·`-0537-p49`는 쓰지 마십시오(`PATCHES.md` P49 빌드 기록). 예: `C:\NWOAS\apps\p49\`로 복사합니다. 창을 띄우지 않고 그림 대상만 씁니다.
- 모든 실행은 **로그인한 사용자 세션**에서 합니다(P47~P50과 같은 방식).
- 큰 추적 파일은 2781 사고(477 MB를 `Get-Content`로 통째로 읽어 Windows가 멈춤, apps-s282 README 8장) 때처럼 `C:\NWOAS\apps\big`에 두고 `[IO.File]::ReadLines`로 줄 단위로만 읽어 주십시오. 벤치마크 점수용 실행에는 추적을 켜지 않습니다.
- 환경에 `APPLE_AGX_D3D11_DISPATCH_KEEP_BATCH`, `APPLE_AGX_D3D11_GPU_BUFFER_COPY`가 남아 있지 않아야 하고, `HKLM\SOFTWARE\NWOAS\AgxD3d`에 `D3d11DispatchKeepBatch`·`D3d11GpuBufferCopy` 값이 없어야 합니다(없으면 둘 다 켬).

## 1. 설치 확인

| 볼 것 | 통과 |
|---|---|
| 드라이버 판 | `30.0.2784.0` |
| 설치된 UMD 네 개와 `.sys`의 sha256 | `PATCHES.md` P49 절 표의 값 |
| 바탕화면·탐색기·Edge 창이 2783과 같게 그려짐 | 눈으로 봄. DWM도 이 UMD를 씁니다. 이상하면 아래 6의 레지스트리로 하나씩 끄고 다시 로그인해 어느 고침 탓인지 가립니다 |

## 2. 시험 T1 — `nwd3d11_copy` (그림·버퍼 값과 프레임 시간)

이 프로그램은 프레임마다 Dispatch 4번(앞 결과를 읽는 사슬), 정렬 안 된 오프셋·16바이트 미만 버퍼 복사, 상수·인덱스·간접 인자 버퍼로의 복사, 방금 그리기가 읽은 버퍼로의 복사 뒤 다시 그리기, DISCARD·NO_OVERWRITE 맵 뒤 복사, UpdateSubresource(전체·일부) 뒤 복사, 가림 쿼리와 이벤트 쿼리를 섞어 그립니다. 10프레임마다와 마지막 프레임에 스테이징으로 읽어 CPU 계산과 비교합니다.

```
cd C:\NWOAS\apps\p49
nwd3d11_copy-arm64.exe --frames 600 --timeout 300 > t1-arm64.txt 2>&1
nwd3d11_copy-x64.exe   --frames 600 --timeout 300 > t1-x64.txt 2>&1
set APPLE_AGX_D3D11_DISPATCH_KEEP_BATCH=0
set APPLE_AGX_D3D11_GPU_BUFFER_COPY=0
nwd3d11_copy-arm64.exe --frames 600 --timeout 300 > t1-arm64-off.txt 2>&1
set APPLE_AGX_D3D11_DISPATCH_KEEP_BATCH=
set APPLE_AGX_D3D11_GPU_BUFFER_COPY=
```

| 볼 줄 | 통과 |
|---|---|
| `NWD3D11 device adapter="..." ...` | 우리 드라이버 이름(Parallels나 Basic Render가 아님), `fl=0xb000` 이상 |
| `NWD3D11 check frame=... test=... ok=0 ...` | **없어야 함.** 나오면 그 줄 전부(`test=`가 어느 순서인지 알려 줌: `chain-C` Dispatch 사슬, `chain-C-nowait` 스테이징 복사 뒤 Flush 없이 DO_NOT_WAIT로 되묻기, `copy-D-unaligned` 정렬 안 된 복사, `copy-K-constant` 상수 버퍼 대상, `copy-args` 간접 인자, `copy-E`, `discard-P1-first`/`P2` DISCARD 뒤 복사, `update-P3`/`P4`, `draw-rt` 그리기가 읽은 버퍼에 복사·인덱스 버퍼 대상, `indirect-instances`, `occlusion`) |
| `NWD3D11 frames total=600 timed=... mean_ms=... p50_ms=... p95_ms=... max_ms=... run_s=...` | 값을 적어 주십시오. 기본값과 `-off`의 차이가 이번 고침의 몫입니다 |
| `NWD3D11 readback nowait_polls=...` | 값을 적어 주십시오(스테이징 복사 뒤 Flush 없이 `Map(DO_NOT_WAIT)`를 되물은 횟수; 끝나기만 하면 통과, 멈추면 `hung=1`) |
| `NWD3D11 summary checks=780 failed=0 result=PASS` | 세 실행 모두 |

- 2026-11-27 VM(Parallels 가상 GPU와 WARP)에서는 패키지의 두 exe 모두 `--frames 300`으로 `checks=390 failed=0 result=PASS`였습니다(`build-logs/p49-probe-vm-run.txt`). 이것은 시험 프로그램 자체의 기대값이 맞다는 확인일 뿐, 우리 드라이버의 확인이 아닙니다. WARP에서만 `--only indirect`로 따로 돌릴 때 `indirect-instances`가 가끔 앞 프레임 값을 읽었습니다(`PATCHES.md` P49 VM 시험); 우리 드라이버에서는 이 실패도 실패로 적어 주십시오.
- 이 프로그램은 GravityMark보다 작업이 훨씬 적어 프레임 시간 차이가 작게 나올 수 있습니다. 판정은 `result=PASS`로만 하고 시간은 기록만 합니다.

## 3. 시험 G1 — GravityMark D3D11 (점수, 추적 끔)

2781 H7과 같은 조건: GravityMark 1.89 ARM64, `-d3d11`, 창 1280×720, 소행성 5만, 시간적 AA, 한 바퀴, `-vsync 0`, 드라이버 추적 끔.

| 실행 | 환경 | 볼 것 |
|---|---|---|
| G1a | 기본(둘 다 켬) | `Score:`, `FPS:`, 끝 화면 캡처 |
| G1b | `APPLE_AGX_D3D11_DISPATCH_KEEP_BATCH=0`만 | 같은 것 (버퍼 복사 고침만의 몫) |
| G1c | `APPLE_AGX_D3D11_GPU_BUFFER_COPY=0`만 | 같은 것 (Dispatch 고침만의 몫) |
| G1d | 둘 다 `0` | 같은 것. 2781 H7(점수 782, 4.7)과 비슷해야 함 — 다르면 다른 원인이 섞인 것 |

판정: **그림** — G1a의 화면이 G1d(2781과 같은 동작)·D3D12 실행과 같은 장면으로 보이고 소행성·행성이 깜박이거나 빠지지 않아야 합니다(눈으로만 볼 수 있으니 화면 캡처 두 장을 나란히 적어 주십시오). **성능** — 숫자를 그대로 적습니다. 얼마나 빨라질지는 정하지 않았습니다(아래 5의 가설).

## 4. 시험 G2 — GravityMark D3D11 (제출 수와 사유, 추적 켬)

2781 P1·P2와 같은 방식(`APPLE_AGX_UMD_REFUSALS_ONLY=1`, `APPLE_AGX_UMD_TRACE_FILE=C:\NWOAS\apps\big\g2-trace.log`)으로 G1a 조건을 한 번 돌리고, 줄 단위로 흘려 읽어 P1·P2와 같은 요약을 만들어 주십시오. 가능하면 G1d 조건(둘 다 `0`)도 한 번 더 같은 방식으로.

| 볼 것 | 2781 (P1·P2) | 2784 기본에서 기대(가설) |
|---|---|---|
| `measure-umd-submit` 줄 수 ÷ 프레임 수 | 146,483 ÷ 771 ≈ 190 | 크게 줄어듦 |
| `measure-d3d11-p49` | 없음 | 프로세스마다 한 줄 `00000001 00000001 00000000 00000000`(둘 다 켬, 환경 변수 없음) |
| `measure-d3d11-buffer-copy {CPU 동기, CPU 즉시, GPU, 실패, 이번 바이트}` | 없음 | 처음 8번과 4096번마다. 실패(넷째 값)는 0. 셋째 값(GPU)이 대부분일 것 |
| 성능 사유 `measure-perf-reason`의 글자(이제 40자) | `Flushing due to: Memory…` 416줄, `Sync reader due to: Wind…` 383, `Sync writer due to: Wind…` 266, `Flush reader due to: Win…` 158 | `Flushing due to: Memory barrier`, `Sync writer due to: Windows buffer copy`, `Sync reader due to: Windows buffer copy`, `Flush reader due to: Windows buffer copy`가 **없어야 함**. `Flush reader due to: Write from other batch`, `Flush writer due to: Read from another batch`는 남을 수 있음(원래 필요한 순서 맞추기) — 줄 수와 둘째 값(횟수) 합을 적어 주십시오 |
| `reject-seterror fn=QueryGetData line=571 hr=0x887b0001` | 260 | 있어도 정상(이벤트 쿼리가 아직 안 끝났다는 DDI 신호, P49 A 표). 줄 번호는 바뀔 수 있음 |
| `reject-batch`, `reject-native-*`, `measure-native-first-fault` | 2781 기록 참고 | 새로 생기면 원문 전부 |

`measure-perf-reason` 줄은 512개 메시지마다 바뀐 항목당 한 줄이고 4096줄에서 멈춥니다. 횟수는 줄 수가 아니라 각 줄의 둘째 값입니다(셋째 값 = 그때까지 전체 메시지 수, 넷째 = 프레젠트 수). 줄 수만 세면 2781 P2처럼 비율만 보입니다.

## 5. 가설 (실기로 가를 것)

- 2781의 프레임당 약 190번 제출은 대부분 Dispatch 뒤 장벽(줄의 둘째 값 표본: 512개 메시지마다 약 44번)과 버퍼 복사의 동기화였습니다. 둘이 사라지면 남는 제출은 계산 결과를 그리기가 읽을 때와 그리기가 읽던 버퍼에 다시 쓸 때의 순서 맞추기(`Read from another batch`, `Write from other batch`)뿐이라고 봅니다. 이것은 원래 asahi와 D3D12 경로도 하는 일입니다.
- 버퍼 복사의 CPU 기다림이 없어져도, GravityMark가 복사 직후 스테이징 Map READ를 한다면 거기서 다시 기다립니다(`flush_retire`, P49 A 표의 "후보"). G2의 `Flushing due to: Windows runtime flush` 횟수가 크면 다음 과제입니다.

## 6. 문제가 생기면 (스위치)

| 고침 | 이 프로세스만 끄기 | 모든 프로세스(DWM 포함) 끄기 |
|---|---|---|
| Dispatch 뒤 장벽 없앰 | `set APPLE_AGX_D3D11_DISPATCH_KEEP_BATCH=0` | `reg add HKLM\SOFTWARE\NWOAS\AgxD3d /v D3d11DispatchKeepBatch /t REG_DWORD /d 0 /f` 후 다시 로그인 |
| 버퍼 복사 기다림 없앰 | `set APPLE_AGX_D3D11_GPU_BUFFER_COPY=0` | `reg add HKLM\SOFTWARE\NWOAS\AgxD3d /v D3d11GpuBufferCopy /t REG_DWORD /d 0 /f` 후 다시 로그인 |

스위치는 프로세스마다 처음 한 번만 읽습니다. 끄면 그 고침은 2781~2783과 같은 코드 경로를 탑니다. 끝나면 레지스트리 값을 지워(`reg delete ... /v <이름> /f`) 기본으로 돌려 주십시오.
