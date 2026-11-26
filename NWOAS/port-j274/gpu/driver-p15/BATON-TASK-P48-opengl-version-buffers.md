# baton 과제 P48 — OpenGL 드라이버가 4.3 이상을 알리고 Blender가 죽지 않게 (판 2782)

이 문서가 과제 전문입니다. 이 저장소(`port-j274/gpu/driver-p15`, 원격 없음, P47 커밋 5ecbd86 위)에서 일합니다.
먼저 `BATON-TASK-P47-opengl-icd.md`의 "빌드 환경"과 "지킬 것"을 읽으십시오. **그 규칙이 이 과제에도 그대로 적용됩니다**(맥미니 건드리지 않기, 푸시·원격 금지, 기존 폴더·파일 삭제 금지, kill 금지, VM 빌드는 한 번에 하나·시간 제한, 빌드 성공을 동작 성공으로 적지 않기, AI 도구 이름 넣지 않기). `PATCHES.md`의 P47 절도 읽으십시오(빌드 방법, VM 주의점: ARM64 런타임은 `agx-build-p47/08b-runtime-p47.ps1` 사용).

## 실기에서 확인된 사실 (2026-11-27 02:2x, 맥미니 M1, 드라이버 30.0.2781.0)

원문은 `~/Desktop/DEV/NWOAS/nwoas_scripts/apps-s282/runs/`에 있습니다(읽기만).

1. ICD는 실리고 동작합니다. `nwgl_smoke.exe`: `vendor="Mesa" renderer="Apple M1 (G13G)" version="2.1 Mesa 26.3.0-devel"`, 4.3 코어 컨텍스트 요청은 `stage=core-context error=0xcb`로 실패(`G1-gl-smoke-*.txt`).
2. `MESA_GL_VERSION_OVERRIDE=4.6`, `MESA_GLSL_VERSION_OVERRIDE=460`을 주면 4.6 코어 컨텍스트가 생기고 FBO 삼각형 그리기·`glReadPixels` 값이 맞아 `result=PASS`(`G2-gl-override-*.txt`). 즉 그리기 경로는 살아 있고 **판 계산만 2.1**입니다.
3. 같은 강제 설정으로 Blender 4.5.9(ARM64)를 띄우면 초기화를 지나 그리기 시작 뒤 죽습니다(`B11-blender-icd-*.txt`, `B12-read-crash-*.txt`):
   - `ERROR (gpu.debug): GL_OUT_OF_MEMORY in glBufferData` 10번, 이어서 `GL_INVALID_VALUE in glBufferSubData(offset 0 + size 65536 > buffer size 0)` 6번
   - `GL_INVALID_ENUM in glDisable(GL_RASTERIZER_DISCARD)` 2번, `GL_INVALID_ENUM : Cubemap Workaround Start` 1번
   - `Win32 Error# (1400)`(잘못된 창 핸들) 4번
   - 끝: `EXCEPTION_ACCESS_VIOLATION`, 스택 `GPU_fence_wait` ← `blender::gpu::GPUSecondaryContext::GPUSecondaryContext` (Blender의 보조 컨텍스트: 다른 스레드의 공유 컨텍스트에서 셰이더를 컴파일함)
4. 코드에서 본 단서(확정 아님): `drivers/apple-agx/mesa/winsys/agx_win32_asahi_bo.h:66` 주석 "OpenGL ICD keeps AGX_DBG_NOMSAA", `agx_d3d12_windows.cpp:1165` 주석 "without this the winsys sets AGX_DBG_NOMSAA". MSAA가 꺼져 있으면 OpenGL 3.0 조건을 못 채워 2.1이 될 수 있습니다 [가설].

## 할 일

