# baton 과제 P49 — D3D11에서 프레임마다 GPU 제출이 190번 나는 문제 고치기

이 문서가 과제 전문입니다. 작업 저장소는 `~/Desktop/DEV/NWOAS/port-j274/gpu/driver-p15`(원격 없음)입니다.
먼저 그 저장소의 `BATON-TASK-P47-opengl-icd.md`의 "빌드 환경"과 "지킬 것"을 읽으십시오. **그 규칙이 이 과제에도 그대로 적용됩니다**(맥미니 건드리지 않기, 푸시·원격 금지, 기존 폴더·파일 삭제 금지, kill 금지, VM 빌드는 한 번에 하나·시간 제한, 빌드 성공을 동작 성공으로 적지 않기, AI 도구 이름 넣지 않기). `PATCHES.md`의 최신 절(P47, 있으면 P48)의 빌드 방법과 VM 주의점을 따르십시오. 판 번호는 `PATCHES.md`의 마지막 판 + 1입니다.

## 실기에서 확인된 사실 (2026-11-27, 맥미니 M1, 드라이버 30.0.2781.0)

원문: `~/Desktop/DEV/NWOAS/nwoas_scripts/apps-s282/README.md` 8장과 `runs/H7-gm-*.txt`, `runs/P1-*.txt`, `runs/P2-*.txt`(읽기만).

| GravityMark 1.89 ARM64, 창 1280×720, 소행성 5만, 기록 끔, `-vsync 0` | 점수 | 초당 프레임 |
|---|---|---|
| D3D11 | 782 | 4.7 |
| D3D12 | 10,015 | 59.9 (화면 출력 상한에 걸린 값) |

- D3D11 실행의 드라이버 기록: 771프레임 동안 `measure-umd-submit` 146,483번(프레임당 약 190번).
- 성능 사유 줄(앞 24자만 남음)의 분포: `Flushing due to: Memory…` 416, `Sync reader due to: Wind…` 383, `Flush reader due to: Wri…` 287, `Sync writer due to: Wind…` 266, `Flush reader due to: Win…` 158, `Flushing due to: Windows…` 86, `Flush writer due to: Rea…` 77.
- `reject-seterror fn=QueryGetData line=571 hr=0x887b0001` 260번.
- 코드에서 본 단서(확정 아님): `drivers/apple-agx/mesa/winsys/agx_win32_asahi_scene.c:297-299`가 버퍼 복사 때마다 `agx_sync_writer(…,"Windows buffer copy source")`와 `agx_sync_readers(…,"Windows buffer copy destination")`를 부릅니다. `mesa/scripts/native-asahi-batch-lifecycle.py:730-748`에는 `agx_flush_all(ctx, "Windows fence"/"Windows runtime flush")`, `agx_sync_all(ctx, "Windows fence")`가 있습니다. D3D12 경로의 관련 주석: `mesa/winsys/agx_d3d12_windows.cpp:494`, `:3489`.

## 할 일

A. **원인 확정**: D3D10/11 UMD 경로(Mesa D3D10 프런트엔드 + 우리 winsys)에서 한 프레임에 제출·기다림이 여러 번 나는 모든 지점을 코드로 찾아 표로 만듭니다(어떤 D3D11 호출 → 어떤 내보내기/기다림, 왜 넣었는지 — `PATCHES.md`·원본 주석의 근거와 함께). 특히 버퍼 복사(CopyResource/CopySubresourceRegion), 맵(WRITE_DISCARD·NO_OVERWRITE·READ), UpdateSubresource, 쿼리(GetData가 플러시를 부르는지, `0x887b0001`을 왜 SetError로 올리는지), 컴퓨트 dispatch 전후.
B. **고치기**: 정확성을 해치지 않으면서 필요 없는 기다림을 없앱니다. 예: 버퍼 복사를 GPU 쪽 복사로 배치 안에 넣기(기다림 없이), 쓰이지 않는 버퍼는 기다림 없이 바로 CPU 복사, DISCARD 맵은 새 저장소로 바꿔 기다리지 않기 — 어느 것이 맞는지는 코드와 Mesa asahi의 원래 동작을 보고 정하십시오. 기다림을 지우기만 해서 그림이 틀려지는 고침은 안 됩니다. 각 고침은 꺼서 2781 동작으로 되돌릴 수 있는 스위치(환경 변수 + 레지스트리, 기존 `AgxD3d10Windows…` 스위치 방식)를 두고 기본은 켬으로 합니다.
C. **시험**: 호스트에서 도는 단위 시험이 있는 부분은 시험을 더하고(`mesa/winsys/*_test.c` 방식), 실기용으로는 기존 시험 프로그램 `~/Desktop/DEV/NWOAS/nwoas_scripts/gpucov/probe/`(nwgpuprobe, 읽기만 — 고치려면 사본을 이 저장소 `nwoas-tests/p49-d3d11-copy/`에 새 프로그램으로)에 준하는 작은 D3D11 프로그램을 만듭니다: 프레임마다 버퍼 복사·DISCARD 맵·UpdateSubresource·컴퓨트·쿼리를 섞어 수백 프레임 그리고, 결과 픽셀·버퍼 값을 CPU 계산과 비교(`result=PASS|FAIL`), 프레임 시간을 출력. ARM64와 x64 exe.
D. **패키지**: 새 판 패키지를 처음부터 빌드합니다(기존 8개 파일 구성 유지).
E. **기록**: `PATCHES.md`에 새 절(원인 표, 바꾼 것, 스위치, 빌드 기록, sha256 표, [빌드만, 실기 전]), `P49-driver.diff`, 지휘 세션이 실기에서 돌릴 시험과 판정 기준을 `P49-HW-REQUEST.md`에.

## 끝났다는 기준 (빌드까지)

1. A의 표가 `PATCHES.md`에 있고, 실기 기록의 사유 문자열 각각이 코드의 어느 줄에서 나오는지 대응돼 있습니다.
2. B의 고침이 들어 있고 스위치로 끌 수 있습니다. KMD는 바꾸지 않습니다(바꿔야 하면 이유를 적음).
3. C의 시험 프로그램이 VM에서 빌드되고(WARP 등 VM의 D3D11에서) `result=PASS`가 나옵니다.
4. D의 패키지가 직전 판과 같은 수준으로 빌드됩니다.
5. `P49-HW-REQUEST.md`, `PATCHES.md` 절, `P49-driver.diff`가 있고 작업 트리가 깨끗합니다.

막히면 `P49-NOTES.md`에 막힌 지점과 시도한 것을 적으십시오.
