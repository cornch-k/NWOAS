# baton 과제 P47 — ARM64 OpenGL 드라이버(ICD)를 빌드해 패키지에 넣기 (판 2781)

이 문서가 과제 전문입니다. 이 저장소(`port-j274/gpu/driver-p15`, 원격 없음)에서 일합니다.

## 왜

목표는 M1 Mac mini의 Windows 11 ARM에서 Blender 같은 실무 프로그램이 도는 것입니다. Blender는 OpenGL 4.3 이상이 필요한데, 지금 설치된 드라이버(30.0.2780.0)에는 OpenGL 드라이버가 없어서 Windows의 소프트웨어 OpenGL 1.1로 떨어집니다.
우리 D3D10/11 사용자 드라이버는 이미 Mesa의 asahi gallium 드라이버를 품고 있고, 원본 프로젝트에는 같은 바탕 위의 32비트(x86) OpenGL ICD 소스와 빌드 스크립트가 있습니다. 이것을 ARM64로 빌드해 패키지에 넣는 것이 이번 과제입니다.

## 지금 상태 (확인된 사실)

- 설치판 INF `drivers/apple-agx/render-admission/AppleAgxRenderAdmission.arm64xwow.inf` 85~87줄은 `OpenGLDriverName=%13%\AppleAgxOpenGL64.dll`을 이미 등록하지만, 그 파일은 패키지에 없습니다(같은 파일 81~84줄 주석).
- 원본 x86 ICD 빌드 순서: `drivers/apple-agx/mesa/scripts/configure-x86-nir.ps1`(기본 `-Platforms windows`) → `build-x86-nir.ps1` → `build-asahi-runtime-closure.py --architecture x86` → `drivers/apple-agx/windows/icd/build-icd-x86.ps1`(libwgl·libmesa·libglsl·glapi + `mesa/winsys/agx_win32_*`·`agx_wgl_*` 등을 `libgallium_wgl.dll`로 링크) → `render-admission/scripts/build-driver.ps1 -WowOpenGLIcd`.
- 우리 쪽 빌드(`build-p45.sh`, `agx-build-p42/*.ps1`)는 Mesa를 `-Platforms '[]'`로 구성해 WGL 라이브러리가 없습니다. `configure-*-nir.ps1`은 이미 있는 폴더를 거절하므로 새 `-Name`이 필요합니다.
- `agx_wgl_icd.cpp`에는 x86 전용 분기가 있습니다(641줄, 917줄 근처).
- J274용 GPU 주소·풀 변경(P15~P45, `umd_gpuva_windows.c` 등)이 ICD 경로에서 컴파일된 적이 없습니다.
- 패치 기록은 `PATCHES.md`, 빌드 스크립트의 최신은 `build-p45.sh`(판 2780)입니다. P46은 다른 일(풀 나누기)에 예약돼 있으니 이번 것은 **P47, 판 2781**입니다.

## 빌드 환경

- 빌드는 이 맥의 Parallels 가상머신 "Windows 11"(ARM64, 창 없이 실행 중) 안에서 `prlctl exec "Windows 11" ...`로 합니다. VM 안 작업 폴더는 `C:\agx`입니다.
- 맥의 `~/Desktop/DEV/NWOAS/vm-share/media/nwoas`가 VM 안에서 `\\Mac\Home\Desktop\DEV\NWOAS\vm-share\media\nwoas`로 보입니다(읽기·쓰기 확인됨). **옛 스크립트에 박힌 `\\Mac\media\nwoas`는 지금 열리지 않습니다.** 새 스크립트는 위 경로를 쓰고, 옛 스크립트를 재사용할 때는 경로를 바꾼 사본을 만드십시오(옛 `build-p22.sh`~`build-p45.sh`와 `agx-build-p42/`의 기존 파일 내용은 고치지 말 것, 새 파일로).
- `build-p45.sh`가 하는 `rsync --delete`는 `.git`과 `.baton`을 빼고 하십시오.

## 지킬 것

