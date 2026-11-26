# baton 과제 P50 — OpenGL 드라이버: 텍스처 읽기 거절, 실패 상태 고정, 버퍼 4096개 한도 (Blender가 뜨게)

이 문서가 과제 전문입니다. 이 저장소(`port-j274/gpu/driver-p15`, 원격 없음)에서 일합니다.
먼저 `BATON-TASK-P47-opengl-icd.md`의 "빌드 환경"과 "지킬 것"을 읽으십시오. **그 규칙이 이 과제에도 그대로 적용됩니다**(맥미니 건드리지 않기, 푸시·원격 금지, 기존 폴더·파일 삭제 금지, kill 금지, VM 빌드는 한 번에 하나·시간 제한, 빌드 성공을 동작 성공으로 적지 않기, AI 도구 이름 넣지 않기). `PATCHES.md`의 P47·P48 절(빌드 방법, VM 주의점, ICD 구조)과 `P48-HW-RESULTS.md`(실기 원문)를 읽으십시오. 이번 판은 **2783**, 패치 이름은 **P50**입니다(P49는 D3D11 성능 과제에 예약).

## 실기에서 확인된 사실 (2026-11-27, 맥미니 M1, 드라이버 30.0.2782.0) — 원문 `P48-HW-RESULTS.md`

1. 강제 설정 없이 OpenGL 4.6 코어·호환, GLSL 4.60, 확장 212개, `MAX_SAMPLES=4`. `nwgl_probe`의 shared·xfb·msaa·compute는 PASS, buffers는 64 KiB~256 MiB와 500번 반복이 PASS.
2. `nwgl_probe cubemap`: `NWGL cubemap step=gettexteximage gl_error=0x505`. 그때 추적: `reject-private-escape hr=0x80070057 00000001 80070057 00000001 00000001 00002020 00000006 00000001` → `reject-batch hr=0x80004005 00000003 000003f5 00000000 00000101` → `reject-batch hr=0x80004005 00000004 000404a4 00000000 00000000` → 이후 모든 자원 생성이 `reject-wgl-resource hr=0x8007000e … 00000003(백엔드 상태 Failed|GpuvaReady) …`. 같은 프로세스의 뒤 시험(shared, xfb, msaa, compute)이 전부 따라 실패.
3. **Blender 4.5.9(ARM64, 강제 설정 없음)도 같은 첫 줄(`reject-private-escape … 00002020 00000006 00000001`)에서 시작해 같은 식으로 무너집니다.** 300초 뒤에도 창 제목 없이 실행 중(cpu 2초), `blender.crash.txt` 생김. 앞선 판(2781 + 강제 설정)에서 Blender는 `Cubemap Workaround` 검사 근처의 `GL_OUT_OF_MEMORY`, `Win32 Error# (1400)` 뒤 `GPU_fence_wait` ← `GPUSecondaryContext`에서 접근 위반이었습니다.
4. `nwgl_probe buffers`: `live wanted=5000 made=4088 first_failure=4088 error=0x505`, 추적 `reject-screen-create hr=0x80004005 00001000 …`, `reject-batch … 00000005 00000005 00000010 00001001`.
5. D3D 쪽에서는 같은 escape가 통과하는 기록이 있습니다(예: GravityMark D3D11 추적의 `measure-scene-escape hr=0x00000000 00000001 0001039c 00000500 000002d0 00002020 00000101 00000000`).

## 할 일

