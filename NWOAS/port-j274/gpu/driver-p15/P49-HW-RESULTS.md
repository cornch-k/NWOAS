# P49 실기 결과 (판 2784, 맥미니 M1, 2026-11-27 06:05~06:30) — 지휘 세션 기록

결론: **고침은 실기에서 동작합니다.** 정보 표시를 끈 같은 조건에서 고침 2개 끔 14.0 → 켬 35.4 프레임/초(2.5배), 프레임당 제출은 약 190 → 약 33번. **그러나 GravityMark 기본 조건(정보 표시 켬)의 5.8 프레임/초는 다른 원인**입니다: `-info 0 -fps 0`으로 정보 표시만 꺼도 35.4가 됩니다. 추적의 사유 `Input assembly counters with primitive r…`(392줄)가 가리키는 통계 쿼리(입력 조립 카운터)의 느린 경로가 주범으로 보입니다 [가설: 코드 미확인].

| GravityMark 1.89 ARM64 D3D11, 창 1280×720, 소행성 5만, `-vsync 0`, 추적 끔 | 점수 | 프레임/초 | 원문 |
|---|---|---|---|
| 2781, `-info 1 -fps 1` | 782 | 4.7 | H7-gm-d3d11-20261127-032115 |
| 2784, `-info 1 -fps 1` | 970 | 5.8 | H8-gm-d3d11-2784-* |
| 2784, `-info 0 -fps 0`, `APPLE_AGX_D3D11_DISPATCH_KEEP_BATCH=0` + `APPLE_AGX_D3D11_GPU_BUFFER_COPY=0` | 2,346 | 14.0 | H11-* |
| 2784, `-info 0 -fps 0` (기본) | 5,916 | 35.4 | H10-* |
| 2784, D3D12, `-info 0 -fps 0` | 10,327 | 61.8 (화면 출력 상한) | H12-* |

- 설치: VC 30.0.2784.0, 다시 시작 뒤 정상. `nwgpuprobe18 tex ui interop present`는 arm64·x64 각 45/45 PASS(2783과 같음). 결과 그림 저장됨(IMAGE 줄), 그림 비교는 하지 않았습니다.
- T1(`nwd3d11_copy`)과 스위치를 하나씩 끈 G1b·G1c는 돌리지 않았습니다.
- 추적 켠 실행(H9, 2784, `-info 1`): 점수 970, 추적 33.6 MB. 줄 수: `reject-seterror` 189,903(QueryGetData의 "아직 그리는 중", 프레임당 약 196번 = 앱이 쿼리 결과를 되묻는 횟수), `measure-umd-submit` 31,920(약 970프레임 → 프레임당 약 33번), `measure-perf-reason` 4,100.
- 40자 사유 분포(표본 제한이 있어 비율만): `Input assembly counters with primitive r` 392, `Flush reader due to: Write from other ba` 370, `Flush writer due to: Read from another b` 293, `Sync writer due to: Unsynchronized CPU t` 261, `Flush writer due to: Windows staging buf` 258, `Flushing due to: Windows runtime flush` 134, `Flush reader due to: GPU write staging b` 4. `Memory barrier`와 `Windows buffer copy` 사유는 사라졌습니다.

## 다음 과제 후보 (P49 범위 밖)

1. 통계 쿼리(파이프라인 통계·입력 조립 카운터)가 켜져 있을 때의 느린 경로 — 프레임/초 35.4 → 5.8로 떨어뜨림.
2. 남은 사유: `Sync writer due to: Unsynchronized CPU t…`(프레임마다 기다림), `Windows staging buf…`, `Write from other batch`/`Read from another batch`.
3. 화면 출력 상한(60) — D3D12는 여기에 걸려 있음.

## 원문