1. 맥미니(시리얼 장치 `/dev/cu.usbmodem*`, `nwoas_scripts/`의 실행기·작업 통로·logs)는 건드리지 않습니다. 설치와 실기 시험은 지휘 세션이 합니다. 이 과제는 **빌드까지**입니다.
2. `git push`를 하지 않고 원격을 추가하지 않습니다. 이 저장소 밖에서는 `~/Desktop/DEV/NWOAS/vm-share/media/nwoas`(빌드 사본·결과물)만 씁니다.
3. 이미 있던 폴더·파일을 지우지 않습니다(VM의 `C:\agx\*` 기존 폴더, `vm-share/media/nwoas/out/`의 기존 결과물 포함. Windows는 대소문자를 구분하지 않습니다). 새로 만든 것만 정리합니다.
4. 프로세스를 `kill`/`pkill`로 정리하지 않습니다. VM 빌드는 한 번에 하나만 돌리고, 명령마다 시간 제한을 둡니다(예: `perl -e 'alarm 1800; exec @ARGV' prlctl exec ...`). 기록은 파일로 받고 끝부분만 읽습니다.
5. 맥에 프로그램을 설치하지 않습니다. VM 안에 무료 공식 빌드 도구가 더 필요하면 설치해도 됩니다.
6. KMD(`.sys`) 소스와 D3D UMD의 동작은 바꾸지 않습니다. 고쳐야만 ICD가 컴파일된다면 ICD 쪽에서만 영향이 나게 하고 `PATCHES.md`에 이유를 적습니다.
7. 빌드 성공을 동작 성공으로 적지 않습니다. 문서에는 [빌드만, 실기 전]으로 표시합니다.
8. 커밋 메시지나 문서에 AI 도구 이름을 넣지 않습니다.

## 끝났다는 기준

1. `build-p47.sh`(build-p45.sh를 바탕으로 한 새 파일)를 처음부터 한 번 돌리면 `vm-share/media/nwoas/out/j274-full-<stamp>-p47/package/`에 기존 파일 전부(`.sys`, UMD 4개, INF, cat)와 **`AppleAgxOpenGL64.dll`** 이 나옵니다. DriverVer 30.0.2781.0, STAMPINF/INF2CAT/SIGN 0, INFVERIF 결과는 2780과 같은 수준(`PATCHES.md`의 P45 절 참고).
2. `AppleAgxOpenGL64.dll`은 ARM64 PE이고 OpenGL ICD 진입점(`DrvCreateContext`, `DrvCreateLayerContext`, `DrvDeleteContext`, `DrvSetContext`, `DrvReleaseContext`, `DrvDescribePixelFormat`, `DrvSetPixelFormat`, `DrvSwapBuffers`, `DrvSetProcs`/`DrvGetProcAddress` 등 Mesa `libgallium_wgl`이 내보내는 것)을 내보냅니다. `dumpbin /headers /exports` 결과를 기록합니다.
3. INF가 이 파일을 복사 목록·원본 디스크 목록에 넣고, 기존 `OpenGLDriverName`·`OpenGLVersion`·`OpenGLFlags` 등록과 맞습니다. 32비트(`...Wow`) 등록은 넣지 않습니다(x86·x64 ICD는 다음 과제).
4. 작은 OpenGL 시험 프로그램(ARM64 exe, 소스는 `nwoas-tests/` 아래 새 폴더, VM에서 빌드)을 만듭니다: 창 없는(또는 숨긴 창) WGL 컨텍스트를 만들고 `GL_VENDOR`·`GL_RENDERER`·`GL_VERSION`·GLSL 판을 출력, 4.3 코어 컨텍스트 요청(`WGL_ARB_create_context`), 삼각형 하나를 FBO에 그려 `glReadPixels`로 값을 확인, 결과를 `NWGL ... result=PASS|FAIL` 줄로 냅니다. VM(가상 GPU)에서 실행해 프로그램 자체가 도는지만 확인합니다.
5. `PATCHES.md`에 P47 절(무엇을 왜 바꿨는지, 빌드 기록, 파일·바이트·sha256 표, [빌드만, 실기 전]), `P47-driver.diff`(바탕 2780 대비 소스 차이)를 남깁니다.
6. 저장소 작업 트리가 깨끗합니다(변경은 모두 커밋됨, 결과물 바이너리는 `.gitignore`로 빠짐).

막히면: 막힌 지점의 오류 원문과 시도한 것을 `P47-NOTES.md`에 적고 다음 차례가 이어받게 하십시오.
