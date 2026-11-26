# baton 과제 P52 — D3D11: 통계 쿼리가 켜지면 6배 느려지는 경로와 프레임마다 남은 기다림

이 문서가 과제 전문입니다. 작업 저장소는 `~/Desktop/DEV/NWOAS/port-j274/gpu/driver-p15`(원격 없음)입니다.
먼저 그 저장소의 `BATON-TASK-P47-opengl-icd.md`의 "빌드 환경"과 "지킬 것"을 읽으십시오. **그 규칙이 이 과제에도 그대로 적용됩니다**(맥미니 건드리지 않기, 푸시·원격 금지, 기존 폴더·파일 삭제 금지, kill 금지, VM 빌드는 한 번에 하나·시간 제한, 빌드 성공을 동작 성공으로 적지 않기, AI 도구 이름 넣지 않기). `PATCHES.md`의 P49 절(D3D11 호출별 내보내기·기다림 표 A-2와 "다음 후보")과 `P49-HW-RESULTS.md`를 읽으십시오. 판 번호는 `PATCHES.md`의 마지막 판 + 1, 패치 이름은 P52입니다.

## 실기에서 확인된 사실 (2026-11-27, 맥미니 M1, 드라이버 30.0.2784.0) — 원문 `P49-HW-RESULTS.md`

| GravityMark 1.89 ARM64 D3D11, 창 1280×720, 소행성 5만, `-vsync 0`, 추적 끔 | 점수 | 프레임/초 |
|---|---|---|
| `-info 1 -fps 1`(프로그램 기본: 화면에 통계 표시) | 970 | 5.8 |
| `-info 0 -fps 0` | 5,916 | 35.4 |
| (참고) D3D12, `-info 0 -fps 0` | 10,327 | 61.8 (화면 출력 상한) |

- 정보 표시를 켠 실행의 추적: `measure-perf-reason` 사유 `Input assembly counters with primitive r…` 392줄(표본 제한 있음), `reject-seterror fn=QueryGetData` 189,903줄(프레임당 약 196번 — 앱이 쿼리 결과가 나올 때까지 되묻는 횟수), `measure-umd-submit` 프레임당 약 33번.
- 남은 사유(40자): `Flush reader due to: Write from other ba` 370, `Flush writer due to: Read from another b` 293, `Sync writer due to: Unsynchronized CPU t` 261, `Flush writer due to: Windows staging buf` 258, `Flushing due to: Windows runtime flush` 134.
- 코드 위치 단서: `drivers/apple-agx/mesa/winsys/agx_win32_query_ia.h`(입력 조립 카운터), `agx_win32_asahi_scene.c:371`(`"Windows staging buffer copy"`), `mesa/scripts/native-asahi-batch-lifecycle.py:741·759`(`"Windows fence"`/`"Windows runtime flush"`).

## 할 일

A. **통계 쿼리 경로의 비용을 코드로 확정하고 줄이기.** GravityMark가 정보 표시에서 쓰는 쿼리 종류(D3D11 `PIPELINE_STATISTICS`, `OCCLUSION`, `TIMESTAMP`/`TIMESTAMP_DISJOINT`, `EVENT` 중 무엇을 프레임마다 Begin/End/GetData하는지)를 확인할 방법을 마련하고(추적 영수증 또는 시험 프로그램), 그 쿼리가 켜졌을 때 드라이버가 그리기마다 하는 추가 일(입력 조립 카운터를 위한 사전 패스·제출·기다림, 프리미티브 재시작 처리 등)을 표로 만듭니다. 그다음 정확한 값을 유지하면서 비용을 줄입니다(예: 카운터를 배치 끝에 한 번만 모으기, 그리기마다 제출하지 않기, CPU에서 계산 가능한 값은 계산). 값이 틀려지는 고침은 안 됩니다. 스위치(환경 변수 + 레지스트리, 기본 켬, 0이면 2784 동작)를 둡니다.
B. **쿼리 결과 되묻기**: 앱이 `GetData`를 프레임당 약 200번 되묻는다는 것은 결과가 늦게 나온다는 뜻입니다. `GetData`가 "아직"을 돌려줄 때 결과를 내려면 무엇이 일어나야 하는지(열린 배치의 제출? 완료 대기?) 확인하고, `D3D11_ASYNC_GETDATA_DONOTFLUSH`가 없는 호출에서는 규약대로 필요한 제출을 해 결과가 빨리 나오게 합니다.
C. **남은 기다림**: `Sync writer due to: Unsynchronized CPU t…`가 어떤 D3D11 호출에서 나오는지(맵 종류, UpdateSubresource) 확정하고, 기다리지 않아도 되는 경우(DISCARD·NO_OVERWRITE·GPU가 쓰지 않는 자원)를 가려 줄입니다. `Windows staging buffer copy`, `Write from other batch`/`Read from another batch`도 같은 방식으로 표에 넣고, 확실한 것만 고칩니다.
D. **시험 프로그램**: `nwoas-tests/p49-d3d11-copy/`를 바탕으로 새 폴더에, 통계·가려짐·시간 쿼리를 프레임마다 쓰며 수천 번 그리는 D3D11 프로그램(ARM64·x64)을 만듭니다. 쿼리 값(그린 도형 수, 통과한 표본 수 등)을 CPU 계산과 비교해 `result=PASS|FAIL`, 프레임 시간과 `GetData` 재시도 횟수를 출력합니다. VM(WARP)에서 PASS 확인.
E. **패키지·기록**: 새 판을 처음부터 빌드(8개 파일), `PATCHES.md` P52 절, `P52-driver.diff`, `P52-HW-REQUEST.md`(GravityMark를 `-info 1`과 `-info 0`으로, 스위치 켬·끔으로 돌리는 명령과 통과 기준 포함).

## 끝났다는 기준 (빌드까지)

1. A·B·C의 표와 근거(파일:줄)가 `PATCHES.md`에 있고 고침이 스위치와 함께 들어 있습니다. KMD는 바꾸지 않습니다(바꿔야 하면 이유를 적음).
2. D의 시험이 VM에서 빌드되고 PASS입니다. 호스트 단위 시험이 가능한 부분은 추가돼 통과합니다.
3. E의 패키지가 직전 판과 같은 수준으로 빌드됩니다.
4. `P52-HW-REQUEST.md`, `PATCHES.md` P52 절, `P52-driver.diff`가 있고 작업 트리가 깨끗합니다.

막히면 `P52-NOTES.md`에 막힌 지점과 시도한 것을 적으십시오.