```
== H10-gm-d3d11-noinfo-20261127-061802.txt
APPS H7 GRAVITYMARK 1.89 arm64 -d3d11 (2784) -info 0 -fps 0: windowed 1280x720, 50000 asteroids, vsync 0, one pass, NO driver trace
M:   4.81 ms: Build Version: 1.89
M:   1.110 s: Version: 30.0.2784.0
M:   1.112 s: Creating 1280x720 Direct3D11 Window
M:   1.296 s: Using Fetch Mode
M:   5.827 s: Rasterization Mode
M:  2:55.354: Score: 5916
M:  2:55.354: FPS: 35.4
IMAGE 998294
APPS H7 DONE
== H11-gm-d3d11-noinfo-off-20261127-062119.txt
APPS H7 GRAVITYMARK 1.89 arm64 -d3d11 (2784) -info 0 -fps 0, P49 switches OFF: windowed 1280x720, 50000 asteroids, vsync 0, one pass, NO driver trace
M:  43.50 ms: Build Version: 1.89
M:   1.248 s: Version: 30.0.2784.0
M:   1.250 s: Creating 1280x720 Direct3D11 Window
M:   1.447 s: Using Fetch Mode
M:   5.983 s: Rasterization Mode
M:  2:55.630: Score: 2346
M:  2:55.630: FPS: 14.0
IMAGE 1004789
APPS H7 DONE
== H12-gm-d3d12-noinfo-20261127-062424.txt
APPS H7 GRAVITYMARK 1.89 arm64 -d3d12 (2784) -info 0 -fps 0: windowed 1280x720, 50000 asteroids, vsync 0, one pass, NO driver trace
M:   4.50 ms: Build Version: 1.89
M:   1.108 s: Version: 30.0.2784.0
M:   1.109 s: Creating 1280x720 Direct3D12 Window
M:   1.393 s: Using Fetch Mode
M:   5.650 s: Rasterization Mode
M:  2:56.489: Score: 10327
M:  2:56.489: FPS: 61.8
IMAGE 1008300
APPS H7 DONE
== H8-gm-d3d11-2784-20261127-061108.txt
APPS H7 GRAVITYMARK 1.89 arm64 -d3d11 (2784): windowed 1280x720, 50000 asteroids, vsync 0, one pass, NO driver trace
M:  63.92 ms: Build Version: 1.89
M:   1.951 s: Version: 30.0.2784.0
M:   1.955 s: Creating 1280x720 Direct3D11 Window
M:   2.153 s: Using Fetch Mode
M:   7.293 s: Rasterization Mode
M:  2:57.663: Score: 970
M:  2:57.663: FPS: 5.8
IMAGE 1009780
APPS H7 DONE
== H9-gm-d3d11-trace-20261127-061439.txt
APPS H9 GRAVITYMARK d3d11 (2784) WITH refusal trace to C:\NWOAS\apps\big\gm11-2784-umd.log, then streamed summary (never read whole)
M:  2:55.792: Score: 970
M:  2:55.792: FPS: 5.8
TRACE 33605739
N 189903 reject-seterror
N 31920 measure-umd-submit
N 31920 measure-native-ready-cache
N 4100 measure-perf-reason
N 2913 measure-msaa-check
N 1032 measure-ddi-time
N 290 measure-shader-nir
N 290 measure-d3d11-shader
R 399 BO cache hit
R 392 Input assembly counters with primitive r
R 370 Flush reader due to: Write from other ba
R 324 Begin drain: retire submitted
R 321 Begin keep: in flight
R 293 Flush writer due to: Read from another b
R 261 Sync writer due to: Unsynchronized CPU t
R 258 Flush writer due to: Windows staging buf
R 257 submit ####x### dnone ca l- zn
R 143 submit ####x### done c- lZa zy
R 134 Flushing due to: Windows runtime flush
R 127 submit ####x### dnone cZS l- zy
R 127 submit ####x### dnone cZ l- zy
R 127 submit ####x### dfew c- lZa zy
R 126 submit ####x### dmany c- lZabcd zy
R 123 submit ####x#### dnone cZ l- zy
R 123 submit ####x#### done c- lZ zy
R 123 submit ####x#### dmany c- lZ zy
R 20 BO cache miss
R 7 submit ###x### done c- la zn
R 5 Compiling CS shader variant ##
R 5 Compiling FS shader variant ##
R 4 submit ####x### dfew cZS la zy
R 4 Compiling VS shader variant ##
R 4 BO cache evict
R 4 Flush reader due to: GPU write staging b
APPS H9 DONE
```
