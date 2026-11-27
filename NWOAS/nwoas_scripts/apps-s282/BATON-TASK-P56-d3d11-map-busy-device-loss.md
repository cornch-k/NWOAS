# baton 과제 P56 — D3D11: "사용 중" 오류로 장치가 제거되고 탐색기가 끝없이 장치를 다시 만드는 문제 (작업 표시줄 멈춤)

이 문서가 과제 전문입니다. 작업 저장소는 `~/Desktop/DEV/NWOAS/port-j274/gpu/driver-p15`(원격 없음)입니다.
먼저 그 저장소의 `BATON-TASK-P47-opengl-icd.md`의 "빌드 환경"과 "지킬 것"을 읽으십시오. **그 규칙이 이 과제에도 그대로 적용됩니다**(맥미니 건드리지 않기, 푸시·원격 금지, 기존 폴더·파일 삭제 금지, kill 금지, VM 빌드는 한 번에 하나·시간 제한, 빌드 성공을 동작 성공으로 적지 않기, AI 도구 이름 넣지 않기). `PATCHES.md`의 P49 절(D3D11 호출별 내보내기·기다림 표, 스테이징 복사 변경)과 최신 절의 빌드 방법을 읽으십시오. 판 번호는 마지막 판 + 1부터(차례마다 새 판), 패치 이름은 P56입니다.

## 실기에서 확인된 사실 (2026-11-27, 맥미니 M1, 드라이버 30.0.2787.0)

전문: `~/Desktop/DEV/NWOAS/nwoas_scripts/apps-s282/ANALYSIS-taskbar-freeze-20261127.md`와 그 표의 `runs/` 원문(읽기만). 요지:

1. 사용자가 Cinebench 2026을 돌리고 작업 관리자를 연 무렵(09:47~09:51)부터 Windows 작업 표시줄이 다시 그려지지 않았습니다(바탕화면·다른 창은 정상).
2. 그 explorer.exe의 UMD 기록(12초에 16 MiB): **장치 생성 → `measure-present-resource`/`measure-umd-submit` 14번 성공 → 작업 표시줄 스레드의 14번째 제출 약 60 µs 뒤 다른 스레드에서 `reject-seterror fn=ResourceMap line=1342 hr=0x800700aa` → 장치 다시 생성**이 약 0.125초마다 반복(1시간 가까이). explorer에 `D3D10Warp.dll`이 실려 있었고, 스레드 2개가 계속 CPU를 썼습니다.
3. 같은 동안 쉬는 시스템의 C: 디스크에 초당 600~760번 입출력과 캐시 비우기 초당 600~730번이 있었고, explorer를 다시 시작하자 둘 다 0~3으로 떨어졌습니다. KMD는 영수증을 쓸 때마다 `ZwFlushKey`를 부릅니다(`render-admission/src/receipts.c` 약 30곳).
4. 레지스트리의 `Wom1GpuFault`·`Wom1GpuReset`·`NwResetDisplay`는 11-20 부팅의 값이 지워지지 않고 남아 있어, 처음에 이번 부팅의 사건으로 잘못 읽혔습니다.
5. `ERROR_BUSY`를 만드는 자리(코드): `drivers/apple-agx/mesa/winsys/agx_d3d10_windows.cpp` 484, 499, 505, 566, 741, 1120~1130(`flush_retire`: timeout==0이면 `DXGI_DDI_ERR_WASSTILLDRAWING`, 아니면 `HRESULT_FROM_WIN32(ERROR_BUSY)`), 1415, `render-admission/umd/src/umd_draw_composer.c` 238, 306. `ResourceMap`의 본문은 `mesa/scripts/build-native-asahi-state.py`가 Mesa d3d10umd `Resource.cpp`에 넣는 것입니다(5686행 근처, `ResourceIsStagingBusy`는 5862행 근처). 줄 번호는 판마다 다를 수 있습니다.

6. **재현됩니다**(11:41~11:43, 판 2788): explorer의 UMD 기록을 처음부터 켜고(`HKLM\SOFTWARE\NWOAS\AgxUmdTrace`: Dir, Process=explorer.exe, RefusalsOnly=1) explorer를 다시 시작한 뒤, 사용자 세션에서 Cinebench 2026 멀티 시험을 띄우고 15초마다 작업 관리자를 열었다 8초 뒤 닫기를 6번 → 90초 동안 `reject-seterror fn=ResourceMap line=1342 hr=0x800700aa`가 **4번**. 매번 바로 앞줄이 `reject-flush-retire hr=0x800700aa 00000001 00000000 800700aa …`(첫 칸 1 = `flush_retire`의 1단계 "context retirement", `agx_d3d10_windows.cpp` 1096~1130 근처)이고, 그 직전 수십 µs~수 ms 안에 다른 스레드(또는 같은 스레드)의 `measure-umd-submit`·`measure-present-after`가 있습니다. 이번에는 explorer가 매번 새 장치로 회복했습니다(무한 반복은 아님). 작업 파일 `~/Desktop/DEV/NWOAS/nwoas_scripts/apps-s282/jobs/T1-repro-taskbar.cmd`, 원문 `runs/T1-repro-taskbar-20261127-114306.txt`, `runs/T2-repro-read-20261127-114324.txt`. 지휘 세션은 고친 판에서 같은 작업을 돌려 `seterror=0`을 확인합니다.