A. **`0x2020` escape 거절의 원인을 코드로 확정하고 고치기.** UMD/ICD가 이 escape에 넣는 인자(위 줄의 값 `00002020 00000006 00000001`이 무엇인지 — 형식? 층·면? 표본?)와 KMD(`render-admission` 커널 쪽)의 검사를 대조해, 큐브맵(면 6개)·배열 층·밉 레벨·3D·정수/깊이 형식 텍스처의 읽기(`glGetTexImage`, `glReadPixels`, `glGetTextureSubImage`, FBO에 큐브맵 면을 붙여 읽기)가 왜 거절되는지 찾습니다. 고침은 가능하면 UMD/ICD 쪽에서(올바른 인자로 나눠 요청 등) 하고, KMD를 바꿔야만 하면 이유와 D3D 경로에 영향이 없음을 `PATCHES.md`에 적습니다.
B. **실패 상태 고정 없애기.** 한 번의 요청 실패가 백엔드를 영구히 Failed로 만들어 이후 모든 `agx_bo_create`가 NULL이 되는 구조(P48 절 B의 "번짐 경로")를, 실패한 그 GL 호출만 오류(`GL_OUT_OF_MEMORY` 등)를 내고 이후 호출은 정상 동작하도록 고칩니다. 정말 회복할 수 없는 실패(장치 제거 등)와 구분하십시오. D3D UMD의 동작은 바꾸지 않습니다(같은 코드를 쓰면 ICD에서만 켜지는 칸으로).
C. **살아 있는 할당 4096칸 한도 늘리기**(`umd_win32_screen.c` 근처). Blender·실무 앱은 버퍼·텍스처를 수만 개 만듭니다. 최소 65536개가 동시에 살아 있을 수 있게 하고(가능하면 동적 확장), 한도에 닿아도 B에 따라 그 호출만 실패하게 합니다. KMD 쪽 한도가 따로 있으면 그것도 확인해 적습니다.
D. **`nwgl_probe` 보강**: `cubemap` 외에 `readback` 시험 추가(2D·큐브맵 6면·2D 배열 층·3D·밉 레벨 1 이상·RGBA8/RGBA16F/R32F/DEPTH24_STENCIL8/정수 형식을 그려서 `glGetTexImage`·`glReadPixels`·`glGetTextureSubImage`로 읽어 값 확인), `buffers`의 live를 20000개로, `recover` 시험 추가(일부러 실패를 낸 뒤 — 예: 말이 안 되게 큰 버퍼 — 다음 정상 할당·그리기가 되는지). 실행 인자 `--isolate`를 주면 시험마다 자기 자신을 새 프로세스로 띄워 한 시험의 실패가 뒤 시험을 끌고 가지 않게 합니다.
E. **Blender가 밟는 다음 것 미리 보기**: Blender 4.5의 GPU 백엔드 시작 순서(공개 소스: `source/blender/gpu/opengl/gl_backend.cc`의 `detect_workarounds`·`Cubemap Workaround`, `gl_context.cc`, GHOST `GHOST_ContextWGL.cc`의 공유 컨텍스트·`wglMakeCurrent` 방식, 보조 컨텍스트)를 기억이 아니라 소스에서 확인할 수 있으면 확인하고(VM에서 `curl`로 공식 저장소의 해당 파일 원문을 받아 읽는 것은 됨), 그 순서를 `nwgl_probe blenderinit` 시험으로 재현합니다. 확인하지 못했으면 그렇게 적습니다.
F. **패키지**: `build-p50.sh`로 판 2783을 처음부터 빌드(P48과 같은 8개 파일, 결과물 폴더 맨 위에 `nwgl_probe.exe`).
G. **기록**: `PATCHES.md` P50 절(원인과 근거 파일:줄, 바꾼 것, 빌드 기록, sha256 표, [빌드만, 실기 전]), `P50-driver.diff`, 실기 요청서 `P50-HW-REQUEST.md`(P48 요청서 형식: 명령 줄, 통과 줄, 실패하면 볼 줄).

## 실기 시험과 주고받기

실기(맥미니)는 지휘 세션만 돌립니다. 결과는 `P50-HW-RESULTS.md`로 들어옵니다. 코드만으로 확정되지 않는 것은 추측으로 고치지 말고 가르는 시험과 추적 줄을 넣으십시오. 추적 파일은 거절·측정 줄만 남기는 설정(`APPLE_AGX_UMD_REFUSALS_ONLY=1`)으로도 Blender 한 번에 수십만 바이트가 되므로, 새로 넣는 추적 줄은 실패 때만 찍으십시오.

## 끝났다는 기준 (빌드까지)

1. A의 원인이 코드 근거(파일:줄)와 함께 적혀 있고 고침이 들어 있습니다(또는 코드로 확정되지 않는 부분은 가르는 시험과 요청서가 있습니다).
2. B와 C의 고침이 들어 있고, 호스트에서 도는 단위 시험이 있는 부분은 시험이 추가돼 통과합니다.
3. D(그리고 가능하면 E)의 시험이 VM에서 빌드·실행됩니다.
4. F의 2783 패키지가 2782와 같은 수준으로 빌드됩니다(DriverVer 30.0.2783.0, STAMPINF/INF2CAT/SIGN 0, INFVERIF 같은 수준).
5. `P50-HW-REQUEST.md`, `PATCHES.md` P50 절, `P50-driver.diff`가 있고 작업 트리가 깨끗합니다.

막히면 `P50-NOTES.md`에 막힌 지점과 시도한 것을 적으십시오.
