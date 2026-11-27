# 작업 표시줄 멈춤(11-27 09:51) 분석 — 지휘 세션 정리

결론: **탐색기의 D3D11 장치가 "자원 열기(Map)가 사용 중"이라는 오류(`0x800700aa`)로 제거되고, 새로 만든 장치도 같은 자리에서 다시 제거되는 고리가 초당 약 8번 끝없이 돈 것**입니다 [사실: 탐색기의 UMD 기록]. 그 고리가 장치를 만들 때마다 커널 드라이버의 레지스트리 기록·비우기를 일으켜, 쉬는 중에도 C: 디스크에 초당 약 700번의 입출력이 났습니다 [사실: 탐색기 다시 시작 전후 비교]. 무엇이 처음 그 상태로 들어가게 했는지는 모릅니다(09:47~09:51, 사용자가 Cinebench 2026을 돌리고 작업 관리자를 연 무렵).

## 관찰 (판 30.0.2787.0, 부팅 09:18:42)

| 시각 | 관찰 | 원문 |
|---|---|---|
| 09:57, 10:10 | 화면 캡처: 바탕화면·새 창·커서는 정상, 작업 표시줄 시계는 09:51, 닫힌 작업 관리자 아이콘이 켜진 채 | `runs/S1-screen-0957.jpg`, `S1-screen-1010.jpg` |
| 09:59~10:05 | 작업 통로가 쉴 때도 C: 초당 600~760번·약 5.5 MB/s, 캐시 데이터 비우기 초당 600~730번, System 프로세스 초당 143번. NTFS 변경 기록은 6초 동안 변화 0 | `runs/S6-*`, `S10-*` |
| 10:08 | explorer·dwm `Responding=True`, GPU 장치 정상, System 4101/4097 이벤트 0건 | `runs/S11-*`, `K62-*` |
| 10:11 | explorer 전체 덤프 저장(맥미니 `C:\NWOAS\apps\frozen-taskbar\explorer.dmp`, 202 MB), 실린 모듈에 `D3D10Warp.dll` | `runs/S12-*` |
| 10:32 | 작업 표시줄 창 스레드(5552)는 메시지에 답함(hung=False), **Running, 5초에 641 ms, 누적 341초**. 스레드 4716도 5초에 797 ms, 누적 373초 | `runs/S14-*` |
| 10:33 | 실행 중인 explorer에 UMD 기록을 12초 켬 → 16 MiB 상한까지 참 | `runs/S15-*`, 원본 맥미니 `C:\NWOAS\apps\frozen-taskbar\trace\Explorer.EXE-5240.log` |
| 10:33 | 기록의 한 바퀴: 장치 생성(`measure-getcaps`·`getversions`·`calc-private-device-size`, `measure-msaa-check` 약 2,800줄, 셰이더 4개) → `measure-present-resource` + `measure-umd-submit` 14번(모두 hr=0) → 스레드 5552의 14번째 제출 직후(약 60 µs 뒤) 스레드 4716에서 **`reject-seterror fn=ResourceMap line=1342 hr=0x800700aa`** → 다음 장치 생성(다른 스레드 4280 / 3572). 한 바퀴 약 3.0M QPC 틱(약 0.125초) | `runs/S16-*`, `S17-*` |
| 10:34 | explorer 다시 시작 → explorer CPU 0, `D3D10Warp` 없음, C: 초당 0~3번, 캐시 비우기 0~3번, 작업 표시줄 정상 | `runs/S18-*`, `S1-screen-1036.jpg` |

## 서브에이전트 분석(코드 읽기)에서 가져온 것

- `NwResetDisplay`·`Wom1GpuFault`·`Wom1GpuReset` 영수증은 11-20 18:02 블루스크린 부팅의 값이 그대로 남은 것이고(`gpucov/runs/k60-tdr-20261120-1802/K60-lines.txt`와 바이트 일치), 드라이버는 부팅 때 지우지 않습니다(`render-admission`의 `ZwDeleteValueKey`는 `lifecycle.c:97` 하나). **이번 부팅에 GPU 초기화·오류는 없었습니다.** 처음에 지휘 세션이 "GPU 오류·초기화 기록이 있다"고 한 것은 이 옛 값을 잘못 읽은 것입니다.
- KMD는 영수증을 쓸 때마다 `ZwFlushKey`를 부릅니다(`receipts.c` 약 30곳) → 장치 생성이 초당 8번이면 레지스트리 비우기가 폭주.
- 그리기 제출·상주 처리 실패 때 `DrawTerminal=TRUE`가 되고 이후 그리기는 `ERROR_BUSY`/`E_FAIL`로 버려지지만 런타임에는 알리지 않는 자리들이 있습니다(`umd_draw_composer.c:152-155, 237-238, 306-335, 381-392`). `ERROR_BUSY`를 만드는 자리: `mesa/winsys/agx_d3d10_windows.cpp:484, 499, 505, 566, 741, 1120~1130(flush_retire: timeout==0이면 WASSTILLDRAWING, 아니면 ERROR_BUSY), 1415`.
- 하이퍼바이저 기록의 벽시계 환산: 09:18:01 + t. 09:47:1x에 모니터 재연결(정상 처리)과 첫 USB 입력, 09:50:46~09:52:38에 입력 재개. 그 구간에 GPU·화면 오류 줄 없음.

## 아직 모르는 것

1. 처음 그 상태로 들어간 발단(09:47~09:51의 어떤 조작·부하).
2. `ResourceMap line=1342`가 `ERROR_BUSY`를 받은 경로가 위 자리들 중 어느 것인지, 그리고 왜 새 장치마다 정확히 같은 자리(14번째 제출 직후)에서 재현되는지 — 두 스레드가 한 장치를 함께 쓰는 순서 문제인지, 프로세스에 남은 상태인지.
3. 판 2784(P49: 스테이징으로의 버퍼 복사를 기다리지 않고 제출)에서 생긴 회귀인지. P49 보고에 "런타임의 `ResourceIsStagingBusy`는 열린 배치를 내보내지 않는다"는 주의가 있었습니다.

## 고칠 방향 (과제 `BATON-TASK-P56-d3d11-map-busy-device-loss.md`)

- "사용 중"은 치명 오류가 아닙니다: `DO_NOT_WAIT`이면 `DXGI_DDI_ERR_WASSTILLDRAWING`, 아니면 끝날 때까지 기다린 뒤 성공. 알 수 없는 HRESULT를 `pfnSetErrorCb`로 올리지 않기.
- 장치가 제거되는 모든 자리에 늘 켜진 영수증(첫 발생의 자리·값) — 기록을 켜지 않아도 원인이 남게.
- 영수증 쓰기의 `ZwFlushKey`를 없애거나 묶기(장치 생성마다 디스크 비우기가 나지 않게), 부팅 때 지난 부팅의 영수증을 구분(부팅 번호를 함께 적기).