## 할 일

A. **원인 확정.** `ResourceMap`이 `0x800700aa`를 `pfnSetErrorCb`로 올리는 경로를 코드로 확정합니다(생성된 `Resource.cpp`의 1342행이 무엇인지 — VM의 빌드 트리나 스크립트로 재생성해 확인). 왜 "사용 중"이 나는지(다른 스레드가 방금 제출한 배치? 표시 자원? P49의 스테이징 복사?), 왜 새 장치마다 14번째 제출 직후 같은 자리에서 나는지, 판 2784(P49)에서 생긴 회귀인지(스위치 `APPLE_AGX_D3D11_GPU_BUFFER_COPY=0`/`D3d11GpuBufferCopy=0`이면 사라지는지)를 가립니다. explorer·XAML·DirectComposition이 D3D11 장치를 여러 스레드에서 쓰는 방식(멀티스레드 보호, 표시 자원 Map)을 감안하십시오.
B. **고치기.**
   - "사용 중"은 치명 오류가 아닙니다. `D3D10_DDI_MAP_FLAG_DONOTWAIT`이면 `DXGI_DDI_ERR_WASSTILLDRAWING`을 규약대로 알리고, 아니면 필요한 제출·기다림을 한 뒤 성공해야 합니다. D3D10/11 DDI가 허용하지 않는 HRESULT(예: `HRESULT_FROM_WIN32(ERROR_BUSY)`)가 `pfnSetErrorCb`로 올라가는 자리를 모두 찾아 표로 만들고 고칩니다.
   - 한 번의 실패가 그 프로세스의 이후 장치까지 망가뜨리는 상태가 있으면(P50에서 OpenGL 쪽에 있던 것과 같은 종류) D3D UMD에서도 없앱니다.
   - 장치를 제거로 만드는 모든 자리에, 추적을 켜지 않아도 남는 영수증을 둡니다(프로세스 이름, 자리, hr, 첫 발생 시각 — 폭주하지 않게 프로세스당 처음 몇 번만).
C. **KMD 영수증.** 영수증 쓰기마다의 `ZwFlushKey`를 없애거나, 꼭 필요한 것(블루스크린 직전 등)만 남깁니다. 장치 생성·평소 동작에서 디스크 비우기가 나지 않아야 합니다. 영수증에 부팅을 구분할 값(부팅 시각이나 부팅 번호)을 넣어 지난 부팅의 값과 섞이지 않게 합니다. KMD를 바꾸므로 D3D·OpenGL 동작에 영향이 없다는 근거를 적습니다.
D. **시험 프로그램**(ARM64·x64 exe, 새 폴더 `nwoas-tests/p56-d3d11-mapbusy/`): 한 D3D11 장치를 두 스레드에서 쓰는 XAML식 순서를 재현 — 한 스레드가 그리고 Present하는 동안 다른 스레드가 동적·스테이징 자원을 `Map`(WRITE_DISCARD, WRITE_NO_OVERWRITE, READ, READ + DO_NOT_WAIT), `CopyResource` 직후 `Map`, 표시 자원 주변 — 수천 번. 장치 제거(`GetDeviceRemovedReason`)가 한 번도 없어야 하고, `DO_NOT_WAIT`의 `WAS_STILL_DRAWING`은 정상으로 셉니다. `result=PASS|FAIL`. VM의 WARP에서 PASS 확인. 가능하면 DirectComposition/Direct2D를 쓰는 작은 창 시험(진행 표시가 있는 작업 표시줄 단추 `ITaskbarList3::SetProgressValue` 포함)도 넣습니다.
E. **패키지·기록**: 차례마다 새 판(8개 파일), `PATCHES.md` P56 절, `P56-driver.diff`, `P56-HW-REQUEST.md`.

## 끝났다는 기준 (실기 결과로 판정)

**이 과제는 빌드만으로 끝나지 않습니다.** 지휘 세션이 실기 결과를 `P56-HW-RESULTS.md`에 적습니다. 그 파일에 아래가 기록돼 있어야 끝이며, 아니면 검토자는 실기 결과에 따라 다음 고침을 지시해야 합니다(결과 파일이 아직 없으면 "지금 판을 빌드까지 마치고 요청서를 쓴 뒤 차례를 넘기라").

1. 시험 프로그램이 실기에서 PASS(장치 제거 0).
2. 지휘 세션이 Cinebench 2026을 돌리며 작업 관리자를 여닫는 등 작업 표시줄을 움직인 뒤에도(사용자 세션에서 자동으로 재현할 방법을 요청서에 적을 것), explorer의 UMD 기록에 `reject-seterror`가 없고, explorer CPU와 C: 디스크 입출력이 쉬는 수준(초당 수 번 이하)으로 돌아옴.
3. D3D 기본 시험(arm64·x64 45/45), GravityMark D3D11(`-info 0`) 프레임/초가 2784 값(35.4)에서 크게 떨어지지 않음, Blender 4.5.9 기본 시험 유지.
4. 저장소: `PATCHES.md` P56 절(원인과 근거 파일:줄, 허용되지 않는 오류 값 표), `P56-driver.diff`, 작업 트리 깨끗.