A. **판**: ICD가 강제 환경 변수 없이 OpenGL 4.3 이상(가능하면 Mesa asahi가 원래 내는 4.6) 코어·호환 프로필과 GLSL 4.30 이상을 알리게 합니다. 무엇이 2.1로 묶는지 Mesa의 판 계산(`st_extensions.c`, `version.c`, asahi `agx_pipe.c`의 caps)과 우리 winsys가 켜는 디버그·기능 플래그를 대조해 원인을 코드로 확정하고, 그 원인을 고칩니다. 판만 올려 알리고 기능은 없는 식(강제 환경 변수를 코드에 박는 것 포함)은 안 됩니다. MSAA가 원인이면 ICD 경로에서 MSAA가 실제로 동작하게 하는 것이 목표입니다(D3D12 경로가 C32에서 푼 방식을 참고).
B. **버퍼 할당 실패와 보조 컨텍스트**: `glBufferData`가 `GL_OUT_OF_MEMORY`를 내는 경로를 ICD의 winsys(bo 할당, 풀, 컨텍스트·스레드별 상태)에서 찾아 고칩니다. 특히 두 번째 컨텍스트(공유 컨텍스트, 다른 스레드에서 `wglMakeCurrent`), `glFenceSync`/`glClientWaitSync`, 숨긴 창·오프스크린 컨텍스트에서의 동작을 확인합니다. 변환 피드백(`GL_RASTERIZER_DISCARD`)이 왜 꺼져 있는지도 A와 함께 풉니다.
C. **시험 프로그램 확장**(`nwoas-tests/p47-gl-smoke/` 또는 새 폴더, ARM64 exe): 한 번 실행으로 실기에서 판정에 필요한 것을 전부 내게 합니다.
   - `info`: 강제 설정 없이 컨텍스트를 만들고 판·GLSL·확장 전체 목록·주요 한계값(`GL_MAX_SAMPLES`, 텍스처·버퍼 한계 등)을 출력
   - `buffers`: 여러 크기(64 KiB~256 MiB)로 `glBufferData`/`glBufferSubData`/`glMapBufferRange`, 수백 개 반복 생성·삭제, 각 단계의 `glGetError`
   - `shared`: 주 컨텍스트와 공유하는 두 번째 컨텍스트를 다른 스레드에서 만들어 버퍼 생성·셰이더 컴파일·`glFenceSync`+`glClientWaitSync`, 주 스레드에서 그 결과 사용
   - `xfb`: 변환 피드백과 `GL_RASTERIZER_DISCARD`
   - `msaa`: 4x 멀티샘플 FBO에 그리고 resolve해서 값 확인
   - 각 시험은 `NWGL <시험> ... result=PASS|FAIL` 한 줄로 끝나고, 실패해도 다음 시험으로 넘어갑니다. 출력은 ASCII.
   - VM(Parallels OpenGL)에서 프로그램 자체가 도는 것을 확인합니다(사용자 세션에서: `prlctl exec "Windows 11" --current-user ...`).
D. **패키지**: `build-p48.sh`(build-p47.sh 바탕)로 판 **2782** 패키지를 처음부터 빌드합니다(`vm-share/media/nwoas/out/j274-full-<stamp>-p48/package/`, P47과 같은 8개 파일, 시험 exe는 결과물 폴더 맨 위에 `nwgl_probe.exe`로).
E. **기록**: `PATCHES.md`에 P48 절(원인과 근거 파일:줄, 바꾼 것, 빌드 기록, 파일·바이트·sha256 표, [빌드만, 실기 전]), `P48-driver.diff`.

## 실기 시험과 주고받기

- 실기(맥미니)는 지휘 세션만 돌립니다. 지휘 세션이 돌려야 할 시험과 "이 줄이 나오면 통과"를 `P48-HW-REQUEST.md`에 적으십시오(명령 줄, 필요한 환경 변수, 예상 출력).
- 지휘 세션이 실기 결과를 `P48-HW-RESULTS.md`에 적어 넣으면(다음 차례의 지시에 포함됨) 그것을 읽고 이어서 고칩니다.
- 코드만으로 원인이 확정되지 않는 항목은 추측으로 고치지 말고, 그것을 가르는 시험을 C의 프로그램에 넣고 `P48-HW-REQUEST.md`에 적으십시오.

## 끝났다는 기준 (빌드까지)

1. A의 원인이 코드 근거와 함께 `PATCHES.md`에 적혀 있고, 고친 코드가 들어가 있습니다.
2. B의 `GL_OUT_OF_MEMORY` 경로가 코드에서 확인돼 고쳐졌거나, 코드로 확정이 안 되면 가르는 시험이 C에 들어 있고 요청서에 적혀 있습니다.
3. C의 시험 프로그램이 VM에서 빌드·실행됩니다(다섯 시험 모두 줄을 냄).
4. D의 2782 패키지가 P47과 같은 수준으로 빌드됩니다(DriverVer 30.0.2782.0, STAMPINF/INF2CAT/SIGN 0, INFVERIF는 2781과 같은 수준). D3D UMD 4개와 KMD의 동작은 바꾸지 않습니다(바꿔야 하면 이유를 `PATCHES.md`에).
5. `P48-HW-REQUEST.md`, `PATCHES.md` P48 절, `P48-driver.diff`가 있고 작업 트리가 깨끗합니다.

막히면 막힌 지점의 오류 원문과 시도한 것을 `P48-NOTES.md`에 적으십시오.
