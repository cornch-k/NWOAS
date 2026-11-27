# J274 패치 목록 (PATCHES)

결론: **J313 기본 빌드는 원본과 똑같이 두고, `/p:AppleAgxBoard=J274`(또는 `APPLE_AGX_BOARD_J274=1`)를 줄 때만 J274 값으로 바뀌게 했습니다.** 바꾼 것은 보드마다 다른 메모리 주소뿐입니다. GPU 전원·성능 표, 화면(DCP) 경로처럼 J274 실기기 값을 아직 모르는 것은 일부러 J313 값 그대로 두었습니다. 그래서 J274 빌드는 그 단계에서 **조용히 틀린 값을 쓰지 않고 오류로 멈춥니다.**

- 빌드가 되는 것은 GPU가 동작하는 것이 아닙니다. 아래 어느 것도 Mac mini에서 시험하지 않았습니다.
- 소스에는 모두 `NWOAS-J274 PATCH Pn` 주석이 붙어 있습니다. `grep -rn "NWOAS-J274" drivers/`로 찾을 수 있습니다.
- 전체 차이: `j274-patch.diff` (원본 `external/windows-on-m1/drivers/apple-agx` 대비, 14개 파일).
- 원본에는 **보드 번호(0x26)를 검사하는 코드가 드라이버 안에 없습니다**(grep 결과 없음). 0x26 검사는 하이퍼바이저(`m1n1_windows/src/hv_agx_retained_platform.c:454`)와 프로필 생성 도구(`tools/generate_agx_hwdata_profile.py:120`)에 있습니다. 그래서 드라이버 쪽 "0x22 받아들이기"는 보드 번호 비교가 아니라 아래 주소 값 교체입니다.

## 바꾼 것

| 번호 | 파일 | 바꾼 내용 | J313 기본 빌드 영향 | J274 값의 근거 |
|---|---|---|---|---|
| P1 | `shared/include/apple_agx_board.h` (새 파일) | 보드 선택 한 곳. 보드 번호, GPU 영역(gpu-region), 핸드오프(handoff), 공유 영역(shared) 시작 주소, HwDataB 안 GPU 영역 주소 위치(0xa78) | 없음(J313 값이 기본) | 아래 "J274 값" 표 |
| P2 | `shared/include/j313_agx_g2.generated.h:90,96,98,100` | `J313_AGX_G2_GPU_BASE`, `_SHARED_BASE`, `_HANDOFF_BASE`를 P1 값으로 | 없음(전처리 결과 같음) | P1 |
| P3 | `render-admission/include/j313_agx_abi_admission.generated.h:18,20` | `J313_AGX_ABI_ADMISSION_GPU_BASE`, `_HANDOFF_BASE`를 P1 값으로 | 없음 | P1 |
| P4 | `shared/src/apple_agx_config_snapshot.c:49`, `shared/src/apple_agx_regionc.c:133` | 하이퍼바이저가 넘겨 주는 구성 정보의 `GpuRegionBase`를 고정값 0x9fffb8000 대신 P1 값과 비교 | 없음(공백 하나 차이) | P1 |
| P5a | `shared/include/apple_agx_hwdata_profile.generated.h` (`AgxHwdataInputBytes39`) | ADT 입력 `gpu-region-base` 바이트를 J274일 때 0xbfffb8000으로 | 없음 | P1 |
| P5b | `shared/include/apple_agx_hwdata_profile.h` (`AgxHwdataMaterialize`) | J274일 때 HwDataB의 0xa78 위치에 J274 GPU 영역 주소를 씀 | 없음(`#if` 안) | [사실] 원본 HwDataB 바이트에서 0x9fffb8000이 0xa78에 딱 한 번 나옴. [가설, 높음] 그 자리가 m1n1 `AGXHWDataB.gpu_region_base`(`m1n1_windows/proxyclient/m1n1/fw/agx/initdata.py:1143,1372`) |
| P6 | `render-admission/AppleAgxRenderAdmission.vcxproj`, `render-admission/umd/AppleAgxRenderAdmissionUmd.vcxproj`, `windows/AppleAgx.vcxproj`, `render-admission/scripts/build-driver.ps1` | MSBuild 속성 `AppleAgxBoard`(기본 J313). J274이면 `APPLE_AGX_BOARD_J274=1`. 다른 값이면 빌드 오류. 스크립트에 `-Board J313|J274` 인자 | 없음 | — |
| P7 | `render-admission/AppleAgxRenderAdmission.vcxproj:25-28, 326` | `armasm64.exe` 경로가 `Hostx64`로 박혀 있던 것을, ARM64 빌드 기계(예: Windows 11 ARM64)에서는 `HostARM64`를 쓰게 함 | x64 기계에서는 그대로 | [사실] 원본 경로 `vcxproj:318`(원본 줄) |
| P8 | `render-admission/src/arm64_hypercalls_gnu.S` (새 파일) | 원본 `arm64_hypercalls.asm`(armasm 문법)과 같은 두 함수(`hvc #0x4d32`, `hvc #0x4d31`)를 clang 문법으로. macOS에서 clang으로 교차 빌드할 때용. MSBuild는 원본 `.asm`을 계속 씀 | 없음 | [사실] 이 맥북에서 Windows ARM64 COFF로 어셈블하고 역어셈블해 같은 명령 확인 |
| P9 | `render-admission/AppleAgxRenderAdmission.arm64only.inf` (새 파일), `render-admission/AppleAgxRenderAdmission.vcxproj` (Inf·FilesToPackage 조건) | `/p:AppleAgxArm64Only=true`이면 32비트(WOW64) D3D 드라이버·x86 OpenGL 파일 없이 ARM64 커널 드라이버 + ARM64 사용자 드라이버만 담은 패키지를 만듦. 원본 패키지는 x86 파일 두 개가 없으면 만들어지지 않음(원본 INF `:53-62,101-102`, vcxproj `FilesToPackage`) | 없음(속성을 안 주면 원본 INF·파일 목록) | 첫 J274 시험(펌웨어 켜기/끄기)에 x86 파일은 필요 없음 |
| P10 | `render-admission/AppleAgxRenderAdmission.kmdonly.inf` (새 파일), `render-admission/AppleAgxRenderAdmission.vcxproj` (Inf·FilesToPackage 조건) | `/p:AppleAgxKmdOnly=true`이면 사용자 드라이버(.dll)·OpenGL 없이 **커널 드라이버(.sys)만** 담은 시험 패키지를 만듦. INF에서 `UserModeDriverName`·`OpenGLDriverName`을 뺐고 장치 ID(`ACPI\APPL0002`)·서비스·`Supports64KBPages`는 그대로. 그쪽이 실제로 내보내는 ARM64 사용자 드라이버는 Mesa/Asahi 묶음(`NativeRuntimeProps`)이 있어야만 빌드되고, 그 묶음은 여기서 만들 수 없어서(BUILD-ATTEMPT-2 참고) 넣음. 원본에 없는 패키지 형태 | 없음(속성을 안 주면 P9/원본 INF·파일 목록) | 첫 J274 커널 드라이버 시험(펌웨어 켜고 멈추기)에는 사용자 드라이버가 필요 없음 [가설: D3D만 못 쓰고 커널 드라이버 시작에는 영향 없음, 실기기 확인 전] |
| P11 | `render-admission/scripts/build-driver.ps1`, `render-admission/scripts/verify-package-version.ps1` | `build-driver.ps1 -Arm64OnlyPackage`를 주면 32비트(WOW64) x86 OpenGL·x86 D3D 사용자 드라이버 없이 원본 G3 순서(사용자 드라이버 → 커널 드라이버 → 판 검사) 그대로 빌드하고, 커널 드라이버 단계에 `/p:AppleAgxArm64Only=true`(P9 INF)를 넘김. CRT assert 검사는 ARM64 사용자 드라이버만 대상. `verify-package-version.ps1`에 `-InfName`(기본값 원본 이름) 추가 | 없음(스위치를 안 주면 원본과 같이 `-WowOpenGLIcd`·`-WowUmd` 필수) | x86 두 파일은 x86 Mesa·x86 런타임 묶음을 따로 만들어야 해서 이번 빌드에서 뺌(BUILD-ATTEMPT-3) |
| P12 | `shared/include/apple_agx_hwdata_profile.generated.h`, `shared/include/apple_agx_hwdata_profile_j274.generated.h` (새 파일) | `APPLE_AGX_BOARD_J274`일 때 Mac mini 실측 13.5 ADT로 만든 Hwdata 프로필(`port-j274/gpu/hwdata-j274/`의 바이트 그대로 사본, 같은 기호·같은 include guard)을 고르고, 아니면 원래 J313 프로필 | 없음(J313 전처리 결과 바이트 동일 확인, `clang -E -P` 비교) | [사실] 실측 ADT 입력 `gpu-region-base` = 0xbfffb8000, HwDataB 0xa78 위치 값도 0xbfffb8000(P1·P5b 값과 같음). J313과 바이트 줄 69개 다름(전압 표·전원 한도) |
| P13 | `render-admission/scripts/build-driver.ps1` | `-KeepUmdDynamicCrt`를 주면 G3 사용자 드라이버 MSBuild에 `/p:OverrideDefaultRuntimeLibrary=true`를 더함. 설치형 WDK 10.0.26100의 `SetHybridCrtCl` 대상(`WindowsDriver.Common.targets:466-485`)이 프로젝트가 정한 `/MD`(`umd/AppleAgxRenderAdmissionUmd.vcxproj:140`, 링크 목록에 `msvcrt.lib;ucrt.lib;vcruntime.lib`)를 `/MT`로 바꿔, `/MD`로 만든 Mesa 묶음과 링크가 안 됨(LNK2038). 프로젝트 원래 의도인 `/MD`를 지키는 것 | 없음(스위치를 안 주면 원본과 같음) | [사실] 1차 G3 빌드 로그의 LNK2038 수십 건, 모든 CL 명령이 `/MT` |
| P14 | `shared/include/apple_agx_board.h`, `shared/src/apple_agx_config_snapshot.c`, `shared/src/apple_agx_regionc.c` | `APPLE_AGX_BOARD_J274`일 때 구성 정보 해독기와 RegionC 입력 검사가 기본 성능 단계 3(Asahi `t8103-j274.dts`, m1n1 `AGXHWDataA` 기본값, P12 Hwdata와 같음)과 J274 실측 전압 표(400,593,628,678,768,846,912 mV)를 받음. RegionC 바이트 자체는 바꾸지 않음 | 없음(J313 전처리 결과 토큰 동일, 원본 RegionC 시험 통과) | [사실] J274 13.5 ADT로 m1n1 RegionC 빌더를 돌리면 J313 오라클과 바이트가 같음(fnv1a64 0xc3bc91a9acf61290, `port-j274/gpu/regionc-j274`). P14 전에는 하이퍼바이저가 3을 주면 해독기에서, 1을 주면 RegionC 전압 검사에서 시작이 멈춤 |

### J274 값 (P1)

| 항목 | J313(원본) | J274(이 패치) | 구분·근거 |
|---|---|---|---|
| 보드 번호 | 0x26 | 0x22 | [사실] `nwoas_scripts/logs/appark-chainload-1558.log:49` |
| GPU 영역(gpu-region) | 0x9fffb8000 | 0xbfffb8000 | [사실] m1n1이 이 주소에 0x4000 크기 Normal-NC 영역을 잡음(13.5 부팅 `appark-chainload-1558.log:108`, Tahoe 부팅 `logs/usb-s159-20260909-234847.C3i6zw:68`). [가설, 높음] 그것이 GPU 영역이라는 점. J313도 같은 크기로 "8 GB 끝 - 0x48000"에 있음 |
| 핸드오프(gfx-handoff) | 0x9fff70000 | 0xbfff70000 | 위와 같음(`:109`, `:69`) |
| 공유 영역(gfx-shared-region) | 0x9fff78000 | 0xbfff78000 | [가설, 중간] J313의 "핸드오프 + 0x8000" 위치를 그대로 옮김. 우리 로그 어디에도 이 영역은 안 찍힘 |
| HwDataB 안 GPU 영역 위치 | 0xa78 | 0xa78 | P5b 참고 |

## 일부러 바꾸지 않은 것 (J274에서는 여기서 멈춤)

| 번호 | 무엇 | 어디(원본 줄) | J274에서 일어날 일 | 풀려면 |
|---|---|---|---|---|
| O1 | GPU 성능 단계 표: 단계 7개, 기본 1, 최대 6, 측정 주기 8 ms, 주파수·전압 7쌍 | `shared/src/apple_agx_config_snapshot.c:44-48`, `shared/src/apple_agx_regionc.c:125-140` | J274 값이 다르면 `STATUS_DEVICE_CONFIGURATION_ERROR`로 시작 실패 | 13.5 스텁에서 J274 ADT `/arm-io/sgx`의 `perf-states`, `gpu-perf-base-pstate`, `gpu-num-perf-states`, `gpu-power-sample-period` 읽기 |
| O2 | **(2026-11-16 P12로 J274 빌드는 실측 ADT 프로필을 씀. 아래는 P12 전 기록)** GPU 전원·온도 제어 입력 66개(`gpu-*`)와 HwDataA/B 바이트, 프로필 ID | `shared/include/apple_agx_hwdata_profile.generated.h:1505`(ID), `:1611`(입력 목록) | 하이퍼바이저의 `AgxHwdataInputsMatch`(`hv_agx_retained_platform.c:456-458`)가 J274 ADT와 하나라도 다르면 프로필을 거부 → 펌웨어 시작 거부. 팬이 있는 Mac mini는 전원 값이 다를 가능성이 큼 [가설] | J274 ADT를 떠서 생성 도구를 J274용으로 고쳐 다시 생성. 원본 도구는 0x26과 "J313" 문자열을 고정(`tools/generate_agx_hwdata_profile.py:100,120`) |
| O3 | RegionC 초기 설정 값 표(J313 ADT에서 만든 값) | `shared/src/apple_agx_regionc.c:54` 이후 `AppleAgxRegionCJ313Words`, 지문 `:6` | J274와 다르면 거부 | O2와 같은 ADT 덤프로 다시 생성 |
| O4 | 화면: 내장 패널 2560x1600 고정 | `shared/include/apple_agx_scanout.h:20,35-38,44-50`, `shared/include/apple_agx_post_display_route.h:22-25`, `render-admission/src/display.c:252-269`, `render-admission/src/lifecycle.c:465-475` | 정식 빌드는 UEFI 화면이 2560x1600이 아니면 `STATUS_GRAPHICS_INVALID_DISPLAY_ADAPTER`로 시작 실패. 우리 UEFI 화면은 1280x720(`plan-20261115/gpu.md:29`) | HDMI용 화면 경로를 새로 짜야 함(하이퍼바이저 화면 중개 + 드라이버, `port/gpu.md` P7). 펌웨어 시험 빌드(`-FirmwareQualification`)는 이 단계 전에 끝나므로 막히지 않음(`backend_platform_windows.c:8319`이 `lifecycle.c:399`의 플랫폼 시작 안에 있고, 화면 단계는 `:425` 이후) |
| O5 | 펌웨어 IO 매핑 표(SoC 레지스터 주소 10개) | `shared/include/apple_agx_firmware_io.h:33-38` | 같은 칩이라 같을 것 [가설, 높음] | J274 ADT로 확인 |
| O6 | 오래된 G2 개발용 드라이버 `windows/`, `admission/` | — | 쓰지 않을 예정이라 손대지 않음(공용 헤더 P2는 함께 적용됨) | — |
| O7 | `shared/tests/*`의 J313 기대값(0x9fffb8000 등) | 예: `shared/tests/apple_agx_config_snapshot_test.c:53` | J313 빌드에서는 그대로 맞음. J274로 빌드하면 일부러 틀림 | J274 값 확정 뒤 보드별 기대값으로 |

## 다른 담당(하이퍼바이저·ACPI)과 맞물리는 것

| 항목 | 내용 |
|---|---|
| 하이퍼바이저가 같은 소스를 씀 | 그쪽 하이퍼바이저는 드라이버 폴더를 `../../drivers/apple-agx/...` 상대 경로로 직접 포함함: `apple_agx_hwdata_profile.h`(`m1n1_windows/src/hv_agx_retained_platform.c:15`), `apple_agx_firmware_io.h`·`apple_agx_hwdata_profile_abi.h`(`hv_agx_power_mmio.c:16-17`), `shared/src/apple_agx_uat.c`·`apple_agx_uat_table.c`(`hv_agx_retained_tables.c:2-3`) 등. 새 하이퍼바이저 트리(`m1n1-gpu-s240`)도 **이 폴더의 패치된 파일**을 가리키고 같은 `APPLE_AGX_BOARD_J274=1`로 빌드해야 프로필 ID·입력 바이트·주소가 드라이버와 맞음 |
| 보드 번호 0x26 검사 | `hv_agx_retained_platform.c:454` — 하이퍼바이저 담당이 0x22를 받아야 함. 드라이버 쪽에는 `APPLE_AGX_BOARD_ID`로 값만 둠 |
| ACPI 장치 | 정식 드라이버는 `ACPI\APPL0002` 장치에 메모리 5개(GPU 레지스터, GPU 영역, 핸드오프, 중개 페이지 0x300000000, 예약 메모리)와 인터럽트 정확히 1개(889)가 있어야 시작함(`backend_platform_windows.c:2603-2662`). 우리 MacMini2020Pkg DSDT에는 AGX0가 없음(`apple_silicon_platforms_mu/Platform/MacMini2020Pkg/AcpiTables/DSDT.asl`, `APPL0100`·`APPL8900`만 있음). 초안: `acpi-draft/J274AppleAgxAbiAdmission.asl.inc` |

## P15 (NWOAS-J274, 2026-11-16) — J274 scanout: POST HDMI framebuffer + software scanout broker

J274(`APPLE_AGX_BOARD_J274`) 빌드에서만 적용. J313 빌드는 전처리 결과가 바뀌지 않음.

| 파일 | 변경 |
|---|---|
| `shared/include/apple_agx_scanout.h` | 기본 화면 상수(`APPLE_AGX_SCANOUT_J313_*`)를 1920x1080, 줄 간격 7680, 크기 0x7e9000으로. 맥미니 HDMI POST 화면 버퍼(S244 실측)와 다르면 post-display 경로가 거절 |
| `shared/include/apple_agx_fixed_panel_modes.h` | 모드 표를 {1920x1080} 하나로 |
| `render-admission/src/display.c` | 신호 정보를 CEA-861 1080p60(148.5 MHz, 2200x1125)으로 |
| `render-admission/src/scanout_windows.c` | 화면 중개 ABI v2(MMIO +0x400) 레지스터 접근을 드라이버 안 소프트웨어 상태로 처리. REGISTER_POOL은 맵해 둔 풀과 같을 때만 READY. PRESENT는 BGRA8888 1920x1080 표면을 풀에서 POST 화면 버퍼로 행 단위 복사하고 APPLIED·LATCHED 순번을 올림. LATCHED 인터럽트는 대기 교체(PendingValid)가 기록된 뒤 DPC → DxgkCbSynchronizeExecution 안에서 세우고 기존 ISR 경로(`AdmissionScanoutProcessInterrupt`)를 그대로 탐. 풀·화면 버퍼는 시작할 때 `MmMapIoSpaceEx(PAGE_READWRITE|PAGE_WRITECOMBINE)`로 맵, 정지·실패 때 해제 |

한계[가설]: PRESENT 복사(약 8 MB)가 호출 IRQL에서 일어남, 쓰기 결합 매핑 읽기 속도, 해상도는 1920x1080 고정, 화면 회전·여러 화면 없음.

## P16 (NWOAS-J274, 2026-11-16) — 복사를 별도 스레드로, 여러 CPU로 나눠 복사, 측정 기록

J274 빌드에서만 적용. 판 2746(측정만) → 2747(복사 스레드) → 2748(방식 비교) → 2749(분할 복사 + 자동 선택).

| 파일 | 변경 |
|---|---|
| `render-admission/src/scanout_windows.c` | PRESENT는 표면 검사와 위치 기록만 하고 복사는 하지 않음. 복사는 시작 때 만든 PASSIVE 시스템 스레드(우선순위 LOW_REALTIME)가 함: PRESENT 뒤 SoftKick → 깨우기 DPC → 스레드가 최신 표면을 복사 → LATCHED를 기존 DPC/ISR 경로로 올림. 복사는 그 스레드 + 도우미 스레드 7개로 1·4·8등분 가능. 처음 128회씩 세 방식을 재고 가장 빠른 방식으로 고정. 장치 키 `NwSoftPoolCached`(1이면 풀을 캐시 연결로 맵), `NwSoftOverlay`(1이면 진단 막대)를 시작 때 읽음. 측정값은 장치 키 `NwSoftStats`(16 QWORD)에 128회마다, 정지 때 한 번 더 씀 |

실측(맥미니, 1920x1080, 판별):

| 판 | 조건 | 1장 복사 평균 (ms) | 비고 |
|---|---|---|---|
| 2747 | 캐시 안 씀, CPU 1개 | 33.4 | PRESENT가 IRQL 10에서 불림 확인(2746까지는 이 수준에서 복사 → 그 CPU 정지) |
| 2747 | 캐시 씀, CPU 1개 | 25.9 | |
| 2748 | 캐시 씀, CPU 1개 | 21.2 | |
| 2748 | 캐시 씀, 읽기만 / 쓰기만 | 21.4 / 0.45 | 느린 쪽은 풀 읽기 |
| 2748 | 캐시 씀, CPU 4개 | 8.9 | |

[사실] 실행 중 `pnputil /restart-device`는 GPU 정리(retire·close·전원 끄기) 없이 다음 시작으로 넘어가 0xC0000483으로 실패함(2746·2747 모두). 실패 상태에서의 재시작, 설치 직후 시작은 정상. 판을 바꿀 때는 Windows를 재시작.
[가설] 풀 읽기가 느린 이유: 같은 물리 영역의 다른 CPU 맵(`pool_windows.c`, `physical_memory_windows.c`)이 쓰기 결합이라 Windows가 캐시 요청을 맞춰 바꾸는 것. 미확인.

DWM 설정(드라이버 밖): `HKLM\SOFTWARE\Microsoft\Windows\Dwm` `DisableDDisplay`=1. 없으면 DWM이 DDisplay 경로에서 UMD `PresentMultiplaneOverlay1`(E_NOTIMPL)를 부른 뒤 `CD3DDevice::GetPresentError`가 고른 0x889800d0으로 종료함(dwmcore 10.0.26100.7920 공개 심볼로 확인). 원본 windows-on-m1도 EXP951~1782 동안 같은 값을 씀.

## P17~P19 (NWOAS-J274, 2026-11-16) — 절전(모던 스탠바이) 대응

| 패치 | 판 | 파일 | 내용 | 근거 |
|---|---|---|---|---|
| P17 | 2753 | `render-admission/src/scheduler_windows.c` | `AdmissionDdiResetFromTimeout` 성공 시 `PagingRecordsUnsubmitted`를 0으로. 리셋 순간 화면 상태를 `NwResetDisplay`(장치 키)에 기록(RestartFromTimeout에서 씀) | [사실] 2752: 리셋 뒤 148건 남아 CPU 복사가 조건 62(STATUS_DEVICE_BUSY)로 실패 → explorer.exe 887a0005 무한 충돌 |
| P18 | 2754 | `render-admission/src/work_queue_windows.c` | 대기 수만 남고 큐·작업자·DPC·콜백이 모두 비어 있는 상태가 500ms 넘으면 남은 수를 버림(횟수는 `NwSoftStats[12]`) | [사실] 2753: 650건 남음. [가설] VidMm이 만들고 제출하지 않은 페이징 버퍼를 알리지 않음 |
| P18 | 2754 | `render-admission/src/scanout_windows.c` | 화면 숨김 중 받은 화면 전환을 다음 수직 틱에 완료로 알림(MPO PresentId 포함, `HiddenFlipPending`) | [사실] 2753: 숨김 중 보류 3건, GPU 작업은 모두 끝난 상태에서 VidSch가 어댑터 리셋 |
| P19 | 2755 | `render-admission/src/scanout_windows.c` | 화면 숨김 → 복사 스레드가 HDMI 화면 메모리를 검은색으로, 다시 보임 → 현재 표면을 다시 복사 | 절전 때 마지막 화면이 남던 문제. 실제 신호 끄기(DPMS)는 DCP 경로가 있어야 함 |

[사실] 2754에서 연속 두 번째 절전 뒤 펌웨어 Timeout(4ms) → RTKit 드레인 실패 → 리셋 3회 실패가 한 번 있었음. 이후 하이퍼바이저 g249D(GPU 예약 1GB)로 바꾼 뒤에는 콘치님 시험에서 재현되지 않음(원인 미확정).

## P20 (NWOAS-J274, 2026-11-16) — 하이퍼바이저 화면 서비스(DCP) 자동 선택, 화면 전원

| 파일 | 변경 |
|---|---|
| `render-admission/src/scanout_windows.c` | 시작 때 브로커 창의 MAGIC·ABI·CAPS를 읽어, ABI v2이고 CAPS에 `V2_PRESENT_CAPABILITIES`와 `CAP_DISPLAY_POWER`(1<<9)가 모두 있으면 하이퍼바이저 서비스 사용(`SoftActive`=0), 아니면 기존 복사 방식(P15~P19). 장치 키 `NwSoftForce`=1이면 항상 복사 방식. 고른 경로는 `NwScanoutPath`(1=하이퍼바이저 서비스, 2=복사), CAPS는 `NwScanoutHwCaps`에 기록. 서비스 경로에서 화면 숨김/보임은 PASSIVE에서 PresentGate(최대 250회×1ms)를 잡고 `AppleAgxScanoutSetPower`를 부름, 실패 수는 `PowerFailures` |
| `shared/include/apple_agx_scanout.h`, `shared/src/apple_agx_scanout.c` | `REG_POWER`(+0x9c), `CMD_SET_POWER`(4), `CAP_DISPLAY_POWER`, `AppleAgxScanoutSetPower`(순번 받기 → REG_POWER·REQUEST_SEQUENCE·COMMAND=4 쓰기 → RECEIPT/RESULT/APPLIED 확인) |

실측(2756판):

| 하이퍼바이저 | 고른 경로 | 결과 |
|---|---|---|
| g249D(서비스 없음) | 복사 | 바탕화면·작업 관리자 GPU 표시 정상(콘치님 확인) |
| g252H(서비스) | 하이퍼바이저 서비스 | 화면 출력·끄기/켜기 동작, 약 45초 뒤 Windows 0x124 |
| g252J(서비스, 인터럽트 우선순위 버그 수정) | 하이퍼바이저 서비스 | 31분 넘게 멈춤 없음, Windows가 쉬는 동안 화면 끄기 요청·완료 기록됨 |

0x124 원인과 수정은 하이퍼바이저 쪽 `port-j274/gpu/hv/README-dcp-s251.md` §10에 있습니다.

## P21 (NWOAS-J274, 2026-11-16) — 하이퍼바이저 화면 서비스가 확대 표시를 지원하면 해상도 여러 개 제공

J274 빌드에서만 적용. J313 빌드는 바뀐 파일 모두 `unifdef -UAPPLE_AGX_BOARD_J274` + 주석 제거 비교로 원본과 같은 코드임을 확인(`scanout_windows.c`·`apple_agx_scanout.h`의 차이는 P17~P20 것 그대로).

원본 rc106(J313 노트북 화면)과 같은 규칙입니다. 브로커 CAPS에 `CAP_SCALED_SOURCE`(1<<8)가 있으면 아래 표 전체를, 없으면 0번(1920x1080) 하나만 Windows에 알립니다. 0번이 아닌 모드는 하이퍼바이저가 DCP로 1920x1080 화면 안 가운데 사각형(가로세로 비율 유지, 기본값)에 맞춰 키워 보여 주는 방식입니다.

| 파일 | 변경 |
|---|---|
| `shared/include/apple_agx_fixed_panel_modes.h` | J274 표를 8개로: 1920x1080(기본), 1680x1050, 1600x900, 1440x900, 1280x800, 1280x720, 1024x768, 800x600 |
| `render-admission/src/scanout_windows.c` | `AdmissionScanoutScaledModes`: `SoftActive`(복사 방식)이면 무조건 FALSE. `AdmissionScanoutCommit`: 복사 방식에서 1920x1080/7680이 아닌 모드는 `STATUS_GRAPHICS_INVALID_VIDEO_PRESENT_SOURCE_MODE`로 거절 |
| `render-admission/src/display.c` | 확대 모드의 신호 정보를 J274 1080p60 기준으로: 블랭킹 +280/+45, HSync = 148500000×세로총합/(2200×1125) = 60×세로총합, VSync는 정확히 60 Hz 그대로. 원본 식은 J313 패널 주파수(266.63 MHz, 2642×1682)를 써서 J274의 60 Hz VSync와 맞지 않았음 |
| `shared/include/apple_agx_scanout.h` | 주석만(1920x1080은 기본 화면이자 확대 목적지) |
| `shared/tests/apple_agx_fixed_panel_j274_test.c` (새 파일) | J274 전용 호스트 시험(아래) |
| `render-admission/umd/tests/direct_flip_contract_test.c` | 기본 화면 크기·모드 수를 보드별 값으로(J313 값은 그대로) |

모드 표 (각 모드가 통과해야 하는 검사):

| 모드 | 줄 간격 (B) | 표면 크기 (B) | 64 KiB로 올림 (B) | 가로세로 유지 목적지 (x,y 너비x높이) |
|---|---|---|---|---|
| 1920x1080 | 7680 | 0x7e9000 | 0x7f0000 | 0,0 1920x1080 (그대로) |
| 1680x1050 | 6720 | 0x6baa80 | 0x6c0000 | 96,0 1728x1080 |
| 1600x900 | 6400 | 0x57e400 | 0x580000 | 0,0 1920x1080 |
| 1440x900 | 5760 | 0x4f1a00 | 0x500000 | 96,0 1728x1080 |
| 1280x800 | 5120 | 0x3e8000 | 0x3f0000 | 96,0 1728x1080 |
| 1280x720 | 5120 | 0x384000 | 0x390000 | 0,0 1920x1080 |
| 1024x768 | 4096 | 0x300000 | 0x300000 | 240,0 1440x1080 |
| 800x600 | 3200 | 0x1d4c00 | 0x1e0000 | 240,0 1440x1080 |

- 가로는 모두 16의 배수 → 줄 간격이 64의 배수(DCP 규칙), 세로는 모두 짝수 → 표면 크기가 128의 배수라 UMD의 128바이트 올림 크기와 KMD 화면 전환 검사(`Size == Stride × Height`)가 맞음.
- 1920x1080 자체가 64 KiB 배수가 아니라서(원본 EXP2055의 0xc0000141 원인), 화면 전환 주소 변환은 이미 64 KiB로 올린 길이를 씀(원본 d099a808이 이 트리에 있음). KMD 할당도 64 KiB로 올려 잡으므로 올린 길이가 할당 안에 들어감 — 시험으로 확인.
- 1366x768(줄 간격 5464, 64의 배수 아님)과 1920x1080보다 큰 모드는 넣지 않음.

복사 방식(P15~P19)은 모드 하나 그대로:

- [사실, 코드] 복사 방식 브로커가 돌려주는 CAPS는 `APPLE_AGX_SCANOUT_V2_PRESENT_CAPABILITIES`(0x7f) 고정이고 1<<8이 없음 → `Panel.Scanout.Capabilities`에도 없음 → `AdmissionScanoutScaledModes` FALSE → 모드 1개. P21에서 `SoftActive`면 CAPS와 상관없이 FALSE가 되도록 한 겹 더 막음.
- 복사 방식에서 다른 모드가 들어오면 세 곳에서 거절: `AdmissionScanoutCommit`(P21 새 검사), `AppleAgxFixedPanelCommitMode`(모드 1개 표), `AdmissionScanoutSoftPresent`(1920x1080/7680/BGRA가 아니면 INVALID_SURFACE).
- 복사 방식은 DEST_ORIGIN/DEST_SIZE(0xa0/0xa4)를 쓰지 않음(CAPS에 1<<8이 없으면 공용 코드가 쓰지 않음, 시험으로 확인).

P20 경로 선택: 새 하이퍼바이저 CAPS 0x37f에서 `(caps & want) == want`(want = 0x7f|0x200 = 0x27f)가 참 → 하이퍼바이저 서비스 선택. 0x37f에는 RGBA8888(1<<7)이 없으므로 RGBA 형식 전환은 지금처럼 거절됨.

호스트 시험(이 맥북 clang, `-std=c11 -Wall -Wextra -Werror`):

| 시험 | 보드 정의 | 결과 |
|---|---|---|
| `shared/tests/apple_agx_fixed_panel_test.c` | 없음(J313) | 통과 |
| `shared/tests/apple_agx_scanout_test.c` | 없음(J313) | 통과 |
| `render-admission/umd/tests/direct_flip_contract_test.c` | 없음(J313) | 통과 |
| `shared/tests/apple_agx_fixed_panel_j274_test.c` | `APPLE_AGX_BOARD_J274=1` | 통과 (정의 없이 빌드하면 `#error`로 거절) |
| `render-admission/umd/tests/direct_flip_contract_test.c` | `APPLE_AGX_BOARD_J274=1` | 통과 |

J274 시험 내용: 표 8개가 모든 검사(16 배수·짝수·64 배수·128 올림 = 표면 크기·64 KiB 올림이 할당 안·목적지 사각형) 통과 / 복사 방식 CAPS(0x7f)로는 모드 1개, 확대 모드 7개 모두 거절, DEST 레지스터 안 씀 / CAPS 0x37f로는 7개 모두 자기 크기와 가운데 사각형을 브로커에 씀, 기본 모드는 0,0 1920x1080을 씀 / 풀 끝 2 MiB에 800x600은 들어가고 1920x1080은 거절 / P20 경로 선택 식(0x27f·0x37f 선택, 0x17f·0x7f 안 함).
`apple_agx_fixed_panel_test.c`·`apple_agx_scanout_test.c`는 J313 값(2560x1600)을 직접 쓰는 원본 시험이라 J274 정의로는 빌드하지 않습니다(P15 이전부터 그랬음).

하드웨어에서만 알 수 있는 것:

- [가설] dxgkrnl이 하이퍼바이저 서비스 경로에서 8개 모드를 실제로 보여 주는지(원본은 EXP2053~2056에서 시작 전 모드 질의 문제를 고친 뒤에 됨, 그 수정은 이 트리에 있음).
- [가설] 하이퍼바이저가 DEST_ORIGIN/DEST_SIZE를 받아 DCP가 HDMI 1080p 출력 안에 검은 띠와 함께 맞춰 보여 주는지(하이퍼바이저 쪽 작업, 이 패치 밖).
- [가설] 확대 모드의 가상 신호 정보(1080p60 블랭킹을 그대로 붙인 값)를 Windows가 받아들이는지. HDMI 신호 자체는 하이퍼바이저가 1080p로 유지한다는 전제.
- [가설] 저장된 화면 설정이 확대 모드인 채로 복사 방식(서비스 없는 하이퍼바이저나 `NwSoftForce`=1)으로 부팅하면, 확대 모드 커밋이 거절되고 Windows가 1920x1080으로 되돌아갈 것으로 예상. 원본에서 CAP 없는 브로커와 같은 상황.
- 절전·화면 끄기(P19·P20)와 모드 변경이 겹칠 때의 동작은 시험하지 않음.

P21 실기기(2026-11-16, g253K): Windows 디스플레이 설정에 8개 해상도가 보였고, 1280x720(화면 가득)·1024x768(양옆 필러박스) 모두 정상 표시(콘치님 확인).

## P22 (NWOAS-J274, 2026-11-18) — 풀 창이 없을 때 일반 버퍼 한도를 16 MiB에서 구역 2 크기로

결론: **풀 창 없이(`NWOAS_AGX_POOL_IPA=0`) 도는 지금 구성에서는 D3D12 힙·버퍼·텍스처가 16 MiB를 넘으면 모두 E_OUTOFMEMORY였습니다.** P22는 그 한도를 일반 버퍼가 실제로 놓이는 구역 2의 크기(952 MiB)로 바꿉니다. J274 빌드에서만 적용되고, J313 빌드와 풀 창이 있는 구성은 원본과 같습니다. 판 2758.

| 파일 | 변경 |
|---|---|
| `render-admission/src/allocation_windows.c` `AdmissionGeneralMaximumBytes` | 풀 창이 있으면 원본처럼 풀 크기. 없으면(J274만) `Context->Memory.LocalAllocationBytes`(구역 2, 64 KiB 정렬)를 돌려줌. 원본은 이 경우 16 MiB(`ADMISSION_WIN32_ALLOCATION_LEGACY_MAX_BYTES`) |

왜 막혔나 [사실, 코드]:

| 단계 | 위치 | 하는 일 |
|---|---|---|
| 1 | `lifecycle.c:723` | UMD에 일반 버퍼 최대 크기로 `AdmissionGeneralMaximumBytes`를 알림 |
| 2 | `allocation_windows.c:81-92`(P21) | 풀 창이 없으면 16 MiB |
| 3 | `mesa/winsys/agx_win32_screen.c:114` | `Bytes > MaximumBytes`면 KMD를 부르기도 전에 거절 |
| 4 | `mesa/winsys/agx_d3d12_windows.cpp:1192` `AgxD3d12OwnerCreateBuffer` | `resource_create` 실패 → `E_OUTOFMEMORY` |
| 5 | `d3d12/agx_d3d12_ddi.cpp:2175` `CreateHeap` | 그 값을 그대로 돌려줌. D3D11 텍스처·버퍼도 같은 3단계에서 막힘 |

- 같은 때 DXGI는 전용 메모리 약 1 GB(구역 2 = 952 MiB)를 알려 주므로, 앱은 큰 힙을 만들려 합니다.
- 구역 2는 16 KiB 단위로 연속이고 처음부터 GPU 주소표에 모두 올라가 있습니다(`memory_runtime_windows.c` 시작 경로). 하이퍼바이저 GPU 주소 중개도 1 GiB까지 받습니다(`m1n1-gpu-hv2/src/hv_agx_gpuva_v5.h` `HV_AGX_GPUVA_V5_LOCAL_PAGES` 65536 × 16 KiB). 그래서 하이퍼바이저는 바꾸지 않았습니다.
- 셰이더·인코더 버퍼 한도는 그대로입니다.

빌드(Parallels VM, `build-p22.sh`, 실행 이름 j274g3v): `/W4 /WX` 통과, 경고 줄 수 2757과 같음(97), 테스트 서명(WDKTestCert, 2757과 같은 인증서), InfVerif 통과. VM 쪽 signtool 확인의 "신뢰하지 않는 루트"는 2757과 같은 결과입니다(맥미니는 이 인증서를 신뢰함).

| 파일 | 크기 (B) | sha256 |
|---|---|---|
| AppleAgxRenderAdmission.sys | 647880 | `6d83224d7cf6165d8c5947c36719d8655fa53288a2699cea5a3eeb85a6303ec2` |
| AppleAgxRenderAdmissionUmd.dll | 13502976 | `1a04727132f8e4c7d691406ebe47450fdc787235b9885b0e4a8a41fdcbfbd27c` |
| AppleAgxRenderAdmission.arm64only.inf | 3613 | `9c5d30ae7ae69e72ee8920300ec56caf80050a7d832b2f30329116fe62f1c055` |
| appleagxrenderadmission.cat | 3254 | `9c9006d578e697f134fa59b6478065560ee25e6cabf3235f77ea6c53dc4deb1c` |

결과물: `out/j274-full-20261118-1816-p22`. 차이: `P22-driver.diff`(2757 소스 묶음 대비, 이 파일 하나).

하드웨어에서만 알 수 있는 것:

- [가설] Cinebench 2026 UI가 요청하는 힙이 16 MiB보다 큼. 확인: `nwoas_scripts/gpucov/jobs/K4-cb26-ui.cmd`의 UMD 기록 `measure-d3d12-heap hr=0x8007000e`의 두 번째 값 × 64 KiB가 요청 크기.
- [가설] 큰 버퍼가 구역 2를 많이 차지하면 VidMm이 바탕화면 표면을 시스템 메모리로 내보냅니다. 그 내보내기·다시 들이기 경로가 큰 크기에서도 맞는지는 `K3-fill.cmd`(64 MiB × 최대 16개)로 확인해야 합니다.
- 952 MiB는 여러 앱을 함께 쓰기에는 작습니다. 진짜 해결은 풀 창(구역 3, 수요 기반 1 GiB+)이고, 하이퍼바이저 g248C 보호가 실기기에서 검증된 뒤에 켭니다(`research-20261118/gpu/GPU-REAL-DRIVER-PLAN.md`).

## P23 (NWOAS-J274, 2026-11-18) — 풀 구역이 없으면 D3D12의 "CPU 풀 직접 매핑"을 끔

결론: **2758 실기기(18:52)에서 Cinebench가 여전히 E_OUTOFMEMORY였던 진짜 원인은 D3D12 장치 내부 객체(native owner)가 처음 CPU 매핑에서 망가진 것입니다.** 그 매핑 방식은 "모든 쪽이 풀(구역 3)에 있음"을 증명해야 하는데, 풀 창이 없는 J274 구성에서는 절대 통과할 수 없습니다. P23은 KMD가 풀 유무를 UMD에 알리고, UMD는 풀이 있을 때만 그 방식을 기본으로 켭니다. 판 2759(P22 포함).

UMD 기록 풀이 (2758, Cinebench 프로세스, 시각 순서) [사실, 소스 대조]:

| 줄 | 값 | 뜻 | 소스 |
|---|---|---|---|
| `reject-cpu-pool-map hr=0x8007000e` | 40002340 / 3 / 01540000 / 11 | 할당 0x40002340의 CPU 매핑 증명 실패. 사유 3 = `AppleAgxG3WalkLeafAbsent`(GPU 주소 0x1101540000의 쪽이 GPU 주소표에 없음). 다시 들이기 시도 뒤에도 실패 → E_OUTOFMEMORY | `umd_win32_screen.c:1591` → `umd_gpuva_windows.c:2310`, 사유 표 `apple_agx_g3_copy_query_receipt.h:20` |
| `reject-batch hr=0x80004005` | 4 / 0x103e6 | 종류 4 = Asahi 백엔드 실패. 위치 = 파일 1(`agx_win32_asahi_bo.c`) 998줄 `native_map`의 `AgxWin32NativeBoMap` 실패. 이 뒤로 이 장치의 모든 버퍼 생성·매핑이 NULL | `agx_d3d12_windows.cpp:486`, `agx_win32_asahi_bo.h:148-152` |
| `measure-d3d12-heap-refused hr=0x8007000e` | 3 / 1 / 0x98a | 예비 경로(소유 객체 없음)의 거절 사유 3 = 크기 초과. CPU에서 보이는 힙, 0x98a × 64 KiB = 152.6 MiB. 예비 경로의 CPU 힙 한도는 UMD 상수 16 MiB(`kCpuVisibleMaximum`) | `agx_d3d12_ddi.cpp:2214-2224`, `:1768` |
| 성공한 `measure-d3d12-heap` | 0줄 | 정상 경로 힙이 한 번도 없음 → 처음부터 소유 객체가 없었음 | — |

- 이 방식(`DirectCpuPool`, `APPLE_AGX_D3D12_CPU_POOL_MAP`)은 D3D12 소유 객체에서 기본으로 켜져 있었습니다(`agx_d3d12_windows.cpp:1125`). 증명은 `POOL_ONLY` 질의(`gpuva_g3_windows.c:1908`)라 구역 2·1에 놓인 할당은 언제나 실패합니다.
- DWM 등 D3D11 경로는 이 방식을 쓰지 않아 지금까지 문제가 보이지 않았습니다.
- 따라서 2757의 회색 창도 같은 원인입니다. P22(16 MiB → 952 MiB)는 정상 경로에서 필요하지만 이번 실패의 첫 원인은 아니었습니다.

| 파일 | 변경 |
|---|---|
| `shared/include/apple_agx_win32_device_info.h` | 기능 비트 `AGX_WIN32_DEVICE_FEATURE_POOL_SEGMENT`(0x8), 아는 비트 목록에 추가 |
| `render-admission/src/lifecycle.c` | UMD 장치 정보 질의에서 풀 구역이 있으면 그 비트를 켬 |
| `mesa/winsys/agx_d3d12_windows.cpp` | J274: `DirectCpuPool` 기본값 = 풀 비트. 환경 변수 `APPLE_AGX_D3D12_CPU_POOL_MAP`가 정확히 `1`이면 켬, `0`이면 끔. J313은 원본 그대로 |

풀이 없을 때는 D3D12도 D3D11처럼 GPU 전용 기준 사본(구역 2) + 프로세스 메모리 CPU 사본 + 스테이징으로 CPU 쓰기를 옮깁니다(`umd_win32_screen.c:970-976`의 원래 분기).

빌드(`build-p23.sh`, 실행 이름 j274g3w): `/W4 /WX` 통과, 경고 줄 수 97(2758과 같음), WDKTestCert 테스트 서명, InfVerif 통과. 결과물 `out/j274-full-20261118-1859-p23`, 차이 `P23-driver.diff`(2758 소스 묶음 대비).

| 파일 | sha256 |
|---|---|
| AppleAgxRenderAdmission.sys | `471a9ee4b63a789e280120083f9a644147af7ce9f3e8c1d13252d499814848a9` |
| AppleAgxRenderAdmissionUmd.dll | `245ff6f3debc205e24b01c3edc5383abb4aedce7cb6c63a5412f05bbeaf70aee` |
| AppleAgxRenderAdmission.arm64only.inf | `5add533aa1e835f803fecab5e43bed736b16fca4cbdeda33dcd5e852a46a7548` |
| appleagxrenderadmission.cat | `be6aa4d191d2ca599c7778c41171b3c96cfc02212fdd6d73c3406d8bc2513702` |

하드웨어에서만 알 수 있는 것:
- [가설] 풀 없는 스테이징 경로에서 Cinebench 장치가 살아남는지. 2758에서도 재빌드 없이 `APPLE_AGX_D3D12_CPU_POOL_MAP=0`으로 같은 동작을 시험할 수 있음(`gpucov/jobs/K4b-cb26-ui-nopoolmap.cmd`).
- [가설] 152 MiB CPU 힙의 CPU 사본(프로세스 메모리)과 스테이징 비용.
- [가설] 라이선스 창 버튼이 안 보인 것도 같은 원인. 콘솔에 "No supported drawport type found"가 있어 Cinebench가 DirectX 그리기 자체를 포기했음.

## P24 (NWOAS-J274, 2026-11-18) — 기능 질의 기록(진단 전용, 동작 변화 없음)

결론: **Cinebench가 드라이버에 무엇을 물었는지 보려고, 켜야만 동작하는 기록을 넣었습니다.** 환경 변수 `APPLE_AGX_UMD_TRACE_CAPS=1`과 `APPLE_AGX_UMD_TRACE_FILE`이 함께 있을 때만 기록하고, 프로세스당 4000줄까지입니다. 판 2760(P23·P22 포함).

| 기록 줄 | 값 | 위치 |
|---|---|---|
| `measure-caps-d3d12` | 질의 종류, 크기, 답의 앞 8단어 | `d3d12/agx_d3d12_ddi.cpp` `GetCaps` 끝 |
| `measure-caps-d3d12-format` | DXGI 형식, 선택 지원 비트 | `CheckFormatSupport` |
| `measure-caps-d3d12-msaa` | 형식, 표본 수, 플래그, 품질 수준 | `CheckMultisampleQualityLevels` |
| `measure-caps-d3d11-adapter` | 런타임 Interface, Version | `umd.c` `OpenAdapter10_2` |
| `measure-caps-d3d11` | 질의 종류, 크기, 답의 앞 4단어 | Mesa `GetCaps`를 감싼 함수 |
| `measure-caps-d3d11-device` | Interface, Version, Flags | Mesa `CreateDevice`를 감싼 함수 |

- D3D11 쪽은 Mesa 프런트엔드(`MesaD3d10OpenAdapter10_2`)가 채운 표에서 `pfnGetCaps`·`pfnCreateDevice`만 기록용 함수로 바꿉니다. 기록이 꺼져 있으면 표를 바꾸지 않습니다.
- D3D12 앱의 `CheckFeatureSupport` 대부분은 런타임이 장치를 만들 때 한 번 물어 둔 값으로 답합니다. 그래서 이 기록은 "드라이버가 무엇을 알렸는가"이지 "앱이 무엇을 물었는가" 전체는 아닙니다.
- 빌드(`build-p24.sh`, 실행 이름 j274g3x): `/W4 /WX` 통과, 경고 줄 수 97, WDKTestCert, InfVerif 통과. 결과물 `out/j274-full-20261118-1932-p24`, 차이 `P24-driver.diff`(2759 대비).

| 파일 | sha256 |
|---|---|
| AppleAgxRenderAdmission.sys | `af299924550ff2c90d366e8a839db7b6a7b2b493e55f0f29886b29098942cf31` |
| AppleAgxRenderAdmissionUmd.dll | `5c64ba5734acf8b17e63109c4f0a11b915b6bb5f543a9e0e3fedb786aa23f4ad` |
| AppleAgxRenderAdmission.arm64only.inf | `2012d352600ddf30feb9caaff2469bd7e90f877159e04dc7552a3a5be6018681` |
| appleagxrenderadmission.cat | `cf20d36853b0adb934331f73cbb10d485c601f07dc76f89c3df5bb9f7f2bd72e` |

## P25 (NWOAS-J274, 2026-11-18) — D3D10/11 셰이더 기록과 DXBC 저장(진단 전용)

결론: **Cinebench의 UI는 D3D12가 아니라 D3D11 장치 두 개로 그려집니다(2760 K12: D3D12 그리기 0개).** D3D11 셰이더마다 한 줄씩 남는 기록과, 셰이더 코드를 파일로 저장하는 기능을 넣었습니다. 드라이버 동작은 바뀌지 않습니다. 판 2761(P24·P23·P22 포함).

| 기록·기능 | 값 | 위치 |
|---|---|---|
| `measure-d3d11-shader` (생성 성공) / `reject-d3d11-shader` (실패, 항상 기록) | 단계, 경로(0 TGSI, 1 DXBC→NIR 변환기, 2 없음), 버전 토큰, DWORD 수, FNV-1a 해시, 생성 여부, 변환기 오류 opcode, 오프셋 | VS·GS·PS: Mesa `Shader.cpp` 오버레이 `AgxD3d10CreateShaderState`(`mesa/scripts/build-native-asahi-state.py`). CS·HS·DS: `mesa/d3d11/agx_d3d11_ddi.cpp`. 구현 `mesa/winsys/agx_d3d10_windows.cpp` `AgxD3d10WindowsShaderRecord` |
| DXBC 저장 | `APPLE_AGX_D3D_SHADER_DUMP=1` → `C:\NWOAS\gpucov\dxbc\<단계>-<해시>.bin`(`APPLE_AGX_D3D_SHADER_DUMP_DIR`로 바꿈), 프로세스당 200개, 있는 파일은 덮지 않음 | 같은 함수 |

이미 있던 것(새로 만들지 않음) [사실, 코드]:
- Mesa `SetError`는 모두 `reject-seterror fn=<함수> line=<줄>`로 남습니다(오버레이 `AgxSetErrorWithOrigin`). 셰이더 생성 실패와 D3D11 그리기 거절(`Draw*`의 E_NOTIMPL)도 여기로 옵니다. 2760 Cinebench 기록에는 이 줄이 0개였습니다.
- 대상 없는 그리기는 `reject-no-target`. 0개였습니다.
- `APPLE_AGX_D3D_SHADER_NIR=1`이면 SM4 셰이더도 TGSI 대신 변환기로 보냅니다(비교용).
- `APPLE_AGX_UMD_DDI_TRACE=1`이면 D3D11 `Draw*`·리소스·SRV 호출마다 `ddi-` 줄이 남습니다.

빌드(`build-p25.sh`, 실행 이름 j274g3y): `/W4 /WX` 통과, 경고 줄 수 97, WDKTestCert, InfVerif 통과, VM 소스에 P25 오버레이가 들어간 것 확인. 결과물 `out/j274-full-20261118-1955-p25`, 차이 `P25-driver.diff`(2760 대비).

| 파일 | sha256 |
|---|---|
| AppleAgxRenderAdmission.sys | `6895ecb65d67e4bcf77d39aecdae972749c8766cd52f79141243dd4163e91c03` |
| AppleAgxRenderAdmissionUmd.dll | `576257d6723cf135244e9142a83398d97756bbbeb36983d67005cd754638c2f3` |
| AppleAgxRenderAdmission.arm64only.inf | `e230a10f4c2bc23880e3e2c4fe77e6e81e06e340f62038265e3b2612961d78b1` |
| appleagxrenderadmission.cat | `a59856382bf0ae5aa43838e58766e9b2cbf9a61b09d0b61a70c8b59e20111acb` |

## P26 (NWOAS-J274, 2026-11-18) — D3D11 그리기 상태 기록과 셰이더 입출력 신호 저장(진단 전용)

결론: **2761에서 Cinebench의 D3D11 셰이더 22개(VS 4.0, PS 4.0)는 TGSI 경로와 변환기 경로 모두에서 문제없이 만들어졌고, 버튼은 두 경우 모두 그려지지 않았습니다.** 그래서 셰이더 변환이 아니라 그리기 상태나 자원 문제를 의심하고, 그리기마다 묶인 상태를 남기는 기록을 넣었습니다. `APPLE_AGX_D3D_DRAW_STATE=1`일 때만 동작하며, 꺼져 있으면 함수 표를 바꾸지 않습니다. 판 2762(P25~P22 포함).

| 기록 | 값 |
|---|---|
| `measure-d3d11-blend` | 객체, A2C, 독립 섞기, RT0 섞기·논리 연산 켬, 원본·대상 계수와 연산(색·알파), 논리 연산, RT0 쓰기 마스크, RT1~7 마스크 |
| `measure-d3d11-raster` | 객체, 채우기, 컬링, 앞면 방향, 깊이 바이어스, 깊이 자르기, 가위 켬, MSAA, AA 선, 강제 표본 수, 보수적 래스터 |
| `measure-d3d11-dsa` | 객체, 깊이 켬·쓰기·비교, 스텐실 켬·앞뒤·마스크, 앞면 연산·비교 |
| `measure-d3d11-shader-sig` | 단계, 해시(P25와 같은 방식), DWORD 수, 버전, 입력·출력 수, 항목(시스템 값·레지스터·마스크) 최대 10개씩 |
| `measure-d3d11-drawstate` | 순번, 그리기 종류, 정점 수, 인스턴스 수, 묶인 섞기·래스터·깊이 객체, 표본 마스크, 스텐실 기준값, 뷰포트 0, 가위 사각형 0, 색 대상 수·형식·폭, 깊이 형식, VS·PS 해시, PS SRV0 형식, 도형, 프레임버퍼 크기. 처음 1500개, 그 뒤 50개마다 |
| `<단계>-<해시>.sig` | `APPLE_AGX_D3D_SHADER_DUMP=1`일 때 셰이더 토큰(`.bin`) 옆에 입출력 신호를 저장. 나중에 VM·WARP에서 같은 셰이더를 다시 돌리는 데 씀 |

- 위치: `mesa/d3d11/agx_wddm2_ddi.cpp` `namespace drawstate`. `AgxWddm2_0FillDeviceFuncs` 끝에서 설치합니다.
- 빌드(`build-p26.sh`, 실행 이름 j274g3z): `/W4 /WX` 통과, 경고 줄 수 97, WDKTestCert, InfVerif 통과. UMD 안에 새 기록 이름 문자열이 들어간 것 확인. 결과물 `out/j274-full-20261118-2014-p26`, 차이 `P26-driver.diff`(2761 대비).

| 파일 | sha256 |
|---|---|
| AppleAgxRenderAdmission.sys | `b04ebf49312c06a73252eec35657c22f6a7d9ccbc0bb4313de8bffd682d9b2ff` |
| AppleAgxRenderAdmissionUmd.dll | `f9ec583945226f772307b2b2da207f775cc3de6b65db038c65a9799245256f0a` |
| AppleAgxRenderAdmission.arm64only.inf | `7d9b08b4220306bcab36c97e7a085ae3f511952c10a55c6ea2a02d6b7e673b8d` |
| appleagxrenderadmission.cat | `8622e3b34a1127543663fcd8ab72b533fbb37168dc4f3e11dde109946d71d6f1` |

## P27 (NWOAS-J274, 2026-11-18) — D3D11 상태 비교 스위치(진단 전용)

결론: **2762 실기기에서 Cinebench는 WARP(K18)에서는 버튼까지 모두 보이고 우리 D3D11에서는 안 보였습니다. D3D12는 원인이 아니었습니다(K22).** 어느 상태가 그리기를 안 보이게 만드는지 앱에서 직접 가르려고, 프로세스별로 앱이 요청한 상태를 바꾸는 스위치를 넣었습니다. 켜지 않으면 동작은 2762와 같습니다. 판 2763.

| 환경 변수(=1) | 바꾸는 것 |
|---|---|
| `APPLE_AGX_D3D11_CULL_NONE` | 모든 래스터 상태의 컬링을 끔 |
| `APPLE_AGX_D3D11_FLIP_FRONT` | 앞면 방향(FrontCounterClockwise)을 뒤집음 |
| `APPLE_AGX_D3D11_SCISSOR_OFF` | 가위 사각형을 끔 |
| `APPLE_AGX_D3D11_BLEND_OFF` | 모든 RT의 섞기·논리 연산을 끄고 쓰기 마스크를 0xf로 |

- 하나라도 켜면 기록에 `measure-d3d11-knobs {비트}`가 한 번 남습니다. 위치: `mesa/d3d11/agx_wddm2_ddi.cpp` `namespace drawstate`. 그리기 상태 기록(P26)은 `APPLE_AGX_D3D_DRAW_STATE=1`일 때만 남깁니다.
- 빌드(`build-p27.sh`, 실행 이름 j274g4a): `/W4 /WX` 통과, 경고 줄 수 97, WDKTestCert, InfVerif 통과, UMD 안에 새 문자열 확인. 결과물 `out/j274-full-20261118-2107-p27`, 차이 `P27-driver.diff`(2762 대비).

| 파일 | sha256 |
|---|---|
| AppleAgxRenderAdmission.sys | `98f74ec94cab9e7dab4bc94241d83cb560ec6a466626a2f649487da96181f907` |
| AppleAgxRenderAdmissionUmd.dll | `b698f83c61b85eb79178947ba149b43ec5e147029567430edf5f6a79117bebd7` |
| AppleAgxRenderAdmission.arm64only.inf | `d519027f1d67159192a6120d8dbb50e666d3e9c9c0cd91af4eb7cfe0f47753e9` |
| appleagxrenderadmission.cat | `7dc7423bff5367e7f15fd9535b657f9854c15c4f565f512ebc87d4616bf6d089` |

## P28 (NWOAS-J274, 2026-11-18) — 크기 고정 없는 구형 블릿 화면 내보내기, 원래 해상도를 부팅 화면에서 얻음

결론: **2763 K25에서 구형 블릿 스왑체인 창에 그림이 안 나온 원인은 UMD의 DXGI Blt가 2560x1600(맥북 화면)일 때만 받도록 박혀 있던 것입니다.** 맥미니에서는 창 크기 버퍼로 오는 Blt가 전부 E_INVALIDARG로 거부됐습니다(코드로 확인, 실기기 확인은 2764 K25b). 같은 김에 드라이버 전체에서 화면 크기 숫자를 없앴습니다. 판 2764.

바꾼 것:

| 위치 | 전(2763) | 후(2764) |
|---|---|---|
| UMD `_Blt`(덧씌움 스크립트) | 대상 사각형이 0,0-2560,1600, 플래그 0x8, 두 리소스 모두 프레젠테이션일 때만 | 호출의 대상 사각형(대상 크기로 자름), 플래그 0x1·0x2·0x4·0x8 조합, 아무 텍스처 리소스. Stretch면 GPU로 늘임(선형), 아니면 1:1 |
| UMD `Blt1` | 원본 부분 사각형이면 E_NOTIMPL | 원본·대상 사각형 모두 받음 |
| UMD `_Present`·`Present1` | hDstResource≠0, AllowTearing, 간격 2~5 거부 | 대상이 있으면 원본을 대상 크기로 GPU 블릿한 뒤 대상을 내보냄. Blt/Flip + AllowTearing·AllowFlexibleRefresh·NoScanoutTransform, 간격 0~5 받음 |
| winsys 블릿(`AgxD3d10WindowsPresentationBlt`, CopyResource) | 2560x1600 상자 | 리소스 자신의 크기. 새 범용 함수 `AgxD3d10WindowsResourceBlt` |
| KMD 화면 블릿 형식 | 원본·대상 모두 21(A8R8G8B8) | 대상 22(X8R8G8B8)도 받음(원본 21·22). A8 대상에 X8 원본은 계속 거부 |
| 원래 해상도 | 빌드 상수(J274 1920x1080, J313 2560x1600) | 시작 때 POST 화면 크기를 채택(`AppleAgxScanoutNativeAdopt`). POST가 없으면 스캔아웃 중개자의 QUERY 값 |
| 늘여 보이는 모드 목록 | 보드별 고정 표 | 후보 목록 중 원래 해상도 안에 들어가는 것만. 1920x1080·2560x1600에서는 2763과 같은 목록 |
| 모니터 신호 정보 | 보드별 고정 활성 크기 | 활성 크기 = 모드 크기, 보드별 블랭킹·주사율만 남김. 1920x1080(J274)·2560x1600(J313)에서는 2763과 같은 값 |
| GDI 화면 대상 검사 | 원래 해상도와 같아야 함 | 현재 확정된 모드와 같아야 함 |
| UMD 주 화면·다이렉트 플립 검사 | 고정 모드 표 | 선형 32비트 규칙(너비 16의 배수, 높이 짝수, 8192 이하). 현재 주 화면과 같은 크기여야 하는 짝 검사는 그대로 |

새 기록(UMD 기록, 거부 기록만 켜도 남음): `measure-dxgi-blt`(앞 12번: 플래그, 대상 사각형, 두 리소스 크기·형식), `measure-dxgi-blt1`, `measure-dxgi-present-dst`, `reject-dxgi-present`, `reject-dxgi-present-source`, `reject-dxgi-present-dst`, `reject-dxgi-present-dst-copy`, `reject-dxgi-blt1*`. 기존 `reject-BltDXGI`도 남습니다.

해상도 숫자 감사(드라이버 트리, tests·one-shot·icd 제외):

| 남긴 곳 | 이유 |
|---|---|
| `shared/include/apple_agx_fixed_panel_modes.h` 후보 목록 | 늘여 보이는 모드의 후보일 뿐이고 원래 해상도로 걸러서 냅니다. 모니터가 알려 주는 모드 목록(EDID·DCP)을 KMD가 받는 길이 아직 없습니다 |
| `render-admission/src/display.c` 블랭킹·주사율 | 크기가 아니라 보드별 화면 타이밍입니다(J274 CEA 1080p60 블랭킹, J313 EXP495 측정값) |
| `shared/include/apple_agx_exp208_framebuffer.h`, `shared/src/apple_agx_exp208_framebuffer.c`, `render-admission/src/render_backend_image.c` | macOS에서 잡아 온 2560x1600 GPU 명령 묶음(EXP208)을 다시 돌리는 시험 경로입니다. 크기는 그 명령 묶음의 성질입니다 |
| `render-admission/src/render_dynamic_output.c` | 알려진 시험 렌더(2560x1600·16x16)의 기대값 표입니다 |
| `mesa/compiler-host/agx_vs_fs_fixture.c` | 맥에서만 도는 컴파일러 시험 고정값입니다 |
| `apple_agx_scanout.c` 8192 상한 | D3D 텍스처 최대 크기입니다 |
| 0x640 등(firmware_io, g4_builder, render_dynamic_overlay), 1080·1200·1920·2160(render_template.generated, indirect-stream 셰이더) | 해상도가 아니라 오프셋·배열 길이입니다 |

알려진 한계:
- 실행 중에 다른 원래 해상도의 모니터로 바꿔 꽂으면, 원래 해상도는 부팅 때 값으로 남습니다(DCP가 늘여 보냄). 부팅 때 꽂힌 모니터는 그 크기를 씁니다.
- 하이퍼바이저(m1n1) 쪽 DCP 서비스가 1920x1080 밖의 원래 해상도를 받는지는 이 트리 밖이라 확인하지 않았습니다.
- `tests/`의 호스트 시험(고정 표·상수를 확인하는 것)과 `windows/one-shot/apple_agx_d3dkmt_render.c`는 고치지 않았고 이 빌드에 들어가지 않습니다.
- KMD `DdiPresent`는 여전히 Flags.Value==1(Blt만)일 때만 블릿을 만듭니다.

- 빌드(`build-p28.sh`, 실행 이름 j274g4b): 성공, 판 30.0.2764.0. 결과물 `out/j274-full-20261118-2150-p28`, 차이 `P28-driver.diff`(2763 대비, 15개 파일).

| 파일 | sha256 |
|---|---|
| AppleAgxRenderAdmission.sys | `f03d37865c6c990fe407a2667681e2d9c683cc6c2c845a39932e895aeae845b0` |
| AppleAgxRenderAdmissionUmd.dll | `5e5a04020792a2129204bf6a708d80087381c5214c480e5d15dc2c8b2983ea47` |
| AppleAgxRenderAdmission.arm64only.inf | `9b6d481fa71790e617784e9f59b4bd858e0cade689123666ec99e1fb522cef1e` |
| appleagxrenderadmission.cat | `13ca9e5c3fc2bd12500f266383fbab4d76538ff7973ae1a4b45ffb8274a72791` |

## P29 (NWOAS-J274, 2026-11-18) — 블릿 방식 프레젠트가 끊기는 곳을 찾는 기록(진단 전용)

결론: **2764 실기기에서 DXGI는 블릿 스왑체인을 UMD `pfnPresent`(Blt, 대상 없음)로만 보냈고, UMD는 `pfnPresentCb`에서 S_OK를 받았습니다. 그런데 KMD `DdiPresent`에는 Blt가 오지 않았습니다.** dxgkrnl이 창의 리디렉션 표면으로 옮기는 단계에서 끊기므로, 그 단계에 걸리는 DDI를 모두 기록하도록 했습니다. 동작은 2764와 같습니다. 판 2765.

| 기록 | 위치 | 내용 |
|---|---|---|
| `Wom1PresentDdiRing` | KMD `DdiPresent` | 최근 16번: pid, 컨텍스트 플래그, 프레젠트 플래그, 원본·대상 수, 포인터 비트, 사각형, 원본·대상 {w,h,형식,종류}, 결과. DWM의 MMIO 플립은 수만 셉니다 |
| `Wom1StdAllocRing` | `GetStandardAllocationDriverData` | 모든 호출: 종류, 표면 {w,h,형식,GDI 종류,GDI 플래그}, 결과 |
| `Wom1OpenAllocRing` | `OpenAllocation` | 처음 48번과 모든 실패: pid, 수, 우리 설명 {w,h,형식,종류,피치} |
| `Wom1CreateAllocRing` | `CreateAllocation` | 실패만: pid, 플래그, 사설 데이터 앞 8단어 |
| 레지스트리로 켜는 UMD 기록 | `HKLM\SOFTWARE\NWOAS\AgxUmdTrace` (Dir, Process, RefusalsOnly) | 환경 변수를 줄 수 없는 프로세스(dwm.exe, Edge GPU 프로세스). 2초마다 확인, 키를 지우면 꺼짐, 파일당 16 MiB 상한 |
| `measure-dxgi-entry_*`, `measure-dxgi1-*` | UMD DXGI 진입점 전부 | 각 함수의 첫 8번 |

- 기록 링은 PASSIVE에서 처음 48번, 그 뒤는 실패(최대 64번 더) 또는 1초에 한 번만 레지스트리에 씁니다. 반환값은 바꾸지 않습니다.
- 빌드(`build-p29.sh`, 실행 이름 j274g4c): 성공, 판 30.0.2765.0. 결과물 `out/j274-full-20261118-2215-p29`, 차이 `P29-driver.diff`(2764 대비, 6개 파일).

| 파일 | sha256 |
|---|---|
| AppleAgxRenderAdmission.sys | `fc34e4f9ed7571ba40f467877607f3260cec3747312a1db24fa18e7e936ad9b7` |
| AppleAgxRenderAdmissionUmd.dll | `7d92c273948cccc4146e5ed76b9070e19f85e717141a804799e03467b5deaba5` |
| AppleAgxRenderAdmission.arm64only.inf | `4a7e333a34bad865cf4b79e9232dae333c7d08c0e599bc9a58b346439d5186ed` |
| appleagxrenderadmission.cat | `7a06ba2383664588d71920abce1a5565a053116de5059eb9c6dc9d7d6177e300` |

## P30 (NWOAS-J274, 2026-11-18) — 스테이징 표준 할당 지원

결론: **2765 `Wom1StdAllocRing`에서 `GetStandardAllocationDriverData` 112번 중 108번이 STAGINGSURFACE(종류 3) 요청이었고, 전부 c000000d로 거부됐습니다(pid 0x290).** 우리 KMD는 공유 주 화면·그림자·GDI 표면 세 종류만 받았습니다. 판 2766에서 스테이징 표면을 받습니다.

- 스테이징 표면(`pCreateStagingSurfaceData`: 너비·높이 입력, 피치 출력): 주어진 크기의 선형 32비트, CPU에서 보이는 표면입니다. 형식은 현재 확정된 모드 형식이고, 없으면 A8R8G8B8입니다. 배치는 그림자 표면과 같습니다(종류 `STAGING_CPUVISIBLE`, 클래스 0의 CPU 가시 할당은 aperture 세그먼트, EXP837-839). 피치는 16바이트 정렬이고 크기는 피치×높이입니다.
- Lock DDI는 추가하지 않았습니다. WDDM 2 GPUVA에서 CPU 가시 aperture 할당은 dxgkrnl이 직접 대응시키고, 같은 배치의 그림자 표면이 이미 이 경로를 씁니다.
- GPUVA 프레젠트 블릿(`AdmissionPresentBltExecuteGpuvaSeparate`)은 KMD가 CPU로 페이지 표를 따라 복사하므로, 대상이 aperture여도 GPU 작업이 되지 않습니다.
- 기록 링(`Wom1StdAllocRing`)이 스테이징 표면의 너비·높이·피치도 남깁니다.
- 빌드(`build-p30.sh`, 실행 이름 j274g4d): 성공, 판 30.0.2766.0. 결과물 `out/j274-full-20261118-2226-p30`, 차이 `P30-driver.diff`(2765 대비).

| 파일 | sha256 |
|---|---|
| AppleAgxRenderAdmission.sys | `3aa3d9c615b0e860f1ae2f3d546c424aae3b3759c4fb0f99fba77da40fa38196` |
| AppleAgxRenderAdmissionUmd.dll | `7ad9aaab7f86be5976be6a75eddb978a0fac1498c2990e4ba814eecca5893e00` |
| AppleAgxRenderAdmission.arm64only.inf | `daea6d8bf26be0601c19d2348ec57076f6eb499694175ada81f5cecd0efdbab5` |
| appleagxrenderadmission.cat | `e77a75f5cbabdd96d287a4522c14e7ec3702da2369e27214c17d491b046d9bdd` |

## P31 (NWOAS-J274, 2026-11-18) — 레지스트리로 켜는 UMD 기록 고침(진단 전용)

결론: **2765·2766에서 레지스트리 키는 64비트 보기에 제대로 있었는데 DWM·Edge 기록 파일이 하나도 생기지 않았습니다.** 기록은 64 KiB 버퍼에 모았다가 250 ms가 지나거나 거부 줄이 나올 때만 파일에 씁니다. 그래서 FATAL로 죽는 Edge GPU 프로세스는 버퍼를 비우지 못했고, DWM의 프레젠트 측정은 2의 거듭제곱 번째 호출에만 남아 오래 돈 DWM에서는 줄이 거의 안 나왔습니다 [코드로 본 설명, 실기기 확인은 2767 K34]. 판 2767.

- 레지스트리로 켜지면 모든 줄을 바로 씁니다(`APPLE_AGX_UMD_TRACE_SYNC`와 같은 동작).
- 켜지는 순간 파일에 `measure-trace-armed registry` 한 줄을 씁니다. 빈 실행에서도 키를 읽었는지 알 수 있습니다.
- `Dir`에 파일을 만들 수 없으면 그 프로세스의 `%TEMP%`에 같은 이름으로 씁니다.
- 빌드(`build-p31.sh`, 실행 이름 j274g4e): 성공, 판 30.0.2767.0. 결과물 `out/j274-full-20261118-2245-p31`, 차이 `P31-driver.diff`(2766 대비, umd_runtime_device.c 하나).

| 파일 | sha256 |
|---|---|
| AppleAgxRenderAdmission.sys | `ff6548ee918b1054d7d896799a9e83d12fab6b8e05b24b1566110dd64e9bcf5f` |
| AppleAgxRenderAdmissionUmd.dll | `7f94aff1ef60ef6e7e4005cbde3c5bbbe4470b4476d18ff7328aeb6fdd126558` |
| AppleAgxRenderAdmission.arm64only.inf | `ac40372ca8ec392c6eedb5e96321190579862c6c23bfdd1cf23f7b2bac5a41c9` |
| appleagxrenderadmission.cat | `458bc5e3821a0996b39512ecb8ca5a4ae2010ea42e76f7b2884563e25196858c` |

## P32 (NWOAS-J274, 2026-11-18) — D3D11.1 공유 형식 지원, 생성 실패가 장치 제거로 번지지 않게 함

결론: **2767 K35에서 공유 R10G10B10A2 텍스처 생성이 거부되었고, 그 거부를 E_INVALIDARG로 런타임에 알려서 장치가 제거됐습니다. 그 뒤 모든 호출이 DXGI_ERROR_DEVICE_REMOVED였습니다.** Chromium GPU 프로세스가 죽는 모양과 같습니다 [가설, 2768 K34·K23로 확인]. 판 2768.

| 바꾼 것 | 전 | 후 |
|---|---|---|
| 공유·프레젠트 텍스처 형식(umd.c `AdmissionUmdSharedStorage`) | BGRA8, RGBA8, A8 | + BGRX8, RGB10A2, RGBA16F(8바이트), R8, R8G8, sRGB 변형 |
| KMD 할당 설명(render_allocation.c) | 픽셀당 4바이트 이하 | 1·2·4·8바이트 |
| 공유 리소스 열기 크기 상한 | 16 MiB | 설명에서 계산(피치×높이) |
| winsys 선형 가져오기 | BGRA8·RGBA8 | 위 형식 전부, GPU가 그 형식을 그리고 읽을 수 있을 때만 |
| 프레젠트 가능 판정 | BGRA8(화면 표시)·RGBA8 | 그 밖의 형식도 화면 표시 없이(DWM 합성) |
| Create*·Open* DDI 오류 | 그대로 전달(E_INVALIDARG면 장치 제거) | E_OUTOFMEMORY로 바꿔 그 호출만 실패, `reject-create-error-as-oom {줄, 원래 hr}` 기록 |

- 남긴 제한: 공유 텍스처의 밉 2개 이상·배열 2장 이상·MSAA·UAV 바인드, NV12·P010 같은 평면 형식. 선형 단일 평면 저장으로는 표현하지 못합니다. 이제는 장치 제거 없이 그 호출만 E_OUTOFMEMORY로 실패합니다.
- 생성 외 DDI의 SetError 감사(생성된 프런트엔드 소스 기준): ResourceCopy·CopyRegion·Map·Unmap·UpdateSubresourceUP·ResolveSubresource·GenMips·Clear*View·SetSamplers·SetShaderResources·SoSetTargets·Destroy* 등이 E_NOTIMPL·E_INVALIDARG를 씁니다. 이 DDI들은 허용된 오류가 없어 어떤 오류든 장치 제거입니다. 조용히 넘기면 화면이 틀린 채로 남으므로 바꾸지 않았고, 모두 `reject-seterror` 줄을 남깁니다.
- 빌드(`build-p32.sh`, 실행 이름 j274g4f): 성공, 판 30.0.2768.0. 결과물 `out/j274-full-20261118-2303-p32`, 차이 `P32-driver.diff`(2767 대비, 7개 파일).

| 파일 | sha256 |
|---|---|
| AppleAgxRenderAdmission.sys | `3f17bd26ce9f0d875a9ead279de21e3ded54577eb45c9dbcfa8e75bf4ad9a202` |
| AppleAgxRenderAdmissionUmd.dll | `54763d89a474263f5704b8520c61ea2a8d58551ccfaeb5706201c6305658492f` |
| AppleAgxRenderAdmission.arm64only.inf | `9de093957c2a8992c1fada11a971353b9836d73c3ff40f39aadb8cba5298a167` |
| appleagxrenderadmission.cat | `f743eeb7a06891bbf8e22c752ed3bd8cbfa3eaa38e368013c6edb554275dfa42` |

## P33 (NWOAS-J274, 2026-11-18) — RGB10A2·FP16 스왑체인 버퍼

결론: **2768 K35에서 RGB10A2·FP16 텍스처와 공유 텍스처는 통과했지만, 그 형식의 플립·DComp 스왑체인 버퍼 생성은 거부됐습니다(원래 hr 0x80070057, CreateResource 746번 줄 → E_OUTOFMEMORY).** DXGI는 플립 모델 버퍼마다 DISPLAYABLE_SURFACE 표시를 붙이는데, UMD가 이 표시를 BGRA8과 BIND_PRESENT가 있는 RGBA8에만 허용했습니다. 판 2769.

- BIND_PRESENT가 있으면 공유 가능한 모든 형식이 DISPLAYABLE 표시를 가질 수 있습니다. 화면에 직접 내보내는(Displayable 1) 할당은 여전히 BGRA8뿐이고, 나머지는 DWM이 합성합니다.
- 빌드(`build-p33.sh`, 실행 이름 j274g4h): 성공, 판 30.0.2769.0. 결과물 `out/j274-full-20261118-2320-p33`, 차이 `P33-driver.diff`(umd.c 하나).

| 파일 | sha256 |
|---|---|
| AppleAgxRenderAdmission.sys | `606b18e70f802783e621bf8929107eb36102ca69cd3a4db8bcdeccbeed20e9dc` |
| AppleAgxRenderAdmissionUmd.dll | `2eb40e50499763bdc387e11bfba158957870d29d4d876087fc87109cfc3e876f` |
| AppleAgxRenderAdmission.arm64only.inf | `f4e2af14b8b74eb2353e36baf45f6d06d3cf514efb8618959e67a38f9f5d8fb0` |
| appleagxrenderadmission.cat | `4578b426f83ca06696223d3ded147da32de991f52301ce0bc25ca7da0b0c9345` |

## P34 (NWOAS-J274, 2026-11-19) — Edge FATAL 원인 시험용 MSAA 정책 0x80, 레지스트리 기록 흔적(진단 전용)

결론: **Edge GPU 프로세스의 FATAL(`skia_output_surface_impl.cc:1228`, `backend_format.isValid()=0`)은 우리 D3D11 UMD가 어떤 형식에도 MULTISAMPLE_RENDERTARGET을 보고하지 않아서 생긴다고 봅니다** [소스 코드로 이은 가설, 실기기 확인은 K37m·K37f]. 그 사슬은 다음과 같습니다.

| 단계 | 근거 |
|---|---|
| 우리 D3D11 형식 답에 MULTISAMPLE_RENDERTARGET(0x200000)이 없음 | 2769 K35: BGRA8 0x11def3f3, RGBA8 0x13def3f3, RGB10A2 0x13def3f3, FP16 0x12def3f3. WARP는 넷 다 이 비트가 있음 |
| 원인 코드 | CheckFormatSupport 덧씌움이 이 비트를 지운 뒤 `APPLE_AGX_D3D_MSAA_CAPS` 정책이 켜졌을 때만 다시 넣음. 기본값 0 |
| ANGLE D3D11은 이 비트가 없으면 GL 샘플 수 목록을 비움 | renderer11_utils.cpp GenerateTextureFormatCaps("Assume 1x"는 비트가 있을 때만) |
| ANGLE `GL_NUM_SAMPLE_COUNTS` = 목록 크기 → 0 | libANGLE queryutils.cpp |
| Skia는 그 값이 0이면 그 형식을 렌더 불가로 둠 | GrGLCaps::setupSampleCounts(`if (count)` 밖에서는 채우지 않음) → 기본 백엔드 형식 무효 |
| Chromium이 무효 형식에서 FATAL | 로그의 `backend_format.isValid()=0`와 일치 |
| D3D11On12 경로는 됨 | 우리 D3D12 UMD는 2x·4x와 MULTISAMPLE_RENDERTARGET을 보고(agx_d3d12_ddi.cpp C32). 콘치님 눈 확인: `--use-angle=d3d11on12`에서 Edge가 그려짐 |

- 새 정책 0x80: 렌더 대상 형식(그리고 깊이 형식과 typeless 부모)에 MULTISAMPLE_RENDERTARGET 비트만 넣고 2x·4x 단계는 주지 않습니다(ANGLE이 1x만 가짐). EXP1288의 런타임 규칙(부모보다 많은 단계 금지, 읽기 전용 형식에는 비트 금지)을 지킵니다. 기본값은 바꾸지 않았고, 환경 변수로만 켭니다.
- 기존 정책 0x20 + `APPLE_AGX_D3D_SCREEN_MSAA=1`은 실제 2x·4x입니다(윈도우즈 온 M1 EXP1310에서 4x 렌더 통과). 이것도 환경 변수로 시험합니다.
- 레지스트리로 켜는 UMD 기록이 어떤 프로세스에서도 켜지지 않았습니다(2765~2769). VM 단독 시험에서는 같은 코드가 켜졌습니다. 그래서 `C:\NWOAS\umdtrace-seen` 폴더가 있을 때 각 프로세스가 어느 단계에서 멈췄는지(0 시작, 1 Dir 읽기 실패+오류, 2 Process 읽기 실패, 3 이름 불일치, 4 켜짐, 5 파일 실패) 남기게 했습니다. Edge 기록은 환경 변수로도 받습니다(Edge 자식 프로세스가 물려받음).
- 빌드(`build-p34.sh`, 실행 이름 j274g4j): 성공, 판 30.0.2770.0. 결과물 `out/j274-full-20261119-0021-p34`, 차이 `P34-driver.diff`(4개 파일).

| 파일 | sha256 |
|---|---|
| AppleAgxRenderAdmission.sys | `928018a1b1d39e7f8b15de2317bd9066a939448cc406f3656e5818120181b4ac` |
| AppleAgxRenderAdmissionUmd.dll | `a8cf1eac5dc965af050fc347600a5bab62b479a77680af002ec1716e87de987e` |
| AppleAgxRenderAdmission.arm64only.inf | `01cb7cf08ee6af544617b8853300d65cfbe83e52d4da33af7eb0d3317410803d` |
| appleagxrenderadmission.cat | `e25bd57a713941af9f77e8e869dcd5d1f5d7312e0cb300cfc3db61ec2e480c5c` |

## P35 (NWOAS-J274, 2026-11-19) — D3D10/11 MSAA 기본 켜기, 되돌리는 레지스트리 스위치

결론: **2770 K37f에서 정책 0x20 + 화면 MSAA로 Edge 기본 경로(ANGLE D3D11)가 우리 드라이버에서 FATAL 없이 돌았습니다(fatals=0, 충돌 보고 0, WARP로 내려가지 않음).** 그래서 이 둘을 기본값으로 켰습니다. 정책 0x80(비트만)은 장치 생성이 0x887a0020으로 실패해(K35m) 버렸습니다. 판 2771.

| 항목 | 2770 | 2771 |
|---|---|---|
| CheckFormatSupport / 품질 단계 | 정책 0(MSAA 없음) | 정책 0x20: BGRA8·BGRX8·D24S8·D32S8·RGBA8·RGBA16·R32·R16 계열, 2x·4x, 읽기 전용 형식은 없음 |
| 화면의 다중 샘플 렌더 대상 | 꺼짐 | 켜짐 |
| 되돌리기 | — | `HKLM\SOFTWARE\NWOAS\AgxD3d` `D3d11Msaa`=0(REG_DWORD)이면 2770과 같음. DWM 포함 모든 프로세스, 5초마다 다시 읽음. 작업 D60(끄기)·D61(켜기)이 값을 쓰고 GPU 장치를 다시 시작 |
| 프로세스별 덮어쓰기 | 환경 변수만 | `APPLE_AGX_D3D_MSAA_CAPS`, `APPLE_AGX_D3D_SCREEN_MSAA=0/1`이 레지스트리보다 우선 |

- EXP1285 회귀 위험: 그때 DWM이 반복해서 멈춘 원인은 형식 답과 품질 단계가 서로 어긋난 것이었습니다(EXP1285~1289). 정책 0x20은 그 규칙을 지키고, EXP1290부터 런타임이 받아들였으며, EXP1310부터 4x 렌더가 맞습니다. 2770 K35f(FL 11_1)도 장치 생성과 2x·4x 시험을 통과했습니다. DWM에서는 아직 시험하지 않았으므로 K41로 봅니다.
- 0x80 코드는 지웠습니다.
- 빌드(`build-p35.sh`, 실행 이름 j274g4k): 성공, 판 30.0.2771.0. 결과물 `out/j274-full-20261119-0042-p35`, 차이 `P35-driver.diff`(3개 파일).

| 파일 | sha256 |
|---|---|
| AppleAgxRenderAdmission.sys | `2aac81ee9178491c289a9ad6389b52570e2d19e8bea7189151deaf3cf8a96e3c` |
| AppleAgxRenderAdmissionUmd.dll | `04ae6a91d4f29c95306795666b1fedadd29d4df537a7eace643526c8b2878710` |
| AppleAgxRenderAdmission.arm64only.inf | `1b31d5ece1eaea93920de97e43d730a0bfa05581688b2961de2e9898fd8b6f2b` |
| appleagxrenderadmission.cat | `cb84d8d5f2d9f22ef405804422947e0fc0c19cf13dc7e275bba3f6cd58ec4466` |

## P36 (NWOAS-J274, 2026-11-19) — 표준 다중 표본 패턴(Quality 0xffffffff) 허용

결론: **2771에서 Edge GPU 프로세스가 처음 한 번 사라졌다 다시 뜨는 원인은, ANGLE이 4x 렌더 대상을 `SampleDesc.Quality = D3D11_STANDARD_MULTISAMPLE_PATTERN`(0xffffffff)으로 만들고, 우리 UMD가 Quality 0만 받아 E_NOTIMPL로 거부한 것입니다** [사실, 기록·공개 소스 대조]. 판 2772에서 D3D11 렌더 대상·깊이와 D3D12 2D 텍스처가 이 값을 품질 0과 같게 받습니다 [빌드만].

| 단계 | 근거 |
|---|---|
| ANGLE이 표준 패턴을 요청 | ANGLE `Renderer11::getSampleDescQuality`: 표본 수 > 0이고 FL 10_1 이상이면 `D3D11_STANDARD_MULTISAMPLE_PATTERN` (`createRenderTarget`, `TextureStorage11` 두 곳에서 사용) |
| 런타임이 그 값을 DDI에 그대로 넘김 | 2771 K38t `reject-d3d11-render-target` 값: 형식 0x1c(RGBA8), 바인드 0x28(RT+SRV), 단계 1, 배열 1, `ffffff04`(표본 4, Quality 0xffffffff), 차원 3(2D) |
| 우리 UMD가 거부 | `build-native-asahi-state.py` 렌더 대상 조건 `SampleDesc.Quality == 0` → E_NOTIMPL → P32의 `reject-create-error-as-oom` → E_OUTOFMEMORY |
| ANGLE → WebGL | `ResourceManager11::allocate:492` `ANGLE_TRY_HR` → `GL_OUT_OF_MEMORY`(로그의 `HRESULT: 0x8007000E`) |
| GPU 프로세스 종료 | Chromium `GpuChannelManager::OnContextLost`: 패스스루 디코더(ANGLE)면 `force_restart` → `MaybeExitOnContextLost`. 로그에서 OOM 0.15초 뒤 새 GPU 프로세스(`--gpu-recent-crash-count=1`), 충돌 보고 0 |

- 표본 위치: Asahi Gallium 드라이버는 `u_default_get_sample_position`(D3D·Vulkan 표준 위치)을 씁니다(VM의 Mesa 9aa1215f `agx_pipe.c:1812`). 그래서 표준 패턴을 품질 0과 같은 것으로 받습니다. 중앙 패턴(0xfffffffe)은 여전히 거부합니다.
- D3D12(`TextureBytes`)도 같은 값을 받게 했습니다. K38d(`--use-angle=d3d11on12`)의 첫 GPU 프로세스 OOM이 같은 원인이라는 것은 [가설]입니다(그 실행의 D3D12 할당 기록은 걸러져 보이지 않았음). K38dg로 확인합니다.
- 품질 단계 질의(CheckMultisampleQualityLevels)·형식 답은 2771과 같습니다. KMD 소스는 바꾸지 않았습니다(.sys 해시는 판 번호 때문에 바뀜).
- 빌드(`build-p36.sh`, 실행 이름 j274g4l): 성공, 판 30.0.2772.0. 결과물 `out/j274-full-20261119-0346-p36`, 차이 `P36-driver.diff`(2개 파일). 생성된 `Resource.cpp`에 P36 줄 3개 들어간 것을 VM에서 확인. InfVerif는 2771과 같은 ERROR(1322)(UMD를 System32에 복사, DIRID 13 아님)를 냅니다 — 2771에도 있던 것이고 pnputil 설치는 됐습니다. signtool verify 오류 1(시험 서명, VM에 신뢰 루트 없음)도 2771과 같습니다.

| 파일 | sha256 |
|---|---|
| AppleAgxRenderAdmission.sys | `cac0dabb81b712f5e375bb4ed22118244a529c58904858be01df3e1c04f059f5` |
| AppleAgxRenderAdmissionUmd.dll | `8647b5df6627d2b9b2f795e043ed4a308576fb65d67d45836a4505c48b96b496` |
| AppleAgxRenderAdmission.arm64only.inf | `bf89c9c42503987842b79a8a30d2daca1c0dabf216e890b44c68f4817638e96d` |
| appleagxrenderadmission.cat | `15144633a9b74b79c62e79bb9a0a0577fb46c8042b0b86dd209a3d0d35f029d9` |

## P37 (NWOAS-J274, 2026-11-19) — x64 UMD + ARM64X 전달 DLL (Prism으로 도는 x64 앱용)

결론: **판 2773은 2772의 KMD 소스·ARM64 UMD 소스를 그대로 두고, 같은 UMD 프로젝트를 x64로 빌드한 `AppleAgxRenderAdmissionUmdX64.dll`과, 이름이 기존 UMD와 같은 ARM64X 전달 DLL(`AppleAgxRenderAdmissionUmd.dll`)을 더한 패키지입니다** [빌드만]. 실기기에서 x64 앱이 이 UMD로 도는지는 아직 보지 않았습니다(K42로 봄). 자세한 근거·시험 명령은 `RESULT-2773.md`.

| 바뀐 것 | 내용 |
|---|---|
| `umd/AppleAgxRenderAdmissionUmd.vcxproj` | `Release\|x64` 구성 한 줄 추가. ARM64 구성은 그대로 |
| `scripts/build-umd-x64-msbuild.ps1` (새 파일) | build-driver.ps1의 ARM64 UMD 호출과 같은 속성으로 `/p:Platform=x64`만 바꿔 빌드, x64 PE 확인, CRT 단언 검사 |
| `AppleAgxRenderAdmission.arm64x.inf` (새 파일) | P9 INF + System32에 UmdArm64·UmdX64 두 파일 추가, 장치 이름 끝 "(NWOAS ARM64+x64)". UserModeDriverName 값은 그대로 |
| `mesa/scripts/compiler-x64.ini`, `configure-x64-nir.ps1` (새 파일) | ARM64판과 같은 Mesa 옵션의 x64 교차 구성(`--target=x86_64-pc-windows-msvc`, -NDebug) |
| VM 단계 (`agx-build/scripts`) | 05x(x64 NIR + dxil-spirv x64, 한 번만), 08x(x64 컴파일러 증거·네이티브 런타임), 11(x64 UMD + 전달 DLL), 12(패키지·서명·수집) |

- ARM64·x64 UMD 컴파일 정의 비교(빌드 로그): 아키텍처 정의(`ARM64`/`_ARM64_` 대 `AMD64`/`_AMD64_`/`_WIN64`)만 다르고 나머지 18개는 같음.
- x64 Asahi 셰이더 컴파일러(시험 셰이더 2개)를 VM에서 에뮬레이션으로 실행한 출력이 ARM64 컴파일러 출력과 바이트까지 같음(variant0 `8f5ad95c…`, variant1 `a6a1a83b…`).
- 실제 2773 DLL로 VM에서 전달 시험: ARM64 프로세스는 UmdArm64, x64 프로세스는 UmdX64가 두 내보내기(OpenAdapter10_2, OpenAdapter12)를 맡음 [사실, VM].
- InfVerif: ERROR(1322) 3건(UMD 세 파일이 System32, DIRID 13 아님). 2772의 같은 오류 1건이 3건이 된 것이고 pnputil 설치는 2772까지 이 상태로 됐음. signtool verify 오류 1(시험 인증서, VM에 신뢰 루트 없음)은 2772와 같음.
- 빌드(`build-p37.sh`, 실행 이름 j274g4m): 성공, 판 30.0.2773.0, 소스 커밋 `734dfd79`. 결과물 `out/j274-full-20261119-0458-p37`, 차이 `P37-driver.diff`.

| 파일 | 바이트 | sha256 |
|---|---|---|
| AppleAgxRenderAdmission.sys | 651496 | `28cb665ecded4afc07f38f599c80af6d5410b9dc9697ae6b00c95e0006ea667a` |
| AppleAgxRenderAdmissionUmd.dll (ARM64X 전달) | 14848 | `6f10255356dd2956864f5bfdb8a59c25fe0501d3474459f6f66b04f9db562fbd` |
| AppleAgxRenderAdmissionUmdArm64.dll | 13522432 | `71e99344179800b6993691643fec1e88ef37de0d06ad8187a11934fad5132a58` |
| AppleAgxRenderAdmissionUmdX64.dll | 14092288 | `712d067f0db4fc0684a9ff6508b94582286f746547d648b2c4c68ff633b1b064` |
| AppleAgxRenderAdmission.arm64x.inf | 4290 | `56fd01224e4e60dea1d1a7bbc665c7f293c100886af90eb6b483e8fa10decbd1` |
| appleagxrenderadmission.cat | 4112 | `6d137825f912ef65d1d5ba2efcd598c9503a9ee369df686faeedc4eaed525653` |

## P38 (NWOAS-J274, 2026-11-19) — 2 GiB 넘는 D3D12 복사, 구역 3 경계 거절, 페이징 실패 영수증

결론: **판 2774는 2773 위에 (1) D3D12 버퍼 복사의 2 GiB 상한 제거, (2) 구역 3 크기 − 256 MiB를 넘는 예약을 깨끗한 메모리 부족으로 거절, (3) 페이징 실행 실패·주소표 갱신 실패 영수증 `Wom1PagingExecFailure`를 더한 것입니다** [빌드만]. S265 K43에서 2048 MiB 버퍼의 장치가 사라진 직접 원인은 아직 확정하지 못했습니다(3번이 그것을 가리기 위한 것). 근거·시험 명령은 `RESULT-2774.md`.

| 바뀐 것 | 내용 |
|---|---|
| `mesa/winsys/agx_d3d12_windows.cpp` | `AgxD3d12OwnerCopy`: `Bytes > 0x7fffffff` 거절 → 4 GiB 상한, 1 GiB 조각, 32비트 위치를 2의 보수로 `pipe_box.x`에 |
| `mesa/winsys/agx_win32_asahi_bo.c` | `agx_bo_create`: GPU 주소 연결 실패가 깨끗이 되돌려졌으면 백엔드 고장 처리 없이 이번 생성만 실패 |
| `render-admission/src/pool_windows.c`, `include/render_pool_demand.h` | 예약 상한(사유 6 SEGMENT), `Wom1PoolAdmitMarginMiB`(기본 256, 0 = 끔), 영수증 v16(752·760에 두 칸 추가) |
| `render-admission/src/allocation_windows.c` | 일반 버퍼 최대 4 GiB − 64 KiB(풀이 있을 때만) |
| `paging_windows.c`, `gpuva_g3_paging_windows.c`, `receipts.c`, `render_paging.h`, `render_admission.h` | `Wom1PagingExecFailure` v1(112 B, 즉시 기록) |

- 빌드(`build-p38.sh`, 실행 이름 j274g4n): 성공, 판 30.0.2774.0, 소스 커밋 `b600a8a6`, 경고 98개(2773과 같음). 결과물 `out/j274-full-20261119-0754-p38`, 차이 `P38-driver.diff`(10개 파일).

| 파일 | 바이트 | sha256 |
|---|---|---|
| AppleAgxRenderAdmission.sys | 652520 | `ef926ebf2226d0e63ca8dcd2a0d5f3a7ba43fc19ce471fceff79b95a709bcbe5` |
| AppleAgxRenderAdmissionUmd.dll (ARM64X 전달) | 14848 | `d8f5b7006c32aca88c97a14c8490f099f80f09913cb7a387b33547c8c2d6b923` |
| AppleAgxRenderAdmissionUmdArm64.dll | 13522944 | `0e076329fcaf39bf450caf608fdd71e03c5a9d6564d2dc58fc542acf740d6819` |
| AppleAgxRenderAdmissionUmdX64.dll | 14092288 | `3bd02d9c7da3116bdf14d089c4138da1d21e76869bde16ae98edcf95ff58c43b` |
| AppleAgxRenderAdmission.arm64x.inf | 4290 | `e884378040af056b28e5bf4341da02169776fa503ba757fdeb3c2db20aa3e9b5` |
| appleagxrenderadmission.cat | 4112 | `813316feab6a0f1254c986b4c3646d38f02075c877fbd03032e372812a1e81d6` |

## P39 (NWOAS-J274, 2026-11-19) — 구역 3 배치 기록 영수증(기록 전용)

결론: **판 2775는 2774에 KMD 영수증 `Wom1PoolTimeline`·`Wom1PoolTimelineFirst`만 더한 기록판입니다. 배치·구역 집합·결과는 하나도 바꾸지 않습니다** [빌드만]. 2304·2560 MiB 실패에서 VidMm이 64 MiB 올리기 버퍼를 풀 밖에 둔 이유를 가리려는 것입니다(`RESULT-2775.md` 8·9장).

| 바뀐 것 | 내용 |
|---|---|
| `include/render_admission.h` | `ADMISSION_POOL_TIMELINE` v1(5,696 B, 항목 88 B × 64), `AdmissionRecordPoolTimeline` |
| `src/gpuva_g3_paging_windows.c` | `AdmissionG3PoolPlace`: 16 MiB 이상 할당의 UpdatePageTable마다 구역 번호·구역 3 위치·페이지 수 기록(같은 할당·프로세스·위치는 합침) |
| `src/gpuva_g3_windows.c` | 배치 조사(PLACEMENT v4)가 풀 밖 페이지를 찾으면 기록 + 영수증 쓰기 |
| `src/allocation_windows.c` | 16 MiB 이상 할당 파괴 기록(1 GiB 이상이면 영수증 쓰기) |
| `src/receipts.c` | 링·스냅숏(작업자 스택 밖), 쓰기 최대 64회/KMD 시작, 첫 조사 때 것은 `Wom1PoolTimelineFirst`에 따로 |

- 빌드(`build-p39.sh`, 실행 이름 j274g4p): 성공, 판 30.0.2775.0, 경고 줄 수 2774와 같음(step5 로그 2줄). 결과물 `out/j274-full-20261119-2115-p39`, 차이 `P39-driver.diff`(5개 파일). (같은 소스의 앞선 판 j274g4o는 소스를 고치기 전 것이라 버렸고 VM 중간물도 지움.)

| 파일 | 바이트 | sha256 |
|---|---|---|
| AppleAgxRenderAdmission.sys | 654096 | `2c451f39a30c7d98c4b309bd130ad8f7cb397d15834ab7b57eaa5636685128e3` |
| AppleAgxRenderAdmissionUmd.dll (ARM64X 전달) | 14848 | `9b3d5876b97ceeb5d873dc67231305aee7db2de52bbaa37cd07ee3125e5ec1de` |
| AppleAgxRenderAdmissionUmdArm64.dll | 13522944 | `4210c890b80144f549f5535134fe896873e323a9782871216f9ab234f5351687` |
| AppleAgxRenderAdmissionUmdX64.dll | 14092288 | `825cf0f079683359a6d9dfcd716eb7280667d7ac7c47361d76bf9d84118d9fd2` |
| AppleAgxRenderAdmission.arm64x.inf | 4290 | `2352da497e6d7c0aad893b54588edafa4ba8996d3df8e5e26ee7ef2e2edda4ca` |
| appleagxrenderadmission.cat | 4112 | `a261e41ba6c2e3c0bc158f9edc1a6e09839c9d8b13fafc7186f561a0cdcdcbfb` |

## P40 (NWOAS-J274, 2026-11-19) — 고침 후보 스위치(시험판, 기본은 모두 꺼짐 = 2775)

결론: **판 2776은 2775에 고침 후보 3개를 스위치로만 더했습니다. 스위치를 켜지 않으면 2775와 같게 동작합니다** [빌드만]. 어느 후보가 실제로 고치는지는 같은 부팅 안에서 꺼짐/켜짐을 번갈아 돌려 가립니다(`RESULT-2775.md` 12장).

| 스위치 | 위치 | 하는 일 |
|---|---|---|
| `APPLE_AGX_CPU_POOL_REHOME_ROUNDS=<n>` (기본 2) / `APPLE_AGX_CPU_POOL_REHOME_SLEEP_MS=<ms>` (기본 0) | UMD 환경 변수 | rc107 되살리기 횟수와, 두 번째 회차부터 앞에 쉬는 시간 |
| `APPLE_AGX_CPU_POOL_PRIORITY=1\|2` | UMD 환경 변수 | CPU에서 보이는 풀 버퍼(SystemDirect) 상주 우선순위 HIGH / MAXIMUM (기본 NORMAL) |
| `Wom1PoolCpuVisibleTopDown=1` | KMD 레지스트리(장치 재시작 때 읽음) | CPU에서 보이는 구역 3 버퍼를 위에서부터 배치(Direction0) |

- 빌드(`build-p40.sh`, 실행 이름 j274g4q): 성공, 판 30.0.2776.0, step5 경고 줄 수 2775와 같음. 결과물 `out/j274-full-20261119-2305-p40`, 차이 `P40-driver.diff`(4개 파일).

| 파일 | 바이트 | sha256 |
|---|---|---|
| AppleAgxRenderAdmission.sys | 654096 | `7fcdbd7d787662992f02559fa149bf813db382633a338b66100f1b245ea9eaa8` |
| AppleAgxRenderAdmissionUmd.dll | 14848 | `8502d1f11eabdf218fe8da6cd443782792e57db8403123e6d5e19e64c09abc77` |
| AppleAgxRenderAdmissionUmdArm64.dll | 13523456 | `b6bd3eb9652758151a4124476d86fd2f9bb3b9aed8b79ac8d3be74d60b26ab8f` |
| AppleAgxRenderAdmissionUmdX64.dll | 14093312 | `d0bf3c00a2358699f3d15040971ae2c5471778a00c915852cfaca097450fad74` |
| AppleAgxRenderAdmission.arm64x.inf | 4290 | `6f9d076ce411978aada5f7853db52b04bfe05a20071f3bccfc0432be5e823fb0` |
| appleagxrenderadmission.cat | 4112 | `e747c36ab8797f213da0ed11fa23aeed0f6af1a3b9fd049501b24c8d33863023` |

## P42 (NWOAS-J274, 2026-11-20) — x86(WOW64) D3D UMD (판 2777)

결론: **판 2777 = 2776(P40, 스위치 모두 꺼짐) + x86 UMD `AppleAgxRenderAdmissionUmd32.dll`(SysWOW64, `UserModeDriverNameWow`), INF `AppleAgxRenderAdmission.arm64xwow.inf`** [빌드만]. TopDown 기본값은 넣지 않았습니다(아침 시험 뒤 결정).

| 바뀐 것 | 내용 |
|---|---|
| `umd/AppleAgxRenderAdmissionUmd.vcxproj` | `Release|Win32` 구성, Win32는 기본 호출 규약 Cdecl(WDK 도구 세트의 /Gz 기본값 때문에 런타임 라이브러리 이름이 맞지 않던 링크 오류) |
| `umd/src/umd_draw_composer.c`, `umd_gpuva_windows.c` | 32비트에서 `UINT_PTR >> 32` 미정의 동작 → 64비트로 넓혀서, qsort 비교 함수 `__cdecl` (64비트 동작은 같음) |
| `scripts/build-umd-x86-msbuild.ps1`(새), `AppleAgxRenderAdmission.arm64xwow.inf`(새) | x86 UMD 빌드, 설치 정의 |
| `mesa/dxil/patches/c49-build-dxspv.ps1`, `mesa/scripts/configure-x86-nir.ps1` | x86 dxil-spirv, 교차 설정 파일·플랫폼 인자 |

- 빌드(`build-p42.sh`, 실행 이름 j274g4t): 성공, 판 30.0.2777.0. 처음 두 번(j274g4r·g4s)은 위 x86 컴파일·링크 오류로 멈췄고 고친 뒤 통과, 실패한 중간물은 VM에서 지움. 결과물 `out/j274-full-20261120-0454-p42`, 차이 `P42-driver.diff`. InfVerif ERROR(1322) 4건(System32 3 + SysWOW64 1, 2772부터 있던 종류).

| 파일 | 바이트 | sha256 |
|---|---|---|
| AppleAgxRenderAdmission.sys | 654096 | `f256dbc4249f5665ffae7d1bfe2c34aa0b6da201f5d3c69878c17de91c60f8cf` |
| AppleAgxRenderAdmissionUmd.dll (ARM64X 전달) | 14848 | `6e7a375b2a738f1acbbca00edd7ee0a9b5156b189d01a38a71bc932bc90b404f` |
| AppleAgxRenderAdmissionUmdArm64.dll | 13523456 | `c3e2a3d851da501703d32fa0b2e20d741c1acb2a4c1e1e74d14aa0d12c6130ac` |
| AppleAgxRenderAdmissionUmdX64.dll | 14093312 | `fc1475acddb21827280b0025657225eba624653bec755db55cebe6e448977178` |
| AppleAgxRenderAdmissionUmd32.dll (x86) | 13739520 | `5601111d01fdf721a3165668eb155667d4af9e1919e758641c273e53556b2a9a` |
| AppleAgxRenderAdmission.arm64xwow.inf | 5248 | `2ea86858e37a3d6a86c129604e324a8d129e042cd6f161927e252ed27a74d193` |
| appleagxrenderadmission.cat | 4637 | `bce86a72e4c9179c6d346d56d04cbba37f2807f7bcf892882c4360292fe844cf` |

## P43 (NWOAS-J274, 2026-11-20) — CPU가 보는 버퍼를 풀 위쪽부터 놓기를 기본으로 (판 2778)

결론: **판 2778 = 2777(P42) + `Wom1PoolCpuVisibleTopDown` 기본 켜짐(값 없음 = 켜짐, 0 = 2775~2777 배치)** [빌드만].
근거: 11-20 교대 부팅 시험(고친 연쇄, 2777 위)과 01:15 시험을 합쳐 T=1 3부팅 24/24 갈래 통과, T=0 6부팅 모두 실패 있음(RESULT-2775.md 17장).

| 바뀐 것 | 내용 |
|---|---|
| `src/pool_windows.c` AdmissionPoolReadCpuVisibleTopDown | 키를 못 열거나 값이 없으면 1, 값이 0일 때만 0 (P41 초안과 같은 동작) |
| `src/allocation_windows.c`, `include/render_admission.h` | 주석만 |
| `build-p43.sh` | build-p42.sh 복사, PACKAGE_BUILD 2778, 실행 이름 j274g4u |
- 빌드(`build-p43.sh`, 실행 이름 j274g4u, 12:21~12:30): 한 번에 성공, DriverVer 30.0.2778.0, STAMPINF/INF2CAT/SIGN 0, INFVERIF_RC 1627(2777과 같음).
  차이 파일 `P43-driver.diff` sha256 `0dfad6d57bc7acc7d149d78bc12df131d971d1fa57e523e1bb749c6e307ca0d8`. 결과물 `out/j274-full-20261120-1221-p43`.

| 파일 | 바이트 | sha256 |
|---|---|---|
| AppleAgxRenderAdmission.sys | 654096 | `c06de374e1dfd20c05d8719b076ce197e5386abd81ef7444f789fc1bf7bc1cb0` |
| AppleAgxRenderAdmissionUmd.dll (ARM64X 전달) | 14848 | `77ae9e45fb5d06a5aed8ebe8e06f9a1d5e290db72f151ed09b085ae08261388d` |
| AppleAgxRenderAdmissionUmdArm64.dll | 13523456 | `e5e4f27b6c5e433a124803e3bdcf7eedc9ca1e878f3929f2b2674891f116629e` |
| AppleAgxRenderAdmissionUmdX64.dll | 14093312 | `529d46c272c016a83cef5305820350023dc2e484ed03b2f56340d06517702c96` |
| AppleAgxRenderAdmissionUmd32.dll (x86) | 13739520 | `8c59885bf15c951601be4de77930a238e2352ca10ead1560e1ce28f0a2372fd4` |
| AppleAgxRenderAdmission.arm64xwow.inf | 5248 | `e57fa00fcfe18fae9575db96bde8be74efba2aa56f72f68860209c245e18844d` |
| appleagxrenderadmission.cat | 4637 | `edbb8708cd227f5b7748065fc3887101d54ef0434d37c5a930ae27946e4663de` |

## P44 (NWOAS-J274, 2026-11-20) — DXBC→NIR 변환기: mov·movc·swapc의 부호·절댓값 표시를 소수 방식으로 (판 2779)

결론: **판 2779 = 2778(P43) + `mesa/dxbc/dxbc_to_nir.c` 세 군데. UMD(ARM64·x64·x86)만 바뀌고 KMD 소스는 그대로입니다** [빌드만].
근거: 2778 실기에서 ps_5_0의 atan·atan2가 틀리고, `movc r, 조건, -a, a` 꼴만 따로 재도 틀림(K57·K58, `RESULT-2775.md` 26·27장). 변환기가 이 명령들의 값을 정수형으로 읽어 `-x`를 `nir_ineg`, `|x|`를 `nir_iabs`로 적용하고 있었습니다.

| 바뀐 것 | 내용 |
|---|---|
| `mesa/dxbc/dxbc_to_nir.c` DXBC_OP_MOV | `SRC(1, saturate ? F : U)` → `SRC(1, F)` |
| 같은 파일 DXBC_OP_MOVC | 고를 값 두 개 `SRC(2, U)`, `SRC(3, U)` → `F` (조건은 그대로 U) |
| 같은 파일 DXBC_OP_SWAPC | 바꿀 값 두 개 `SRC(3, U)`, `SRC(4, U)` → `F` |
| `build-p44.sh` | build-p43.sh 복사, PACKAGE_BUILD 2779, 실행 이름 j274g4v |

- 표시가 없는 mov·movc·swapc는 읽는 방식이 달라지지 않습니다(`read_src`는 형을 표시 적용에만 씀, 467-476행). 이 변환기는 D3D12 경로도 같이 쓰므로 그쪽에도 적용됩니다.
- 빌드(`build-p44.sh`, 실행 이름 j274g4v, 14:17~14:24): 한 번에 성공, DriverVer 30.0.2779.0, 경고 46 · 오류 0, STAMPINF/INF2CAT/SIGN 0, INFVERIF_RC 1627(2777·2778과 같음). 고친 소스가 VM 빌드 트리(`C:\agx\AD04-persistent-dwm-next\…\dxbc_to_nir.c`, 14:16:35)에 있는 것 확인.
  차이 파일 `P44-driver.diff`. 결과물 `out/j274-full-20261120-1417-p44`.

| 파일 | 바이트 | sha256 |
|---|---|---|
| AppleAgxRenderAdmission.sys | 654096 | `472b97c03e04ac127b1dac6e595240def6956efa3adc451783a08a1c7bbc7299` |
| AppleAgxRenderAdmissionUmd.dll (ARM64X 전달) | 14848 | `f7477213290b9827f00091e3a595c3e94937f35b378eaba19ae28b1ddb3d6140` |
| AppleAgxRenderAdmissionUmdArm64.dll | 13523456 | `c0122e1780ad83607ade4713d75bf51b65101e2d5ff9d0db3d6d269621806330` |
| AppleAgxRenderAdmissionUmdX64.dll | 14093312 | `c2352c6cf6f53ebc3711f3d724eb8e544d6da27e372a1c1912da1193f6c951e7` |
| AppleAgxRenderAdmissionUmd32.dll (x86) | 13739520 | `0be8462d2156ec52a728f7a4f96e627caca68d6d252ac2d72f85981a4e829221` |
| AppleAgxRenderAdmission.arm64xwow.inf | 5248 | `eb55bdeb761e86c20b8252328e21ad29738a65a18a1c00ac8e6162b6d58d304f` |
| appleagxrenderadmission.cat | 4637 | `3b316ba49a2bb7474893a569d1d6cbc8e726e623f4a939935f2eb75800adde8e` |

## P45 (NWOAS-J274, 2026-11-20) — D3D10/11 픽셀 셰이더의 SV_Position을 픽셀 중심(+0.5)으로 (판 2780)

결론: **판 2780 = 2779(P44) + D3D10/11 픽셀 셰이더 준비 세 갈래에 반 픽셀 보정. UMD(ARM64·x64·x86)만 바뀌고 KMD 소스는 그대로입니다. 스위치를 끄면 2779와 같게 동작합니다** [빌드만, 실기 전].
근거: 2778·2779 실기에서 SV_Position.xy가 x+0.5가 아니라 x로 들어옴(K54: `frac` 전 픽셀 16/255 어긋남, `RESULT-2775.md` 24장). asahi는 정수 픽셀 좌표를 내주고 0.5는 앞단 몫인데 D3D12 경로만 더하고 있었음(25.1장).

| 바뀐 것 | 내용 |
|---|---|
| `mesa/scripts/build-native-asahi-state.py` (Shader.cpp 패치, `AgxD3d10CreateShaderState`) | ① DXBC→NIR 변환기 갈래: 픽셀 셰이더면 `dxbc_nir_lower_fragment_position(nir)`. ② TGSI 갈래용으로 `agx_win32_d3d_pixel_center`에 스위치 값을 적음 |
| 같은 스크립트 (asahi `agx_state.c` 패치) | 전역 `int agx_win32_d3d_pixel_center;` 정의. TGSI로 들어온 픽셀 셰이더 블록에서 그 값이 1이면 `nir_lower_wpos_center` |
| `mesa/d3d11/agx_d3d11_ddi.cpp` | ③ 강제 표본 수 변형: `create_fs_state` 전에 같은 보정 |
| `mesa/winsys/agx_d3d10_windows.cpp`·`.h` | 스위치 `AgxD3d10WindowsPixelCenter()` |
| `build-p45.sh` | build-p44.sh 복사, PACKAGE_BUILD 2780, 실행 이름 j274g4w |

- 스위치(기본 켜짐, 프로세스마다 한 번만 읽음): 환경 변수 `APPLE_AGX_D3D_PIXEL_CENTER=0|1`(그 프로세스), 없으면 `HKLM\SOFTWARE\NWOAS\AgxD3d` `D3d11PixelCenter`(REG_DWORD, 0 = 끔, DWM 포함 모든 프로세스). UMD 추적이 켜져 있으면 `measure-d3d11-pixel-center {값, 환경 변수 길이}` 한 줄.
- D3D12 경로는 건드리지 않았습니다(이미 더하고 있음, 두 번 더해지지 않음). gallium 내부의 TGSI 픽셀 셰이더도 같은 블록을 지나지만 위치를 읽지 않는 셰이더는 달라지지 않습니다 [코드상, 실기 확인 전].
- 빌드(`build-p45.sh`, 실행 이름 j274g4w, 14:51~14:58): 한 번에 성공, DriverVer 30.0.2780.0, 경고 46 · 오류 0, STAMPINF/INF2CAT/SIGN 0, INFVERIF_RC 1627. 세 UMD 파일에 스위치 문자열(`measure-d3d11-pixel-center`, `APPLE_AGX_D3D_PIXEL_CENTER`)이 들어 있는 것 확인.
  차이 파일 `P45-driver.diff`. 결과물 `out/j274-full-20261120-1451-p45`.

| 파일 | 바이트 | sha256 |
|---|---|---|
| AppleAgxRenderAdmission.sys | 654096 | `14b690c91cce55f3bdd7bb97095fcca8aac44bee0a01eac2477a63b739bf6c93` |
| AppleAgxRenderAdmissionUmd.dll (ARM64X 전달) | 14848 | `6ebfbf12cd56c9664068af80a25227188bce5c6322210e3a9118b8534550d59f` |
| AppleAgxRenderAdmissionUmdArm64.dll | 13524480 | `024da86beceb5f3b321a1cbb50466430bfab0a6544a32ce34e5aeecb64009524` |
| AppleAgxRenderAdmissionUmdX64.dll | 14093824 | `229b684f01f54ad8fc3126bb7b2fc9e5e53b142770390456911727cf0738e0bd` |
| AppleAgxRenderAdmissionUmd32.dll (x86) | 13740032 | `806eb20c4cee8eced9cabf754c7d50b7a79c999fd07ab3019f03d73c1b217f08` |
| AppleAgxRenderAdmission.arm64xwow.inf | 5248 | `81f461edbeeadfc3a516f03ba6ebf3769a33afdfd5ff73edc09ca0664c3fd772` |
| appleagxrenderadmission.cat | 4637 | `4b2b607d0240e12a129cc3a4bf7b92614bf868651e8d026540a9fee9add33cbd` |

## P47 (NWOAS-J274, 2026-11-27) — ARM64 OpenGL 드라이버(ICD) `AppleAgxOpenGL64.dll`을 패키지에 넣음 (판 2781)

결론: **판 2781 = 2780(P45) + ARM64 OpenGL ICD. 패키지에 `AppleAgxOpenGL64.dll`(ARM64 PE, OpenGL ICD 진입점 19개)이 들어가고, INF가 그 파일을 드라이버 저장소(DIRID 13)에 복사해 이미 있던 `OpenGLDriverName=%13%\AppleAgxOpenGL64.dll` 등록과 맞습니다. KMD 소스와 D3D UMD 동작은 그대로입니다** [빌드만, 실기 전].
이 ICD가 M1에서 실제로 컨텍스트를 만들고 그리는지는 모릅니다. VM에는 AGX가 없어 ICD 자체는 시험하지 못했고, 시험 프로그램은 VM의 Parallels OpenGL로 "프로그램이 도는지"만 확인했습니다.

| 바뀐 것 | 내용 |
|---|---|
| `drivers/apple-agx/windows/icd/build-icd-arm64.ps1` (새 파일) | `build-icd-x86.ps1`의 ARM64판. 같은 소스 24개·같은 `agx_wgl_icd.def`. `/machine:arm64`, ARM64 라이브러리 경로, NIR/util/vtn/dxil-spirv 묶음은 클로저 `result.json`이 적은 것을 그대로 씀(한 벌). GL 묶음은 `nir-arm64-wgl`의 `libgallium_wgl.dll` 링크 규칙에서 softpipe·wsgdi를 뺀 것(x86 전용 `libmesa_sse41`·`clflush*` 없음, ARM64에서는 `libmesa_util_simd`가 필요 — 처음 링크에서 `util_streaming_load_memcpy` 미정의로 확인). 정의값은 x86 ICD의 두 개 + `APPLE_AGX_BOARD_J274=1`(D3D UMD의 `-Board J274`와 같게) |
| `drivers/apple-agx/mesa/scripts/configure-arm64-nir.ps1` | 인자 `-Platforms`(기본 `'[]'`)와 `-CppForceInclude`(기본 없음) 추가. 기본값이면 2780과 같은 구성이라 D3D UMD용 `nir-arm64`는 그대로 |
| `drivers/apple-agx/mesa/windows-overlay/arm64_glsl_float16_compat.h` (새 파일) | `nir-arm64-wgl`의 C++에만 강제 포함. ARM64에서 UCRT `<wchar.h>`가 `<arm_neon.h>`를 끌어와 전역 `float16_t`(`__fp16`)를 정의하고, 고정 Mesa의 `glsl/ir.h`도 전역 `using float16_t = mesa::float16_t;`를 둬서 `lower_precision.cpp`가 "type alias redefinition with different types ('__fp16' vs 'mesa::float16_t')"로 실패했음. `<arm_neon.h>`를 먼저 넣고 그 뒤의 `float16_t`를 `mesa_float16_t`로 바꿔 씀. Mesa 원본은 고치지 않음 |
| `drivers/apple-agx/render-admission/AppleAgxRenderAdmission.arm64xwow.inf` | `[DestinationDirs] Admission.IcdCopyFiles=13`, `CopyFiles`에 추가, `[Admission.IcdCopyFiles] AppleAgxOpenGL64.dll`, `[SourceDisksFiles] AppleAgxOpenGL64.dll=1`, 주석 고침. `OpenGLDriverName`·`OpenGLVersion=1`·`OpenGLFlags=3`은 그대로. `OpenGLDriverNameWow` 등 32비트 등록은 넣지 않음(x86·x64 ICD는 다음 과제) |
| `agx-build-p47/` (새 폴더) | `03-sources-p47`·`07-manifest-p47`·`05y-nir-x86-p47`: 옛 스크립트의 공유 경로를 지금 열리는 `\\Mac\Home\Desktop\DEV\NWOAS\vm-share\media\nwoas`로 바꾼 사본(03은 `/XD .baton` 추가). `05w-nir-arm64-wgl`: ARM64 Mesa를 `-Platforms windows`로 한 번 더 구성·빌드(`nir-arm64-wgl`, 폴더가 있으면 구성 건너뜀). `08b-runtime-p47`: 08b와 같되 컴파일러 증거를 "`nir-arm64` 라이브러리를 고정한 것 중 최신"으로 고름(08w가 같은 이름 꼴 `asahi-arm64-*` 증거를 만들어, 08b의 "가장 새 것" 고르기를 그대로 두면 D3D UMD 클로저가 엉뚱한 증거를 잡음). `08w-runtime-arm64-wgl`: `nir-arm64-wgl`로 증거·투영·클로저(`asahi-runtime-arm64wgl-<RUN>`). `13-icd-arm64`: ICD 링크 + dumpbin + 진입점 19개 확인. `12w-package-p47`: 12y + ICD 복사·PDB·로그·dumpbin·arm64wgl 클로저 수집 |
| `build-p47.sh` (새 파일) | build-p45.sh 바탕. PACKAGE_BUILD 2781, RUN 기본값은 시각을 붙인 새 이름, rsync는 `.git`·`.baton` 제외, 새 스크립트는 공유 폴더 `agx-build/scripts-p47`에 복사(기존 `agx-build/scripts` 파일은 덮어쓰지 않음), 단계마다 `perl alarm` 시간 제한 |
| `nwoas-tests/p47-gl-smoke/` (새 폴더) | `nwgl_smoke.c`(ARM64 exe) + `build.ps1`. 숨긴 창 WGL 컨텍스트 → 문자열 출력 → `WGL_ARB_create_context`로 4.3 코어 → GLSL 4.30 프로그램으로 64x64 FBO에 삼각형 → `glReadPixels`(가운데 초록, 구석 파랑) → `NWGL ... result=PASS|FAIL` |

- 기준: 이 저장소의 바탕 커밋은 "2780 + P46 휴대 코어"입니다(`driver-p15-base2780` 대비 drivers/ 차이 60줄, 이번에 전부 읽음). 내용: ① 새 함수 `AppleAgxPhysicalTopologySplitPool`·`AppleAgxGpuvaG3ResolvePoolSegmentPage` — `drivers/`에서 부르는 곳은 시험 파일(`shared/tests/apple_agx_pool_split_test.c`)뿐입니다(grep). ② KMD 안 구조체 `APPLE_AGX_PHYSICAL_TOPOLOGY`에 칸 `PoolCpu`가 늘었습니다. 이 구조체를 쓰는 곳은 KMD의 `render_memory.h`(`ADMISSION_MEMORY_CONTRACT`)뿐이고, `AppleAgxPhysicalTopologyDescribe`가 구조체 전체를 0으로 채우므로 새 칸은 0(분할 없음)입니다. UMD·ICD는 이 구조체를 쓰지 않습니다. 따라서 이번 `.sys`에는 P46 휴대 코어가 들어 있습니다. 크기는 2780과 같은 654096바이트였지만 내용이 판 번호만 다른지는 비교하지 않았습니다. `P47-driver.diff`는 바탕 커밋 대비이며, 이 차이에 든 파일 넷 가운데 원래 있던 둘은 바탕 커밋과 `driver-p15-base2780`이 같은 파일입니다(cmp 0, 나머지 둘은 새 파일). 즉 소스 차이는 2780 대비 P47 차이와 같습니다.
- 아직 확인 안 된 것(가설·주의):
  - `agx_wgl_icd.cpp` 917줄의 `PRESENTTOREDIRECTIONSURFACECB` 배치 검사(static_assert)는 x86 전용이라, ARM64 opengl32가 읽는 구조체 배치와 맞는지는 컴파일로 확인되지 않았습니다 [미확인].
  - `umd_*` 공유 소스는 x86 ICD처럼 `APPLE_AGX_EXP907_FRAME_RECEIPT`·`APPLE_AGX_UMD_ADMISSION_TRACE` 없이 컴파일됩니다(D3D UMD는 둘 다 켬). ICD 안에서는 모든 단위가 같은 정의로 컴파일되어 구조체 배치는 한 가지입니다. `umd_gpuva_windows.c`의 FRAME_RECEIPT 부분은 시간 측정(`measure_g4_phase`, `exp1016_note`)과 `AdmissionUmdGpuvaFrameArm`(KMD에 "이 할당이 DWM 화면" 이스케이프, 주석상 "KMD CPU bookkeeping만 갱신")이며, 모두 `frame_process_is_dwm()`이 참일 때만 움직입니다. ICD를 부르는 프로그램(Blender 등)은 DWM이 아니므로, 이 정의가 빠져도 KMD로 가는 자료는 D3D UMD를 쓰는 같은 프로그램과 다르지 않다고 봅니다 [코드상, 실기 확인 전]. J274 풀·주소(P15~P45)는 `umd_gpuva_windows.c` 등 `APPLE_AGX_GPUVA_WINSYS` 경로로 들어가며(클로저 c_flags에 있음) 처음으로 ICD 경로에서 컴파일됐습니다. 컴파일·링크만 됐고 동작은 모릅니다.
  - ICD는 Mesa 빌드 플래그(`/MD`)대로 `MSVCP140.dll`·`VCRUNTIME140.dll`에 기댑니다. ARM64 D3D UMD도 같은 둘에 기대므로(`-KeepUmdDynamicCrt`) 새 요구는 아닙니다. ICD에는 판 번호 리소스(VERSIONINFO)가 없습니다(`verify-package-version.ps1`은 ICD를 검사하지 않음, x86 UMD와 같음).
- 빌드(`build-p47.sh`를 처음부터 한 번, 실행 이름 j274p47-11270156, 2026-11-27 01:56~02:07): 13단계 모두 rc=0. DriverVer 30.0.2781.0, KMD 빌드 경고 46 · 오류 0(2780과 같음), STAMPINF/INF2CAT/SIGN 0, `Package versions coherent: 30.0.2781.0`. INFVERIF_RC 1627, 내용은 2780과 같은 ERROR(1322) 넷(System32의 UMD 셋, SysWOW64의 UMD32)뿐이고 ICD(DIRID 13)는 새 오류를 내지 않았습니다. 카탈로그에 `appleagxopengl64.dll`이 들어 있습니다(4637 → 5101바이트). ICD 단계: `COMPILE_PASS 24 warnings=61`, `LINK_PASS`, `PE AA64 machine (ARM64)`, `EXPORTS_DRV 19/19`.
  - 경고 61개 내역: clang-cl이 쓰지 않는 MSVC 인자(`/Zc:enumTypes`·`/Zc:preprocessor`) 48개, 나머지는 쓰이지 않는 typedef·변수·함수(`agx_kmt_gpuva_bridge.c` 423·525줄, Mesa `u_inlines.h` 82·113줄, `agx_wgl_icd.cpp` 550줄 등)와 다음 하나입니다. J274 풀 코드에 있으나 ARM64에서는 늘 거짓인 크기 넘침 검사라 동작에 영향이 없습니다(x86에서는 의미 있는 검사):
    `umd_gpuva_windows.c(659,18): warning: result of comparison of constant 230584300921369395 with expression of type 'unsigned int' is always false [-Wtautological-constant-out-of-range-compare]` (`capacity > (((SIZE_T)-1) / sizeof(*device->VaAliases)) / 2u`)
  - 05w(`nir-arm64-wgl`)는 이 실행 전에 만들어 두어 이번에는 건너뛰었습니다(구성 기록 `arm64-config-72e9656f…`, 구성 15분 + ninja 2분). 처음 구성할 때 meson 안의 MSVC 검사가 띄운 `VCTIP.EXE`가 끝날 때까지 `Start-Process -Wait`가 약 15분 기다립니다(두 번 모두 같았음, 멈춘 것이 아님).
  - 결과물 `vm-share/media/nwoas/out/j274-full-20261127-0156-p47`. 단계 기록 `vm-share/media/nwoas/build-logs/p47-20261127-0156-p47-step*.log`, 전체 출력 `build-logs/p47-full-run.txt`.

| 파일 | 바이트 | sha256 |
|---|---|---|
| AppleAgxOpenGL64.dll (ARM64 ICD, 새 파일) | 18305536 | `8c087a52d6ebc9be97445a854fafe0fc862848d6f66fb979c241efb5609f1573` |
| AppleAgxRenderAdmission.sys | 654096 | `861b78f0c48f8ad677bb38b582eb579b42f5dec2f870a89847c115635911815e` |
| AppleAgxRenderAdmissionUmd.dll (ARM64X 전달) | 14848 | `6edfe696ec44801f7085d85a23e048b1191492d605dce043bef3a2192d3ae2b4` |
| AppleAgxRenderAdmissionUmdArm64.dll | 13524480 | `e43c984646e3c914baeb633706a7d434d4ccedbc4426f423cfacf0f3a2907769` |
| AppleAgxRenderAdmissionUmdX64.dll | 14093824 | `7b9f0a4c5a7cd985006fdfd040c7c0fae9e3eaaa67c889f07273bb6a1a95c80d` |
| AppleAgxRenderAdmissionUmd32.dll (x86) | 13740032 | `3c70eabbd6299b4bbd9c89b74f74d9ad55db870665a21b9fbfe014a9e0927b37` |
| AppleAgxRenderAdmission.arm64xwow.inf | 5824 | `289d0b45775972bba9a3a33bff6a1cb4e38cfce816bba8bbcb1f366357fd6e1f` |
| appleagxrenderadmission.cat | 5101 | `55344c1ab4d4ff9763b3ff142ae96d3a573f83cf9f92d25f694696365b0bc976` |

`dumpbin /headers /dependents /exports AppleAgxOpenGL64.dll` 요약(원문을 줄여 옮긴 것, 전문은 결과물 `logs/dumpbin-AppleAgxOpenGL64.dll.txt`):

```
File Type: DLL
            AA64 machine (ARM64)
            2022 characteristics  (Executable, large address aware)
               2 subsystem (Windows GUI)
  dependencies: KERNEL32 USER32 GDI32 ADVAPI32 api-ms-win-core-synch-l1-2-0 MSVCP140 VCRUNTIME140 api-ms-win-crt-*
  exports: 51 functions, 51 names
    DrvCopyContext = AgxWglDrvCopyContext          DrvCreateContext = AgxWglDrvCreateContext
    DrvCreateLayerContext = AgxWglDrvCreateLayerContext   DrvDeleteContext = AgxWglDrvDeleteContext
    DrvDescribeLayerPlane  DrvDescribePixelFormat  DrvGetLayerPaletteEntries  DrvGetProcAddress
    DrvPresentBuffers = AgxWglDrvPresentBuffers   DrvRealizeLayerPalette
    DrvReleaseContext = AgxWglDrvReleaseContext   DrvSetCallbackProcs
    DrvSetContext = AgxWglDrvSetContext           DrvSetLayerPaletteEntries  DrvSetPixelFormat
    DrvShareLists = AgxWglDrvShareLists           DrvSwapBuffers = AgxWglDrvSwapBuffers
    DrvSwapLayerBuffers = AgxWglDrvSwapLayerBuffers   DrvValidateVersion
    _mesa_glapi_get_dispatch  _mesa_glapi_get_proc_address  st_context_flush  st_context_teximage
    st_screen_destroy  stw_* 27개 (agx_wgl_icd.def 그대로)
```

시험 프로그램(`nwoas-tests/p47-gl-smoke`, VM에서 빌드, `MACHINE=0xaa64`)을 VM에서 실행한 결과입니다. VM에 있는 것은 Parallels의 OpenGL이고 우리 ICD가 아닙니다. 프로그램 자체가 도는지만 본 것입니다:

```
NWGL stage=core-context version="4.3 - Build 27.1.0" glsl="4.30" GL_MAJOR=4 GL_MINOR=3 profile_mask=0x1
NWGL stage=readpixels centre=0,255,0,255 corner=0,0,255,255 gl_error=0x0
NWGL vendor="Parallels and Apple" renderer="Parallels using Metal (Apple M1 Max)" version="4.3 - Build 27.1.0" glsl="4.30" core43=1 centre=0,255,0,255 corner=0,0,255,255 gl_error=0x0 result=PASS
```

- `prlctl exec`의 기본 세션(SYSTEM, 세션 0)에서는 `ChoosePixelFormat` 안(ntdll)에서 접근 위반이 나 `result=FAIL`(stage=exception during=pixelformat)로 끝났습니다. 로그인한 사용자 세션(`prlctl exec --current-user`)에서는 위처럼 돕니다. `build.ps1` 머리 주석에 실행 방법을 적었습니다.
- 이 VM의 다른 ARM64 빌드에 주는 영향: 08w는 실행마다 `nir-arm64-wgl`에 고정된 `asahi-arm64-*` 증거 폴더를 새로 남깁니다. 옛 `08b-runtime.ps1`(build-p45.sh 등)은 가장 새 `asahi-arm64-*`를 고르므로 이제 그 폴더를 잡고, 클로저가 "No pinned library hash"로 멈춥니다(`build-asahi-runtime-closure.py`의 라이브러리 해시 찾기를 읽고 판단, 실행해 보지는 않음). 이 VM에서 앞으로 ARM64 D3D UMD를 빌드할 때는(P46 포함) `agx-build-p47/08b-runtime-p47.ps1`을 쓰십시오.
- 시험 프로그램 실행 파일은 VM의 `C:\agx\p47-gl-smoke\nwgl_smoke.exe`(출력 `nwgl_smoke.txt`), 맥 쪽 기록은 `vm-share/media/nwoas/build-logs/p47-gl-smoke-run.txt`입니다.
- 맥미니 실기에서 볼 것(지휘 세션 몫): 설치 뒤 `nwgl_smoke.exe`를 사용자 세션에서 실행해 `renderer`가 AGX(Mesa asahi)인지와 `result=`, 그리고 `HKLM\SYSTEM\CurrentControlSet\Control\Class\{4d36e968-…}\<번호>\OpenGLDriverName`이 드라이버 저장소의 파일을 가리키는지.

## P48 (NWOAS-J274, 2026-11-27) — OpenGL ICD가 실제 판(4.x)을 알리게, GL 컨텍스트·스레드 여럿에서 드라이버 한 잠금 (판 2782)

결론: **2781 ICD가 2.1을 낸 원인은 코드로 확정했고 고쳤습니다. Windows 화면(screen) 생성자가 모든 소유자(D3D·GL)에 대해 다중 표본(MSAA)을 끄고 compute·스트림 출력·질의 버퍼·SO 넘침 caps를 꺼서, Mesa의 판 계산이 3.0 조건(`GL_MAX_SAMPLES >= 4`, `EXT_transform_feedback`)에서 멈췄습니다. 이제 ICD만 이것들을 켭니다(D3D 화면은 그대로). `glBufferData`의 `GL_OUT_OF_MEMORY`와 보조 컨텍스트의 죽음은 원인이 코드로 하나로 확정되지 않았습니다. 대신 코드로 확인한 결함 둘(한 프로세스의 모든 GL 컨텍스트가 잠금 없는 백엔드 하나를 함께 씀, GL 컨텍스트 16개 한도)을 고쳤고, 나머지 후보를 가르는 시험을 `nwgl_probe.exe`와 `P48-HW-REQUEST.md`에 넣었습니다** [빌드만, 실기 전].

### A. 판이 2.1이던 원인 (코드로 확정)

Mesa의 판 계산(고정 Mesa `src/mesa/main/version.c` `compute_version`)은 아래 조건을 차례로 봅니다. 확장은 `src/mesa/state_tracker/st_extensions.c`가 화면 caps에서 만듭니다. 2781의 Windows 화면 생성자(바탕 커밋 `a51e2bf`의 `drivers/apple-agx/mesa/scripts/native-asahi-batch-lifecycle.py`가 Asahi `agx_screen_create`를 고쳐 쓰는 부분)는 그 caps를 꺼 두었습니다.

| 판 | version.c 조건 | st_extensions.c가 보는 cap | 2781의 Windows 화면(lifecycle.py, 바탕 커밋 줄) |
|---|---|---|---|
| 3.0 | 272 `MaxSamples >= 4` | 1421 `MaxSamples` = 다중 표본 형식 지원(`is_format_supported`) | 857 `if (!backend->Multisample) dev.debug \|= AGX_DBG_NOMSAA` → 투영 `agx_pipe.c` 2661이 표본 2 이상을 거절. ICD는 `Multisample`을 넣지 않음(`agx_win32_asahi_bo.h` 66 주석 "OpenGL ICD keeps AGX_DBG_NOMSAA") |
| 3.0 | 289 `EXT_transform_feedback` | 1131 `max_stream_output_buffers` | 894 `max_stream_output_buffers = 0` |
| 4.0 | 332-333 `ARB_transform_feedback2/3` | 1096-1097 `stream_output_pause_resume`, `stream_output_interleave_buffers` | 895-896 둘 다 false |
| 4.3 | 361 `ARB_compute_shader` | 1721 `caps.compute` 그리고 `compute_caps.max_threads_per_block >= 1024` | 893 `compute = false`, 882 `agx_init_compute_caps` 호출을 지움(compute caps 0) |
| 4.4 | 379 `ARB_query_buffer_object` | 1066 `query_buffer_object` | 892 false |
| 4.6 | 402 `ARB_transform_feedback_overflow_query` | 1098 `query_so_overflow` | 889 false |

즉 MSAA 하나만 풀어도 2.1이고(3.0의 스트림 출력), compute까지 풀지 않으면 4.2에서 멈춥니다. `GL_RASTERIZER_DISCARD`는 `EXT_transform_feedback`의 열거값이라 이 확장이 없으면 Mesa가 `glDisable(GL_RASTERIZER_DISCARD)`를 `GL_INVALID_ENUM`으로 거절합니다(B12의 2번). 같은 이유로 Blender 시작 검사의 `Cubemap Workaround Start`에 걸린 INVALID_ENUM도 이것의 앞선 오류로 봅니다 [추정: Blender 쪽 순서는 출력 순서로만 봄].

이 caps는 D3D 프런트엔드가 읽지 않습니다(`d3d10umd`는 `caps.max_dual_source_render_targets` 하나, 우리 `mesa/d3d11`·`d3d12`·`winsys`는 위 caps를 읽지 않음 — grep). D3D는 같은 기능을 pipe_context로 직접 부릅니다(D3D11 compute는 2773 K42에서 `d3d11 compute result=PASS`, D3D12 질의 해석은 `agx_get_query_result_resource_gpu`, D3D10/11 스트림 출력은 `agx_streamout.c`). 그래서 꺼진 caps의 영향은 사실상 GL ICD에만 있었습니다. 기능 자체는 투영된 Asahi 소스에 그대로 있습니다(`agx_launch_grid`, `agx_streamout.c`, `agx_query.c`의 SO 넘침 질의, `agx_init_compute_caps`).

고친 것: 백엔드에 `GlCaps` 칸을 두고 ICD만 1로 둡니다. 1이면 화면 생성자가 위 caps를 끄지 않고 `agx_init_compute_caps`를 부릅니다. ICD는 `Multisample`도 1로 둡니다(D3D UMD는 P35부터 기본 켬, KMD는 D3D-G5부터 1·2·4표본을 인코딩, 제출 검사 `agx_win32_gpuva_batch.c` 972줄도 1·2·4를 받음). 창 픽셀 형식은 예전처럼 단일 표본으로 둡니다(EXP1162: GoldSrc가 4x 창 형식을 바로 골랐음. winsys 프레임버퍼와 present 고리도 단일 표본). stw는 창 형식을 `PIPE_BIND_DISPLAY_TARGET`으로 묻고(`stw_pixelformat.c` `add_color_format_variants`) FBO·`GL_MAX_SAMPLES`는 그것 없이 묻기 때문에, ICD의 `is_format_supported` 감싸기가 `DISPLAY_TARGET` + 표본 2 이상만 거절합니다. 강제 환경 변수를 코드에 넣지 않았습니다. 판은 Mesa가 이 caps로 스스로 계산합니다.

`query_memory_info`, `query_pipeline_statistics_single`은 판 조건이 아니라 그대로 꺼 두었습니다. `APPLE_AGX_ICD_GL_CAPS=0`이면 2781과 같은 화면(비교용)입니다.

### B. `GL_OUT_OF_MEMORY`와 보조 컨텍스트 (원인 하나로 확정 못 함 → 확인한 결함 두 개를 고치고 가르는 시험을 넣음)

코드로 확인한 사실:

1. **한 프로세스의 모든 GL 컨텍스트가 잠금 없는 백엔드 하나를 함께 씁니다.** `agx_wgl_icd.cpp` 253줄(바탕) `if (AgxWgl) return AgxWgl->Screen;` — 화면·winsys 백엔드·umd_* 장치가 프로세스에 하나입니다. 백엔드의 `agx_bo_create`(바탕 `agx_win32_asahi_bo.c` 405-554)는 잠금 없이 BO 캐시(451 `cache_take`), 핸들 표(544 `handle_map_put`), GPUVA 공간, `LiveBos`를 고치고, 등급 선택에 `EncoderAllocationIntent`(430)·`NextVirtual`(448)을 숨은 인자처럼 읽습니다. 다른 스레드가 명령 인코딩 중이면(`EncoderAllocationIntent`=1) 이 스레드의 `glBufferData`가 명령 버퍼 등급으로 가는 식의 섞임이 생길 수 있습니다. D3D12 소유자는 같은 문제를 이미 겪고 진입점마다 재귀 잠금을 둡니다(`agx_d3d12_windows.cpp` 173 EXP1822 "The pipe_context is not thread-safe, so every entry point holds this recursive lock"). OpenGL은 스레드마다 다른 컨텍스트를 동시에 쓸 수 있고(Blender `GPUSecondaryContext`는 작업 스레드에서 셰이더를 컴파일), Mesa glthread(`agx_wgl_glthread.c`)는 화면이 `map_unsynchronized_thread_safe`(투영 `agx_pipe.c` 2620)를 알리므로 앱 스레드에서 버퍼를 매핑하고 작업 스레드는 그리기를 합니다. draw hook의 표와 계수(`agx_wgl_draw_hook.c`)도 잠금이 없습니다.
2. **GL 컨텍스트가 프로세스에 16개까지였습니다.** `agx_wgl_draw_hook.c` 31 `AGX_WGL_HOOK_CONTEXTS 16u`, 203 빈 칸이 없으면 pipe 컨텍스트를 지우고 NULL → `wglCreateContext*`가 실패합니다. Blender는 셰이더 컴파일 작업자마다 컨텍스트를 하나 만듭니다. 17번째가 실패하면 Blender가 받는 컨텍스트가 NULL입니다 [가설: B12의 `GPU_fence_wait`(주소 0 읽기) ← `GPUSecondaryContext` 스택과 맞지만, Blender가 이 때 몇 개를 만들었는지는 모름].

고친 것:

- `agx_wgl_serialize.c` (새 파일): 화면과 그 화면이 만드는 모든 pipe_context의 함수 포인터 전부를 "하나의 재귀 CRITICAL_SECTION을 잡고 원래 함수를 부르는" 감싸기로 바꿉니다. D3D12 `OwnerLock`의 GL판입니다. 목록은 빌드 때 고정 Mesa의 `p_screen.h`·`p_context.h`에서 만듭니다(`gen-wgl-serialize.py` → `agx_wgl_serialize_gen.h`, 이번 빌드: screen 78개, context 148개 — 두 헤더의 함수 포인터 멤버 수와 같음을 grep으로 맞춤). 첫 인자가 화면·컨텍스트가 아닌 멤버나 읽을 수 없는 선언이 생기면 생성기가 멈춥니다. NULL 멤버는 NULL로 둡니다. 컨텍스트 기록은 64칸, 넘치면 그 컨텍스트를 만들지 않고 `reject-wgl-serial-context`를 남깁니다. present(`agx_wgl_present_window`, 메모리 DC 표시)는 드라이버 잠금 → present 잠금 순서로 잡습니다(감싸진 드라이버 함수 안에서 present 잠금을 잡는 곳은 없음). `APPLE_AGX_ICD_SERIALIZE=0`이면 2781처럼 감싸지 않습니다(비교용). 비용: 경합 없는 CRITICAL_SECTION 진입·해제와 컨텍스트 기록 찾기(마지막 것 먼저)입니다. 펜스 대기(`fence_finish`) 중에도 잠금을 잡고 있으므로 그동안 다른 스레드의 드라이버 호출은 기다립니다(교착은 아님: `agx_flush`가 펜스를 만들 때 항상 제출까지 하므로 대기는 GPU만 기다림, 투영 `agx_pipe.c` agx_flush).
- `agx_wgl_draw_hook.c`: 컨텍스트 표 16 → 64(`AGX_WGL_SERIAL_CONTEXTS`), 찾기는 마지막 것 먼저.
- `agx_wgl_icd.cpp` `wgl_resource_create`: 자원 만들기가 NULL이면(Mesa가 `GL_OUT_OF_MEMORY`로 보고하는 경우) 템플릿과 백엔드 상태(`Failed`, `GpuvaReady`, `EncoderAllocationIntent`, `NextVirtual`, `LiveBos`, `CacheCount`)를 `reject-wgl-resource`로 남깁니다(기록 전용, 프로세스당 64줄). winsys가 KMD 할당을 거절하면 원래대로 `reject-batch` 첫 값 5가 남습니다.

한 번의 실패가 모든 할당 실패로 번지는 길(코드로 확인, 그 첫 실패가 무엇인지는 모름): 배치 시작이 실패하면 투영된 `agx_batch_init`이 `ctx->any_faults = true`와 백엔드 `Failed = 1`을 둡니다(`native-asahi-batch-lifecycle.py` 144-147). 그 뒤 `agx_bo_create`는 `b->Failed`면 바로 NULL입니다(`agx_win32_asahi_bo.c` 415). 그러면 크기와 상관없이 이후의 모든 `glBufferData`·텍스처 만들기가 `GL_OUT_OF_MEMORY`가 되고(B12: 버퍼 10번, 큐브맵 검사 1번), 실패한 `glBufferData` 뒤의 `glBufferSubData`는 크기 0 버퍼에 쓰는 `GL_INVALID_VALUE`가 됩니다(B12: 6번). 또 `any_faults`인 컨텍스트의 `agx_flush`는 펜스를 NULL로 돌려줍니다(투영 `agx_pipe.c` `agx_flush`) [가설: Blender `GPU_fence_wait`의 주소 0 읽기와 맞음]. 첫 실패는 추적의 첫 `reject-batch` 줄(GPUVA 배치 시작 `agx_win32_gpuva_batch.c` 560의 `batch_refuse(1, 줄)`, KMD 할당 거절 5 등)이 이름으로 보여 줍니다. 이번에 넣은 `reject-wgl-resource` ⑦의 1 비트가 "이미 막힌 상태"인지를 가릅니다.

잠금이 닿는 범위: ICD의 GPUVA 배치 상태는 배치마다(`batch->windows_batch`) 있고 여러 배치가 동시에 열려 있어도 됩니다(`agx_win32_gpuva_batch.c` 560 EXP1071 주석). 백엔드 전체에 걸리는 `EncoderAllocationIntent`는 `AgxWin32AsahiEncoderCreate` 한 호출 안에서 켜고 끕니다(`agx_win32_asahi_bo.c` 561·567). `ActiveCapture`는 비GPUVA 배치 경로(`agx_win32_asahi_batch.c` 111 켬, 467 끔: 배치 시작부터 제출까지 걸침)의 것이라 ICD(GPUVA) 경로에서는 쓰이지 않는다고 봅니다 [코드상: GPUVA 빌드의 `AgxWin32AsahiBatchBegin`은 `agx_win32_gpuva_batch.c` 것]. `ActiveEmission`은 파이프라인 방출 범위(`agx_win32_asahi_pipeline.c`)에서 켜고 끄며, 한 호출 안인지는 끝까지 따라가 보지 않았습니다 [미확인].

코드로 확정하지 못한 후보와 그것을 가르는 시험(`nwgl_probe.exe`, 요청서 2·3·4절):

| 후보 | 코드에서 본 것 | 가르는 시험 |
|---|---|---|
| 위 1의 경합 | 잠금 없음은 확인, Blender에서 실제로 겹쳤는지는 모름 | `shared`(두 스레드가 동시에 300번씩 할당, 공유 버퍼·프로그램·펜스 주고받기), 추적의 `measure-wgl-serial-*` 넷째 값(겹친 횟수), P1과 P3(`APPLE_AGX_ICD_SERIALIZE=0`) 비교 |
| 위 2의 16개 한도 | 확인 | `shared contexts wanted=24 made=` |
| umd_* 장치의 할당 4096개 한도(코드상 확실, Blender가 닿았는지가 미확인) | `umd_win32_screen.c` 1010 `AdmissionUmdScreenFreeSlot`, `ADMISSION_UMD_SCREEN_BUFFER_LIMIT` = `AGX_WIN32_CONSTRUCTION_MAX_OBJECTS` 4096. 빈 칸이 없으면 할당 실패. BO는 64 KiB 단위라 작은 GL 버퍼도 한 칸씩 씀. Blender가 몇 개를 쓰는지는 모름. Blender 시작 검사(작은 큐브맵)에서도 OOM이 나서 이것만으로는 설명되지 않음 | `buffers live wanted=5000 made=`, `reject-wgl-resource` ⑧(LiveBos) |
| General 등급 최대 크기 | KMD `lifecycle.c` 735 `AdmissionGeneralMaximumBytes`(값은 실행 때 정해짐) | `buffers size=268435456 ...` 등 크기별 줄 |
| 큐브맵·밉 1 레이어 연결·float 읽기 | Blender 시작 검사(`detect_mip_render_workaround`)가 OOM으로 끝남 | `cubemap`(같은 순서, 호출마다 `glGetError`) |
| 숨긴 창 보조 컨텍스트, Win32 오류 1400 | 어디서 1400이 나는지 코드로 못 찾음 | `shared step=window/create/current-main-thread/worker-current`의 `GetLastError` |

### 바꾼 것

| 파일 | 내용 |
|---|---|
| `drivers/apple-agx/mesa/winsys/agx_win32_asahi_bo.h` | 백엔드 칸 `int GlCaps` 추가(주석 포함). `Multisample` 주석 고침 |
| `drivers/apple-agx/mesa/scripts/native-asahi-batch-lifecycle.py` | 화면 생성자: `backend->GlCaps`면 `agx_init_compute_caps(screen)`, 아니면 2781과 같은 여섯 줄(`query_so_overflow`, `query_buffer_object`, `compute`, `max_stream_output_buffers`, `stream_output_pause_resume`, `stream_output_interleave_buffers`)을 끔. `query_memory_info`·`query_pipeline_statistics_single`은 모두에게 그대로 끔. NOMSAA 주석 고침 |
| `drivers/apple-agx/windows/icd/agx_wgl_icd.cpp` | `GlCaps`·`Multisample` = 1(`APPLE_AGX_ICD_GL_CAPS=0`이면 0), `wgl_is_format_supported`(창 형식은 단일 표본), `wgl_resource_create` 실패 기록, 잠금 설치(훅 설치 뒤 마지막)와 `measure-wgl-p48` 기록, present·메모리 DC 표시에 드라이버 잠금 |
| `drivers/apple-agx/windows/icd/agx_wgl_serialize.c`, `.h` (새 파일) | 위 B의 잠금 |
| `drivers/apple-agx/windows/icd/gen-wgl-serialize.py` (새 파일) | 감싸기 목록 생성기 |
| `drivers/apple-agx/windows/icd/agx_wgl_draw_hook.c` | 컨텍스트 표 64칸, 마지막 것 먼저 찾기 |
| `drivers/apple-agx/windows/icd/build-icd-arm64.ps1`, `build-icd-x86.ps1` | 생성기 실행(출력 폴더에 헤더, 포함 경로에 출력 폴더), 단위에 `agx_wgl_serialize.c` 추가(x86 스크립트는 같은 단위 목록을 유지하려고 함께 고침, 이번 패키지에는 x86 ICD 없음) |
| `nwoas-tests/p48-gl-probe/` (새 폴더) | `nwgl_probe.c`, `build.ps1` — 시험 일곱 개(info, buffers, cubemap, shared, xfb, msaa, compute) |
| `agx-build-p48/14-probe-p48.ps1` (새 파일) | 결과물 폴더 맨 위에 `nwgl_probe.exe`, `source/nwgl_probe/`, `logs/build-nwgl-probe.log`, SHA256SUMS 다시 씀 |
| `build-p48.sh` (새 파일) | build-p47.sh 바탕, PACKAGE_BUILD 2782, 실행 이름 `j274p48-<시각>`, 14단계 추가. P47 단계 스크립트는 `agx-build-p47/`에서 그대로 씀(같은 내용으로 다시 복사) |

D3D UMD 4개와 KMD: 소스 차이는 백엔드 구조체의 칸 하나(0으로 할당되는 HeapAlloc, `HEAP_ZERO_MEMORY` 확인: `agx_d3d10_windows.cpp` 591 장치 구조체, `agx_d3d12_windows.cpp` 1073 소유자)와 0일 때 2781과 같은 줄을 실행하는 분기 하나입니다. D3D 소유자는 `GlCaps`를 쓰지 않으므로 동작은 같다고 봅니다 [코드상, 실기 확인 전]. 바이너리는 다시 빌드되어 바이트가 다릅니다. KMD 소스는 바꾸지 않았습니다.

### 빌드 기록

`build-p48.sh`를 처음부터 한 번(실행 이름 `j274p48-11270323`, 2026-11-27 03:23~03:31): 14단계 모두 rc=0, prlctl 재시도 없음. DriverVer 30.0.2782.0, KMD 빌드 경고 46 · 오류 0(2781과 같음), STAMPINF/INF2CAT/SIGN 0, `Package versions coherent: 30.0.2782.0`. INFVERIF_RC 1627, 내용은 2781과 같은 ERROR(1322) 넷(결과물 경로만 빼고 `diff` 0). ICD 단계: 생성기 `screen=78 context=148`, `COMPILE_PASS 25 warnings=63`(2781은 24개·61: 늘어난 2개는 새 단위의 clang-cl 미사용 인자 `/Zc:*` 둘, 새 코드의 경고 없음), `LINK_PASS`, `PE AA64 machine (ARM64)`, `EXPORTS_DRV 19/19`, 내보내기 51개·의존 DLL은 2781과 같음. 결과물 `vm-share/media/nwoas/out/j274-full-20261127-0323-p48`(맨 위에 `nwgl_probe.exe`), 단계 기록 `build-logs/p48-20261127-0323-p48-step*.log`, 전체 출력 `build-logs/p48-full-run.txt`.

- 앞선 시도 셋(기록 `build-logs/p48-full-run-attempt{1,2,3}-*.txt`): 1·3은 prlctl이 `PrlJob_GetRetCode`/`PrlJob_GetResult: Invalid argument`로 단계를 끝냄(rc=255, VM의 tasklist에 남은 빌드 없음). 그래서 `build-p48.sh`는 rc=255이고 기록이 그 줄뿐일 때만 그 단계를 한 번 더 돌립니다. 2는 `agx_wgl_serialize.c`가 `pipe_screen`의 const 칸(`caps` 등) 때문에 구조체 대입을 못 해 컴파일 실패 → `memcpy`로 고침. 이 시도들의 클로저 폴더(`AD04-fullcompiler-001\asahi-*-j274p48-1127030{5,6}`, `-11270316`)와 시도 2의 `C:\agx\p47-icd-20261127-0306-p48`(컴파일 오류 기록), `C:\agx\p37-forwarder-20261127-0306-p48`는 VM에 기록으로 남겼습니다. 개발 중에만 쓴 `C:\agx\p48-gl-probe-dev`, `C:\agx\p47-icd-p48dev1`과 맥 쪽 참고 사본 `vm-share/media/nwoas/p48-ref`(VM에서 복사한 Mesa 소스)는 지웠습니다(실행 출력은 `build-logs/p48-probe-vm-dev-run.txt`로 옮김).
- 첫 P48 빌드의 D3D UMD·KMD 단계(09·11·11y)는 시도 2·마지막 실행에서 모두 통과했습니다.

| 파일 | 바이트 | sha256 |
|---|---|---|
| AppleAgxOpenGL64.dll (ARM64 ICD) | 18372096 | `fc5685a0d6b278638626b94d62957fb39636ce663c53153d0f0415d3dbb234f1` |
| AppleAgxRenderAdmission.sys | 654096 | `fbb785ca449becf5ed1a19fe0bc9974162acdca7c98a82e04d82b51c5dd5efe4` |
| AppleAgxRenderAdmissionUmd.dll (ARM64X 전달) | 14848 | `e21955a4a85274bd735fa681d0fd124072a8a2c5c9f8ab60fe893e07ffafc183` |
| AppleAgxRenderAdmissionUmdArm64.dll | 13524480 | `f687bbe0ce78c7f8c62176e11d001999f492ec908db9cd9ca50e225a991ccd89` |
| AppleAgxRenderAdmissionUmdX64.dll | 14093824 | `9d774a3e91ed469298eb64eb0adf3f23b92ab956889670cb3c8979036cd6c5df` |
| AppleAgxRenderAdmissionUmd32.dll (x86) | 13740544 | `27468028816d3ced00490b05d557e9e6959e8f458162aac56bc13c6d2f3c141a` |
| AppleAgxRenderAdmission.arm64xwow.inf | 5824 | `440673b004001b1b90cea95a82134d68f6b35a586861bf18050d6c8a19c36071` |
| appleagxrenderadmission.cat | 5101 | `268098c03562d602cd7f9f1946841ab1773ebc288e8904d5fa18617cad1bd671` |
| nwgl_probe.exe (결과물 폴더 맨 위, 패키지 밖) | 225280 | `551293c317e713a545709aa45b3db8167cf16da2f8706c976a910e8c2c363e70` |

### 시험 프로그램(VM에서 돈 것만 확인)

`nwgl_probe.exe`를 VM의 로그인 사용자 세션(`prlctl exec "Windows 11" --current-user`)에서 실행했습니다. VM의 OpenGL은 Parallels의 것이고 우리 ICD가 아닙니다. 프로그램이 일곱 시험을 모두 돌고 각각 `result=` 줄을 내는지만 본 것입니다(전문 `build-logs/p48-probe-vm-run.txt`, 개발 중 실행 `build-logs/p48-probe-vm-dev-run.txt`):

```
NWGL start core-request=4.6 ok=0 error=0x2095   (4.5, 4.4도 같음)
NWGL start core-request=4.3 ok=1 error=0x0
NWGL info version="4.3 - Build 27.1.0" glsl="4.30" GL_MAJOR=4 GL_MINOR=3 profile_mask=0x1 override=0 result=PASS
NWGL buffers failed_checks=0 gl_errors=0 result=PASS
NWGL cubemap status=0x8cd5 read=1.000,0.500,0.000,0.000 matches_clear=1 gl_errors=0 result=PASS
NWGL shared failed_checks=0 result=PASS
NWGL xfb overflow_ext=0 gl_errors=0 result=PASS
NWGL msaa gl_errors=0 result=PASS
NWGL compute gl_errors=0 result=PASS
NWGL summary info=PASS buffers=PASS cubemap=PASS shared=PASS xfb=PASS msaa=PASS compute=PASS passed=7 failed=0
```

### 아직 모르는 것 (실기에서 가를 것, `P48-HW-REQUEST.md`)

- M1에서 실제로 몇 판이 나오는지. 코드상 이번에 푼 caps가 version.c의 확장 조건 전부를 채우는지는 실행해 봐야 압니다. `info`의 `gate=X.Y missing=` 줄이 남은 것을 이름으로 보여 줍니다. 상수 조건(예: 4.3의 정점 단계 uniform block 14개 이상)은 `limit` 줄로 봅니다.
- 켠 기능이 GL 경로에서 실제로 맞게 도는지: compute(`compute`), 변환 피드백과 SO 넘침 질의(`xfb`), 4x MSAA와 resolve(`msaa`). D3D가 같은 pipe 함수를 쓰지만 GL에서 처음 쓰는 조합이 있습니다(예: GL 변환 피드백, `glBlitFramebuffer` resolve).
- Blender의 `GL_OUT_OF_MEMORY`가 위 B의 어느 후보였는지, 그리고 잠금·64칸으로 사라지는지. `Win32 Error 1400`의 출처.
- 잠금의 비용(한 스레드만 쓰는 게임 등에서는 경합이 없어 진입·해제 비용만 듦)과, 펜스 대기 중 다른 스레드가 기다리는 것이 Blender 반응성에 주는 영향.

## P50 (NWOAS-J274, 2026-11-27) — OpenGL ICD: 층 여러 개 프레임버퍼 지우기를 층마다, 한 번의 거절이 백엔드를 막지 않게, 살아 있는 할당 4096개 한도 풀기 (판 2783)

결론: **2782의 `reject-private-escape ... 00002020 00000006 00000001`은 텍스처 읽기의 거절이 아니었습니다. `0x2020`은 32x32 타일 크기, `6`은 층 수이고, 거절된 것은 큐브맵 밉 1을 층으로 붙인(`glFramebufferTexture`) 프레임버퍼의 `glClear`가 만든 층 6개짜리 렌더입니다. KMD는 층 1개짜리 렌더만 만듭니다(코드로 확정). `glGetTexImage`는 그 렌더를 내보내게 했을 뿐입니다. 이제 ICD가 층 여러 개 프레임버퍼의 지우기를 층마다 하나씩 합니다(D3D 소유자가 이미 하던 방식). 한 번의 거절이 백엔드를 영구히 Failed로 만들던 번짐은 ICD에서만 그 배치 하나를 버리는 것으로 바꿨고, 고장 난 GL 컨텍스트는 그 호출이 끝나면 되살립니다. 살아 있는 할당 한도는 두 곳(umd_* 칸 표 4096, 구성 표 4096)이었고 ICD에서만 262144로 늘렸습니다. KMD 소스는 바꾸지 않았습니다** [빌드만, 실기 전].

남은 것(알려진 막힘): 셰이더가 `gl_Layer`를 쓰는 그리기(층 렌더링)와 Mesa 자신의 가위·마스크 층 지우기(인스턴스 `gl_Layer` 그리기)는 여전히 층 여러 개 렌더가 되어 KMD가 거절합니다. 이제는 그 배치만 사라지고 컨텍스트는 살아 있습니다(`reject-wgl-layered-draw`로 보임). 이것을 풀려면 KMD·G4 빌더가 층 렌더(펌웨어의 층 칸)를 만들어야 하며, 실기 없이 펌웨어 명령을 추측으로 짜지 않았습니다.

### A. `0x2020` escape 거절의 원인 (코드로 확정)

거절 줄의 값은 `umd_gpuva_windows.c` 2992줄(`private_escape`)이 `{operation, hr, width, height, utile, layers, samples}` 순서로 적은 것입니다. `utile`은 `(UtileWidth<<8)|UtileHeight`(같은 함수 2969줄 근처의 계산)라 `0x2020` = 32x32 타일입니다. 그러므로 2782 줄 `00000001 80070057 00000001 00000001 00002020 00000006 00000001`은 "ACQUIRE(1), E_INVALIDARG, 1x1, 32x32 타일, **층 6**, 표본 1"입니다. D3D에서 통과한 줄(`measure-scene-escape ... 00000500 000002d0 00002020 00000101 ...`)은 같은 함수의 측정 줄로, 여섯째 값이 `layers | samples<<8` = 층 1·표본 1입니다. 다른 것은 층 수 하나입니다.

| 단계 | 파일:줄 (이번 작업 트리) | 내용 |
|---|---|---|
| 층 수가 정해지는 곳 | 고정 Mesa `src/gallium/drivers/asahi/agx_pipe.c` 1382 (VM의 `AD04-d3d10-frontend-build\mesa`) | `c->layers = MAX2(util_framebuffer_get_num_layers(framebuffer), 1)`. `util_framebuffer_get_num_layers`(`u_framebuffer.c` 193)는 붙은 표면의 `last_layer - first_layer + 1` 중 최대 |
| 층 프레임버퍼 | Blender `gl_backend.cc` 347 `detect_mip_render_workaround`(아래 E), 시험 `nwgl_probe cubemap` | 2x2 큐브맵 밉 1(1x1)을 `glFramebufferTexture(..., tex, 1)`로 붙임 → 표면 층 0~5 → 렌더 층 6, 크기 1x1 |
| 배치 → 요청 | `mesa/winsys/agx_win32_gpuva_batch.c` 1005 `memcpy(&native_render,render,...)`, 843 `request.Layers=render->Layers` | Asahi의 렌더 명령을 그대로 KMD 장면 요청에 넣음 |
| KMD 거절 | `render-admission/src/gpuva_g3_windows.c` 2930 `q.Layers!=1u` → `PRIVATE_CAPTURE(5u)`, `STATUS_INVALID_PARAMETER`(UMD에 E_INVALIDARG) | 2969 `render.Layers=1;render.Samples=1;` — KMD의 장면 저장소는 층 1개 크기로만 만들어짐 |
| G4 빌더도 거절 | `shared/src/apple_agx_g4_builder.c` 33, 181 `G4_REFUSE(5u, render.Layers != 1u)`, 285 | 펌웨어 렌더 명령을 층 1개로만 채움(`apple_agx_g4_submit.h` 333~340의 층 크기 계산은 있으나 빌더가 쓰지 않음) |
| 번짐 | 2782 `agx_win32_gpuva_batch.c` 1013(`prepare_process_buffers` 실패 → 추적 `reject-batch 3 000003f5`), 1188 `AGX_WIN32_ASAHI_FAIL(b,4u)`(추적 `reject-batch 4 000404a4`), `agx_win32_asahi_bo.c` 415 `b->Failed`면 `agx_bo_create`가 NULL | 이후 모든 자원 만들기가 `reject-wgl-resource ... 00000003`(Failed|GpuvaReady) |

읽기 자체(`glGetTexImage`, `glReadPixels`, `glGetTextureSubImage`)는 층 렌더를 만들지 않습니다. 고정 Mesa의 `u_blitter.c` `do_blits`(1865)는 층 여러 개 복사를 `psurf->last_layer = psurf->first_layer`로 층마다 그리고, Asahi `agx_blit`(`agx_blit.c` 521)은 되는 경우 compute 복사를 씁니다. 큐브맵 6면·배열 층·밉·3D·정수/깊이 형식의 읽기가 따로 거절되는 코드 경로는 찾지 못했습니다. 그래서 과제의 "읽기가 왜 거절되는가"는 "읽기 앞의 층 지우기가 거절됐다"가 답이고, `readback` 시험(D)은 이 결론을 실기에서 확인하는 것입니다.

고친 것(ICD만): `agx_wgl_draw_hook.c`가 컨텍스트의 `set_framebuffer_state`·`clear`를 감쌉니다. 앞단이 마지막으로 준 프레임버퍼를 참조와 함께 보관하고(`util_copy_framebuffer_state`), 그 층 수가 2 이상이면 `clear`를 층마다 "그 층 하나만 붙인 프레임버퍼 + 같은 지우기"로 부른 뒤 원래 프레임버퍼를 다시 줍니다. 붙은 것 중 층이 모자란 것은 그 층의 지우기 비트에서 뺍니다. 드라이버가 지우는 동안 감싼 표를 거쳐 프레임버퍼를 바꿔도(u_blitter의 저장·복원) 되도록, 나누기와 복원은 그 순간에 뜬 복사본으로 합니다. D3D 소유자가 같은 이유로 이미 하는 방식입니다(`mesa/d3d11/agx_wddm2_ddi.cpp` 750 ClearView, `mesa/winsys/agx_d3d12_windows.cpp` 2309). 층 렌더가 아니라 층 1개 렌더 N개가 되므로 KMD·빌더를 바꿀 필요가 없습니다. 비용은 층 수만큼의 빠른 지우기 배치입니다(큐브맵 6개).

KMD를 바꾸지 않은 이유: 층 렌더를 받으려면 KMD 장면 저장소 크기(2969), 빌더가 펌웨어 명령에 쓰는 층 칸(33·181·285, 템플릿 객체 18·19의 위치), 타일맵·TPC 크기(`apple_agx_g4_submit.h` 333~340은 층을 곱하지만 그 결과를 쓰는 곳이 층 1에 묶여 있음)를 함께 바꿔야 하고, 그 펌웨어 칸의 위치는 이 저장소에서 확인되지 않았습니다. 실기 없이 펌웨어 명령을 바꾸면 GPU 펌웨어가 멈출 수 있어 넣지 않았습니다.

### B. 실패 상태 고정 없애기

2782에서 한 번의 실패가 끝까지 가는 길은 둘이었습니다.

1. 백엔드 `Failed`: 렌더·compute 제출이 거절되면 `AGX_WIN32_ASAHI_FAIL(b,4u)`(2782 `agx_win32_gpuva_batch.c` 1188·1313), 배치 시작이 거절되면 `native-asahi-batch-lifecycle.py` 146(2782)이 `Failed = 1`. 그 뒤 `agx_bo_create`(`agx_win32_asahi_bo.c` 415)·`AgxWin32AsahiBatchBegin`(`agx_win32_gpuva_batch.c` 564)·제출(959) 등이 모두 거절.
2. 컨텍스트 `any_faults`: 같은 거절에서 `agx_batch_submit`(lifecycle 2782 197 `if (!entered) ctx->any_faults = true;`)과 수십 곳의 encoder·descriptor 실패가 켬. 켜지면 그 컨텍스트의 모든 그리기(`AgxWin32AsahiBatchDrawAllowed`), 배치 flush(lifecycle 의 `agx_flush_batch` 본문: `any_faults`면 Abort+reset), compute 배치(`agx_get_compute_batch`)가 거절되고, `agx_flush`는 펜스를 NULL로 돌려줌.

고친 것(백엔드 칸 `GlRecover`, ICD만 1; D3D 소유자는 0 = 2782와 같은 줄):

| 파일 | 바꾼 것 |
|---|---|
| `mesa/winsys/agx_win32_asahi_bo.h` | 칸 `GlRecover`, `LiveCapacity`, `RecoveredRefusals`(설명 주석) |
| `mesa/winsys/agx_win32_gpuva_batch.c` 1191·1318 | 제출 거절에서 `!b->GlRecover || b->Gpuva.Terminal`일 때만 `AGX_WIN32_ASAHI_FAIL`. `Terminal`은 `agx_win32_gpuva.c` `AgxWin32GpuvaSubmit`이 상주·페이징·제출 결과가 불확실할 때(MakeResident 3, 페이징 대기 실패, Submit 2, Evict 실패) 켜는 칸이라, 꺼져 있으면 되돌리기가 확실히 끝난 거절입니다 |
| 같은 파일 끝 `AgxWin32AsahiRefusalRecoverable`, `AgxWin32AsahiRecoverContext` (새 함수) | 앞의 것: GlRecover이고 백엔드가 Failed·Terminal·Closing이 아니면 1. 뒤의 것: 고장 난 컨텍스트의 활성 배치를 모두 버리고(Abort + `agx_batch_reset`, 고장 난 컨텍스트의 flush가 하던 것과 같음), 거절된 제출 배치를 정리하고(`agx_cleanup_batches`), 하나라도 남으면 고장 그대로(-1), 아니면 `any_faults`를 끄고 `ctx->batch = NULL`, `agx_dirty_all` |
| `mesa/scripts/native-asahi-batch-lifecycle.py` | `agx_batch_init`: GlRecover면 `Failed = 1`을 하지 않음(`any_faults`는 켬 → 호출 뒤 되살림). `agx_batch_submit`: 거절이 `AgxWin32AsahiRefusalRecoverable`이면 `any_faults`를 켜지 않음 — 그 배치 하나만 사라지고 같은 호출의 다른 배치는 그대로 나감 |
| `windows/icd/agx_wgl_serialize.c/.h` | 잠금 깊이를 세고, 컨텍스트 함수의 가장 바깥 호출이 끝날 때(아직 잠금 안) `AgxWglSerialRecover(ctx)`를 부름 |
| `windows/icd/agx_wgl_icd.cpp` | `GlRecover = 1`(`APPLE_AGX_ICD_RECOVER=0`이면 0 = 2782), `wgl_recover` → `AgxWin32AsahiRecoverContext`, 실패 뒤에만 `measure-wgl-recover`(32줄까지)·`reject-wgl-recover`(8줄까지) |

정말 회복할 수 없는 실패는 그대로 고정됩니다: `Gpuva.Terminal`(불확실한 상주), `agx_win32_asahi_bo.c`·`capture.c`·`pipeline.c`의 `AGX_WIN32_ASAHI_FAIL` 자리(17+1+1곳: 되돌리지 못한 Windows 자원을 쥔 `UnpublishedBo`, 참조 수 깨짐, 매핑 실패, 캡처 표 깨짐 — 한 곳씩 읽고 모두 고정으로 둠), 배치 Abort·Release가 실패해 배치가 남는 경우. 장치 제거(D3DKMT가 돌려주는 장치 제거 상태)는 umd_* 쪽 `DrawTerminal` 자리(`umd_gpuva_windows.c` 591·892·899 등, 상주·잠금 결과가 불확실한 경우)나 GPUVA `Terminal`로 이어져 고정될 것으로 봅니다. 장치 제거의 모든 경로를 끝까지 따라가 확인하지는 않았습니다 [미확인].

GL 오류로 보이는지: 할당 실패(`agx_bo_create` NULL)는 Mesa가 원래 그 호출의 `GL_OUT_OF_MEMORY`로 알립니다(P48 실기 P1b에서 한도 거절도 고정되지 않았음: 상태 값 2). 거절된 제출(flush)은 Mesa에 오류를 돌려줄 길이 없어 GL 오류가 나지 않습니다. 그 배치의 그림이 빠질 뿐입니다(추적 `reject-batch 3`). 이 부분을 GL 오류로 만들지는 않았습니다.

호스트 시험: 이 경로는 투영된 Asahi(`agx_state.h`)와 Windows 콜백 위에서만 컴파일되고, 기존 시험(`agx_win32_asahi_pool_test.c` 181, `agx_win32_asahi_pipeline_test.c` 212의 고정 Failed 확인)은 클로저 빌드에서 제외된 고정물 단위라(`build-asahi-runtime-closure.py` 690 `excluded_fixture_units`) 이 맥에서 돌릴 수 있는 시험이 없습니다. 실기 `recover`·`layered` 시험과 P2a 비교(`APPLE_AGX_ICD_RECOVER=0`)가 가릅니다.

### C. 살아 있는 할당 4096개 한도

한도는 두 곳이었습니다(둘 다 `AGX_WIN32_CONSTRUCTION_MAX_OBJECTS` 4096).

| 곳 | 2782 | P50 |
|---|---|---|
| umd_* 장치의 칸 표 `ScreenBuffers` (`umd_internal.h`, `umd_win32_screen.c` 2782 124 `AdmissionUmdScreenFreeSlot`) | 장치 구조체 안의 배열 4096칸. 실기 P1b `reject-screen-create ... 00001000`(첫 값 = 살아 있던 칸 4096) | D3D 장치: 같은 4096칸 배열(`ScreenBufferInline`)을 포인터 `ScreenBuffers`가 가리킴(두 초기화 자리 `umd_runtime_device.c`). ICD: `AdmissionUmdScreenBuffersReserve`로 262144칸 주소 공간을 예약하고 4096칸씩 필요할 때 커밋(칸은 움직이지 않음 — 칸 포인터를 넘겨주는 코드가 그대로 맞음). `FreeSlot`은 ICD 표에서만 "빈 칸 하한" 힌트에서 찾기 시작(칸을 비우는 네 곳에서 하한을 내림), 결과는 2782와 같이 가장 낮은 빈 칸 |
| winsys 구성 표 `AGX_WIN32_CONSTRUCTION_SPACE` (`agx_win32_construction_address.[ch]`, 모든 native BO가 한 칸) | `Objects[4096]`, 찾기마다 4096칸 전부 훑음 | 첫 4096칸은 그대로, `AgxWin32ConstructionSetCapacity`(ICD: 백엔드 `LiveCapacity` → `AgxWin32AsahiAttach`가 부름)면 힙 블록 `Extra`로 이어짐. 찾기는 `HighWater` 아래만, 토큰 힌트 표(검증 후 사용, 용량을 넓힌 표만), 빈 칸 하한. 기본 용량에서 결과가 2782와 같은지는 무작위 조작 비교로 확인(아래 호스트 시험) |

한도에 닿으면: 칸 표·구성 표가 거절하면 `agx_bo_create`가 그 할당만 NULL(`agx_win32_asahi_bo.c` 482~496의 "clean refusal" 경로, 백엔드는 Failed가 아님) → 그 GL 호출의 `GL_OUT_OF_MEMORY`.

다른 한도(찾아본 것): 백엔드 핸들 표(`handle_map_put`, 두 배씩 늘어남), BO 캐시 128(재사용 캐시일 뿐), 지연 VA 해제 64(넘으면 기다림), KMD: 할당 개수 표는 찾지 못했습니다(할당은 dxgkrnl 객체, KMD는 할당마다 private data를 받음; `render-admission/src`에서 4096·65536 개수 상수를 grep). 실제 한계는 메모리입니다. native BO는 최소 64 KiB(`agx_bo_create`의 64 KiB 올림)라 20000개 = 1.25 GiB, 65536개 = 4 GiB이고, 이것이 들어가는지는 그때의 GPU 풀(구역 3) 크기가 정합니다 [미측정]. 성능 주의: umd_* 쪽 토큰 힌트 캐시는 8192칸(`ADMISSION_UMD_SLOT_CACHE_SIZE`, D3D와 공유라 그대로)이라 살아 있는 칸이 그보다 많으면 찾기가 칸 높이만큼 훑는 경우가 늘어납니다(`buffers`의 `live_ms`로 봄).

`agx_d3d10_windows.cpp` 316의 `static_assert(ADMISSION_UMD_SCREEN_BUFFER_LIMIT<=0xffff)`는 그대로 맞습니다(상수 4096은 바꾸지 않음).

### D. 시험 프로그램 `nwoas-tests/p50-gl-probe/` (P48 것을 복사해 늘림, P48 폴더는 그대로)

| 시험 | 내용 |
|---|---|
| `readback` (새) | 층 하나만 붙인 프레임버퍼로 쓰고(지우기, 삼각형 하나) `glReadPixels`·`glGetTexImage`·`glGetTextureSubImage`(4.5, 없으면 `skipped=1`)로 읽어 값 비교: 2D, 큐브 6면, 2D 배열 3층, 3D 4장, 밉 1·2; RGBA8, RGBA16F, R32F, DEPTH24_STENCIL8(깊이/스텐실), RGBA32UI, R32I. 쓰기 경로와 떼어 보는 `3d-upload`(업로드한 3D를 읽기) |
| `layered` (새) | 큐브맵을 층으로 붙여 `glClear` → 6면 모두 확인(이번 고침). 이어 `gl_Layer` 그리기(판정 안 함, 알려진 막힘), 그 뒤 보통 그리기 |
| `recover` (새) | 3.5 GiB 버퍼, 16384² RGBA32F 텍스처, 층 그리기(거절)를 일부러 낸 뒤 매번 새 할당·그리기·`glReadPixels`·펜스, 마지막에 버퍼 100개. 판정은 뒤 단계만 |
| `blenderinit` (새, E) | 아래 E의 순서 |
| `buffers` | 동시 20000개, `live_ms`, 그 뒤 새 버퍼와 그리기(`after ... ok=1`) |
| `--isolate` | 시험마다 자기 자신을 새 프로세스로(같은 `--timeout`, stdout 상속, 띄우기 전 `fflush`), 자식 종료 코드를 `NWGL isolate test=... exit=`로, 시간 넘으면 `hung=1` |

그 밖의 새 파일: `nwoas-tests/p50-construction-diff/`(C의 비교 시험), `build-p50.sh`(build-p48.sh 바탕, PACKAGE_BUILD 2783, 실행 이름 `j274p50-<시각>`, 14단계를 `agx-build/scripts-p50`에서), `agx-build-p50/14-probe-p50.ps1`(14-probe-p48의 사본, `nwoas-tests/p50-gl-probe`를 빌드해 결과물 폴더 맨 위에 둠). P47 단계 스크립트는 그대로 씁니다.

### E. Blender 4.5가 밟는 순서 (소스에서 확인)

VM에서 `curl`로 공식 저장소 `projects.blender.org/blender/blender`의 `blender-v4.5-release` 가지 원문을 받아 읽었습니다(2026-11-27, 읽은 뒤 사본은 지움). 줄 번호는 그 파일 기준입니다.

1. `intern/ghost/intern/GHOST_ContextWGL.cc`: 더미 창·컨텍스트로 WGL 확장 목록(392~423), `wglChoosePixelFormatARB`(449; 속성은 `makeAttribList` 275~309: OpenGL, 창, 이중 버퍼, 전체 가속, RGBA, 색 24비트, `needAlpha`면 알파 8비트, 입체면 stereo; 돌아온 첫 형식을 씀 452), `SetPixelFormat`(536), `wglCreateContextAttribsARB(m_hDC, s_sharedHGLRC, ...)`(601, 첫 컨텍스트가 공유 대상 `s_sharedHGLRC`가 됨 617), `wglMakeCurrent`(620).
2. `GHOST_WindowWin32.cc` 636~650·`GHOST_SystemWin32.cc` 341~355: 코어 4.6부터 4.3까지 내려가며 시도. 창 컨텍스트는 알파 없이, 오프스크린 컨텍스트는 알파를 요청(생성자 둘째 인자). 컨텍스트 플래그는 디버그 컨텍스트일 때만, 재설정 알림 방식은 `GHOST_ContextWGL.hh` 15~16에서 0(속성을 넣지 않음).
3. `source/blender/gpu/opengl/gl_context.cc` 37~: `GLContext` 생성자가 16바이트 기본 속성 VBO를 만듦.
4. `gl_backend.cc` 650~ `capabilities_init`: `glGetIntegerv` 질의들, `GL_NUM_EXTENSIONS`와 `glGetStringi`, compute 작업 그룹, SSBO 크기. 층 렌더링 지원(`GLContext::layered_rendering_support`)은 `GL_ARB_shader_viewport_layer_array` 하나로 정함(716~717) — 2782 ICD는 이것을 알리므로(P48 실기 확장 목록) Blender는 `gl_Layer` 그리기를 쓸 수 있고, 그것이 위 "남은 것"에 걸립니다 [코드상: Blender가 어느 화면에서 쓰는지는 확인 안 함].
5. `gl_backend.cc` 584 → 347 `detect_mip_render_workaround`: 2x2 RGBA16F 큐브맵 밉 2개, 밉 1을 층으로 붙여 지우고 `glGetTexImage`(= 2782의 첫 거절).
6. `source/blender/gpu/intern/gpu_context.cc` 554 `GPUSecondaryContext`: 메인 스레드에서 `GHOST_CreateGPUContext` → `GHOST_SystemWin32.cc` 325 `CreateWindowA("STATIC", "BlenderGLEW", ...)` 64x64 창에 같은 방식으로 컨텍스트(공유), `GPU_context_create`, 풀어 두고 메인 컨텍스트 복원, 나중에 작업 스레드에서 활성화.

`blenderinit`은 1~6을 이 순서로 하고 마지막에 메인 창에서 지우기·그리기·`SwapBuffers`를 합니다. Blender 4.5의 `gl_compilation_subprocess.cc`(셰이더를 하위 프로세스에서 컴파일하는 방식)는 받았지만 시험에 넣지 않았습니다.

### D3D 경로에 주는 영향 (바꾸지 않았다는 근거)

| 바꾼 공유 코드 | D3D 소유자에서 |
|---|---|
| 백엔드 칸 `GlRecover`·`LiveCapacity`·`RecoveredRefusals` | 0으로 할당되는 구조체(P48 절의 `HEAP_ZERO_MEMORY` 확인)라 0. `GlRecover`=0이면 제출 거절 두 곳은 2782와 같은 `AGX_WIN32_ASAHI_FAIL`, lifecycle의 배치 시작 거절은 같은 `Failed = 1`, `AgxWin32AsahiRefusalRecoverable`은 0이라 `any_faults`도 2782처럼 켬. `AgxWin32AsahiRecoverContext`는 ICD만 부름 |
| `AgxWin32AsahiAttach`의 용량 설정 | `LiveCapacity`=0이면 부르지 않음 |
| 구성 표 찾기 | 용량을 넓히지 않으면 힌트 표가 없고, 찾기 범위만 `HighWater`(활성 칸은 그 아래에만 있음)로, 빈 칸 찾기는 하한(`FreeHint`, 그 아래 빈 칸 없음)에서 시작. 두 불변식으로 결과(가장 낮은 빈 칸, 토큰의 그 칸)가 2782와 같음. 2782의 시험 문장(4096칸 한도·한 칸 비운 뒤 그 칸 재사용 등)이 그대로 통과 |
| umd_* 칸 표 | `ScreenBuffers`가 장치 안의 4096칸 배열을 가리키고(초기화 두 곳), `FreeSlot`은 그 표에서는 0부터 찾음(2782와 같음), 넓히기 함수는 그 표에서 FALSE. 칸 비움 네 곳의 하한 갱신은 그 표에서 읽히지 않음. 포인터가 자기 구조체 안을 가리키므로 장치가 옮겨지거나 값으로 복사되면 안 됩니다: `ADMISSION_UMD_DEVICE`를 품은 구조체는 셋(`agx_d3d10_windows.cpp` 329 D3D10 장치, `agx_d3d12_windows.cpp` 63 D3D12 소유자, `agx_wgl_icd.cpp` 57 ICD 어댑터)이고 모두 `HeapAlloc(HEAP_ZERO_MEMORY)` 한 번으로 만들어지며, 그 구조체를 `memcpy`·대입·`HeapReAlloc`하는 곳은 grep으로 찾지 못했습니다(D3D12의 `HeapReAlloc`은 `UploadTargets` 배열만). 장치 초기화가 실패해 `ZeroMemory`되면 포인터와 `HighWater`가 함께 0이라 훑기는 0번 돕니다 |

KMD 소스는 바뀌지 않았습니다(`P50-driver.diff`에 `render-admission/src`가 없음). D3D UMD 네 개와 `.sys`는 다시 빌드되어 바이트가 다릅니다.

### 빌드 기록

`build-p50.sh`를 처음부터 한 번(실행 이름 `j274p50-11270444`, 2026-11-27 04:44~04:53): 14단계 모두 rc=0, prlctl 재시도 없음. DriverVer 30.0.2783.0, KMD 빌드 경고 46 · 오류 0(2782와 같음), STAMPINF/INF2CAT/SIGN 0, `Package versions coherent: 30.0.2783.0`. INFVERIF_RC 1627, 내용은 2782와 같은 ERROR(1322) 넷(System32의 UMD 셋, SysWOW64의 UMD32). D3D UMD(x64·x86, `/W4 /WX`)는 바뀐 umd_* 소스로 경고 없이 컴파일. ICD 단계: 생성기 `screen=78 context=148`, `COMPILE_PASS 25 warnings=63`(2782와 같음: 새 코드의 경고 없음), `LINK_PASS`, `PE AA64 machine (ARM64)`, `EXPORTS_DRV 19/19`, 내보내기 51개(2782와 같은 이름). 결과물 `vm-share/media/nwoas/out/j274-full-20261127-0444-p50`(맨 위에 `nwgl_probe.exe`), 단계 기록 `build-logs/p50-20261127-0444-p50-step*.log`, 전체 출력 `build-logs/p50-full-run.txt`. `AppleAgxOpenGL64.dll` 안에 P50의 추적 이름 다섯(`measure-wgl-p50`, `measure-wgl-recover`, `reject-wgl-recover`, `reject-wgl-layered-draw`, `reject-wgl-live-slots`)이 있음을 `strings`로 확인.

- 앞선 시도 하나(`j274p50-11270427`, 결과물 `out/j274-full-20261127-0427-p50`, 기록 `build-logs/p50-full-run-attempt1.txt`)도 14단계 모두 rc=0이었습니다. 그 뒤 고친 것: 시험 프로그램 `blenderinit`의 픽셀 형식 속성을 Blender `makeAttribList` 원문대로(색 24비트, 오프스크린만 알파 8, 교환 방식·stereo 칸 없음), ICD 칸 표 `FreeSlot`이 끝까지 찼을 때 0부터 한 번 더 찾기, `reject-wgl-layered-draw`의 16줄 한도를 층 수 계산보다 먼저 보기. 그 결과물 폴더는 기록으로 남겼고 실기에는 쓰지 않습니다.

| 파일 | 바이트 | sha256 |
|---|---|---|
| AppleAgxOpenGL64.dll (ARM64 ICD) | 18392064 | `595a7b7a70f97be087c552c6da2e6578976e426a0aedea765dc900c4a49ffdb4` |
| AppleAgxRenderAdmission.sys | 654096 | `8cfce4c27968c02bbc376d680438b2bd7e4c6514d035cffcb986ae6674160e43` |
| AppleAgxRenderAdmissionUmd.dll (ARM64X 전달) | 14848 | `7d8b310d0f405033e2fb06f4e742d201906c4c13d64234daca537ded923d4633` |
| AppleAgxRenderAdmissionUmdArm64.dll | 13526016 | `b31adc1f3a753fd001e96c99370bb1a0c2c960c89cdd6fd3cc1cba392d65f464` |
| AppleAgxRenderAdmissionUmdX64.dll | 14095360 | `77071b471a89a0f495eb21a8bf13912ddc6fc8cfde51366f445627601c01b911` |
| AppleAgxRenderAdmissionUmd32.dll (x86) | 13742080 | `cfdbd01ac31075a80aad5aa8bb43f805597d4c5d87d11fd7a717445a45be10bf` |
| AppleAgxRenderAdmission.arm64xwow.inf | 5824 | `4bc352fa01794e66b4f83476d0b19bddab5b7017c83dfeb134f4e000cf926f1b` |
| appleagxrenderadmission.cat | 5101 | `e06217bc365ffba26bcf92248593d4d20b0c4ea3ebf2d3a360222584ac9404dc` |
| nwgl_probe.exe (결과물 폴더 맨 위, 패키지 밖) | 254464 | `cd92ca0c15401fafa9fd6fbf28d6c05d6486ff4bbe674377a1a0e73e8d3ff04f` |

호스트 시험(이 맥의 clang). ① 비교: 같은 무작위 조작 20만 번(예약 — 새 토큰, 살아 있는 토큰 다시, 다른 serial / 주소 찾기 — 살아 있는·없는 토큰 / 해제 — 맞는·틀린 serial)을 기본 용량에서 바탕 커밋 `772a2e1`의 `agx_win32_construction_address.c`와 이번 것에 각각 돌려 결과 줄(결과 코드·주소)을 비교: 씨앗 1~5 모두 `SAME`(씨앗마다 4096칸이 차서 Capacity로 거절된 예약 약 5만 6천 번 포함). 시험은 `nwoas-tests/p50-construction-diff/run.sh`(새 폴더; `cdiff.c`, 바탕 파일은 `git show`로 임시 폴더에 꺼냄). ② `-std=c11 -Wall -Wextra -Werror -Wno-unused-value`: `agx_win32_construction_address.c` + `agx_win32_construction_address_test.c` → `CTEST_PASS`(2782의 문장 + P50의 용량 넓힘: 12293칸까지 만들기·주소, 용량에서 거절, 같은 토큰의 State/Stale, 4096 너머 두 칸과 그 아래 한 칸을 비운 뒤 가장 낮은 칸부터 재사용, 비운 토큰의 힌트가 무시됨, 힌트 표 크기만큼 떨어진 두 토큰, 전부 비운 뒤 0번 칸, Finalize).

### 시험 프로그램(VM에서 돈 것만 확인)

패키지의 `nwgl_probe.exe`를 VM의 로그인 사용자 세션에서 `--isolate --timeout 240`으로 돌렸습니다. VM의 OpenGL은 Parallels 것(4.3)이고 우리 ICD가 아닙니다. 11개 시험이 각자 새 프로세스로 돌고 `exit=` 줄과 요약이 나오는지를 본 것입니다(전문 `build-logs/p50-probe-vm-run.txt`; 앞선 시도의 것 `p50-probe-vm-run-attempt1.txt`, 개발 중 실행 `p50-probe-vm-dev-run1.txt`·`-run2.txt`):

```
NWGL buffers live_ms=938
NWGL buffers live wanted=20000 made=20000 first_failure=-1 error=0x0
NWGL buffers failed_checks=0 gl_errors=0 result=PASS
NWGL readback checks=90 failed=12 gl_errors=0 result=FAIL
NWGL layered clear status=0x8cd5 layers=6 faces_ok=1/6 faces=255.0.0/0.0.0/0.0.0/0.0.0/0.0.0/0.0.0 gl_error=0x0
NWGL recover step=huge-buffer bytes=3758096384 gl_error=0x501
NWGL recover step=huge-texture size=16384x16384 format=RGBA32F gl_error=0x505
NWGL recover provoked=2 result=PASS
NWGL blenderinit step=secondary-worker done=1 current=1 error=0 compiled=1 fence=0x911a gl_error=0x0 ok=1
NWGL blenderinit step=frame centre=0,255,0 swap=1 error=0 ok=1
NWGL blenderinit main=4.3 secondary=4.3 failed_checks=0 gl_errors=0 result=PASS
NWGL summary isolate=1 info=PASS buffers=PASS cubemap=PASS readback=FAIL layered=FAIL recover=PASS blenderinit=PASS shared=PASS xfb=PASS msaa=PASS compute=PASS passed=9 failed=2
```

- VM의 `readback` 실패 12줄은 모두 3D 텍스처의 1~3번째 장(`glFramebufferTextureLayer`로 붙여 지운 것)이 0으로 읽힌 것이고, 같은 3D를 업로드로 채운 `case=3d-upload`는 `same=1 ok=1`이라 읽기가 아니라 Parallels의 3D 장 쓰기에서 빠진 것으로 봅니다 [VM에서만 본 것]. `layered`의 `faces_ok=1/6`도 Parallels가 층 프레임버퍼 지우기를 0번 층에만 한 것입니다(같은 VM에서 `cubemap`은 PASS: 밉 1 큐브맵의 +X면만 읽음). 우리 ICD는 이 둘을 층마다 나눠 지우므로 실기에서는 다른 값이 나와야 하며, 그것을 요청서가 봅니다. `layered_draw`는 VM에 `GL_ARB_shader_viewport_layer_array`가 없어 `ran=0`.
- 개발 중 첫 실행에서 `readback`의 `2d-draw`가 틀렸던 것은 시험 프로그램의 잘못이었습니다(앞 경우의 깊이·스텐실 첨부가 같은 프레임버퍼에 남아 크기를 16x16으로 줄임). 경우마다 새 프레임버퍼를 쓰게 고친 뒤 `ok=1`.

### 아직 모르는 것 (실기에서 가를 것, `P50-HW-REQUEST.md`)

- 층마다 나눈 지우기가 실기에서 6면 모두에 닿는지(`layered`), 그리고 Blender 시작 검사(`cubemap`, `blenderinit`, B14)가 더 이상 거절을 만들지 않는지.
- 거절된 제출 뒤 컨텍스트가 실제로 계속 그리는지(`recover`의 `after-*`), P2a(`APPLE_AGX_ICD_RECOVER=0`)와의 차이.
- 20000개 동시 할당이 실기의 풀에 들어가는지와 걸리는 시간(`live_ms`). 65536개 이상은 시험하지 않았습니다(64 KiB 최소 단위로 4 GiB).
- Blender가 시작 뒤 `gl_Layer` 그리기를 쓰는지, 쓴다면 어느 때인지(`reject-wgl-layered-draw`). 쓴다면 다음 과제는 KMD·G4 빌더의 층 렌더입니다.
- `readback`이 실기에서 모두 맞는지(이번 코드 분석으로는 읽기 경로에 거절이 없었음).

## P49 (NWOAS-J274, 2026-11-27) — D3D11: Dispatch마다 배치를 끝내던 장벽과 버퍼 복사마다의 CPU 기다림을 없앰 (판 2784)

결론: **2781 GravityMark D3D11의 프레임당 약 190번 제출은 코드로 보면 두 곳에서 나옵니다. ① `Dispatch11`·`DispatchIndirect11`이 매번 `memory_barrier(PIPE_BARRIER_ALL)`을 불러 계산 배치를 하나씩 내보냈고(`Flushing due to: Memory barrier`), ② 버퍼 `CopyResource`·`CopySubresourceRegion`이 CPU `memcpy` 앞에서 원본의 GPU 쓰기와 대상의 GPU 사용을 모두 내보내고 끝날 때까지 기다렸습니다(`Sync writer/reader due to: Windows buffer copy ...`). 둘 다 바꿨습니다. ①은 D3D12 경로가 이미 하던 대로(EXP1850) 장벽을 빼고 asahi의 배치 안 CDM 장벽과 자원 추적에 맡깁니다. ②는 두 버퍼가 GPU에서 쉬고 있으면 기다림 없는 `memcpy`, 아니면 asahi의 GPU 버퍼 복사(D3D12·CopyStructureCount11과 같은 함수)로 배치 안에 넣습니다. 고침마다 스위치(환경 변수 + 레지스트리, 기본 켬)가 있고 끄면 2781~2783과 같은 코드를 탑니다. KMD 소스는 바꾸지 않았습니다** [빌드만, 실기 전].

`QueryGetData`의 `0x887b0001`은 오류가 아니었습니다. `DXGI_DDI_ERR_WASSTILLDRAWING`이고, 이벤트 쿼리가 아직 안 끝났을 때 DDI 규약대로 `pfnSetErrorCb`로 알리는 값입니다. `reject-seterror` 줄은 모든 실패 코드의 SetError를 적는 기록일 뿐이고 그 갈래는 내보내기도 기다림도 하지 않습니다. 바꾸지 않았습니다.

### A. 원인 표 — D3D10/11 경로에서 내보내기·기다림이 나는 곳 (코드로 확인)

줄 번호: `agx_d3d11_ddi.cpp`·`agx_d3d10_windows.cpp`·`agx_win32_asahi_scene.c`·`build-native-asahi-state.py`는 이번 작업 트리, asahi(`agx_batch.c`·`agx_pipe.c`·`agx_query.c`·`agx_state.c`)와 투영된 프런트엔드(`Query.cpp`·`Resource.cpp`)는 2783 빌드의 투영본(VM `C:\agx\AD04-fullcompiler-001\asahi-native-arm64-j274p50-11270444`; P49는 asahi 투영을 바꾸지 않음)입니다.

**A-1. 실기 기록의 사유 글자 → 코드.** 2781 P2의 사유 줄은 512개 메시지마다 "바뀐 항목당 한 줄"이라 줄 수는 횟수가 아닙니다(횟수는 각 줄의 둘째 값). 남은 표본 한 줄(`Flushing due to: Memory`, 215번째 묶음(`0xd7`), 88번째 프레젠트)의 둘째 값은 44, 즉 그 512개 메시지 안에 장벽 내보내기가 44번이었고, 그때까지 프레젠트 88번에 메시지 110,080개(프레임당 약 1,250개)였으므로 장벽만으로 프레임당 약 100번입니다 [표본 한 줄에서 낸 추정].

| 실기 사유(앞 24자) | 2781 줄 수 | 사유를 쓰는 곳 | 부른 D3D11 호출 → 경로 | 내보냄 / 기다림 | 넣은 이유(근거) | P49 |
|---|---|---|---|---|---|---|
| `Flushing due to: Memory…` = "Memory barrier" | 416 | `agx_batch.c` 887 `agx_memory_barrier`(UAV 쓰기가 있는 활성 배치를 모두 내보냄) | `Dispatch`·`DispatchIndirect` → `agx_d3d11_ddi.cpp` 1072·1422 `memory_barrier(PIPE_BARRIER_ALL)` | 계산 배치 하나 제출(기다림 없음), 열린 그리기 배치에 픽셀 셰이더 UAV 쓰기가 있으면 그것도 | 원래 주석: "D3D11 orders a Dispatch's unordered-access writes before every later command (no API barrier exists): the barrier ends the compute batch" | **뺌**(스위치 `D3d11DispatchKeepBatch`) |
| `Sync reader due to: Wind…` = "Windows buffer copy destination" | 383 | `agx_batch.c` 558(제출된 배치를 기다림) ← `agx_sync_readers` | `CopyResource`·`CopySubresourceRegion`(버퍼) → `build-native-asahi-state.py` 5422·5523(투영 `Resource.cpp`의 두 버퍼 갈래) → `agx_win32_asahi_scene.c` 300 | 대상을 쓰는 배치를 모두 내보내고 **CPU가 기다림** | EXP1312: "a CPU copy syncs like a CPU transfer (Asahi agx_prepare_for_map) … CopyStructureCount's compute copy had written the count on the GPU while this memcpy read the stale CPU contents" | **GPU 복사로**(스위치 `D3d11GpuBufferCopy`) |
| `Flush reader due to: Win…` = "Windows buffer copy destination" | 158 | `agx_batch.c` 544(같은 호출의 내보내기 단계) | 위와 같음 | 대상을 쓰는 활성 배치 제출 | 위와 같음 | 위와 같음 |
| `Sync writer due to: Wind…` = "Windows buffer copy source" | 266 | `agx_batch.c` 574(sync) ← `agx_sync_writer` | 위의 복사 → `agx_win32_asahi_scene.c` 298 | 원본을 쓴 배치를 내보내고 **CPU가 기다림** | 위와 같음 | 위와 같음 |
| `Flush reader due to: Wri…` = "Write from other batch" | 287 | `agx_batch.c` 544 ← `agx_batch_writes_internal` 675 | 쓰기를 기록하는 모든 것: Dispatch의 UAV(`agx_pipe.c` 761 `agx_batch_track_image`, `agx_uniforms.c` 166 SSBO), 그리기 대상, GPU 버퍼 복사 | 그 자원을 **읽고 있는** 다른 활성 배치 제출(기다림 없음) | asahi의 쓰기-뒤-읽기 순서(새 쓰기가 앞선 읽기보다 먼저 실행되지 않게) | 그대로(필요한 순서) |
| `Flush writer due to: Rea…` = "Read from another batch" | 77 | `agx_batch.c` 574 ← `agx_batch_reads` 662 | 읽기를 기록하는 모든 것(텍스처·SRV `agx_state.c` 3114, 간접 인자 6198, 복사 원본) | 그 자원을 **쓰고 있는** 다른 활성 배치 제출 | asahi의 읽기-뒤-쓰기 순서 | 그대로(필요한 순서) |
| `Flushing due to: Windows…` = "Windows fence" 또는 "Windows runtime flush"(24자에서 같은 글자) | 86 | `agx_pipe.c` 1805·1823(`pipe->flush`) | 아래 A-2의 `pipe->flush`를 부르는 모든 곳 | 활성 배치 모두 제출, fence가 있으면 `agx_sync_all`로 기다림 | 각 줄 참고 | 사유 기록을 40자로 늘려 둘을 가름(기록만) |
| `Flush reader due to: GPU…` = "GPU write staging blit" | 4 | `agx_pipe.c` 1282 | GPU 전용(UNMAPPABLE) 자원의 Map WRITE·UpdateSubresource의 Unmap | 스테이징을 읽는 배치 제출 | asahi 원래 동작 | 그대로 |

사유가 아닌 줄(같은 P2 표): `BO cache hit`(`agx_win32_asahi_bo.c` 460), `Begin drain: retire subm…`·`Begin keep: in flight`(`agx_win32_gpuva_batch.c` 582·585, 배치 시작 때의 기록), `Input assembly counters`(`agx_win32_query_ia.h` 111, 파이프라인 통계 쿼리가 켜져 있으면 그리기마다), `submit ####x### d… c…`(`native-asahi-batch-lifecycle.py` 588, 렌더 배치 제출 하나에 한 줄: 1280x720 `dnone`(그리기 없이 지우기만 한 배치)가 316줄, 그리기 있는 배치 `done`·`dfew`·`dmany` 등).

**A-2. 실기 표에 없던 것까지 — D3D10/11 호출별 내보내기·기다림 전부.**

| D3D11 호출 | 경로(파일:줄) | 내보냄 / 기다림 | 넣은 이유 | P49 |
|---|---|---|---|---|
| `Dispatch`, `DispatchIndirect` | 위 A-1 첫 줄 | 계산 배치 제출 | 위 | 뺌 |
| 버퍼 `CopyResource`, `CopySubresourceRegion`(D3D11.1 `CopySubresourceRegion1`도 같은 길, 겹치는 자기 복사만 `agx_wddm2_ddi.cpp` 122 `copy_region`의 GPU 임시 복사) | 위 A-1 | 내보냄 + CPU 기다림 둘 | 위 | GPU 복사 / 기다림 없는 memcpy |
| 텍스처 `CopyResource` / `CopySubresourceRegion` | `build-native-asahi-state.py` 5498·5623 `pipe->flush` (복사·블릿 뒤마다) | 활성 배치 모두 제출(기다림 없음) | 근거 주석 없음. 대상이 프레젠트·공유 자원이면 다른 장치가 볼 수 있게 하는 몫일 수 있음 [추정] | **후보, 바꾸지 않음** |
| `CopyStructureCount` | `agx_d3d11_ddi.cpp` 932 `resource_copy_region` | 없음(GPU 복사) | — | 그대로 |
| `Map(WRITE_DISCARD)` | 투영 `Resource.cpp` `ResourceMap`: `AgxD3d10WindowsFlushStatus`(상태만 봄, 내보내지 않음) → asahi `agx_prepare_for_map`(`agx_pipe.c` 929 `agx_shadow`: 쓰이는 중이면 새 저장소로 바꿈) | 없음. 새 저장소를 못 만들 때만(공유·GPU 전용·할당 실패) 939 "Unsynchronized write"로 기다림 | 원래 주석: "DISCARD reaches Asahi's transfer map with its discard flags: it can rename storage still read by the GPU" | 그대로(이미 새 저장소로 바꿈) |
| `Map(WRITE_NO_OVERWRITE)` | 같은 함수: BO 자체를 비동기로 매핑(EXP1090) | 없음 | D3D 규약 | 그대로 |
| `Map(READ / WRITE / READ_WRITE)`(스테이징; `ResourceMap`의 `mapMode`는 동적·스테이징만 받음) | 같은 함수 → `agx_d3d10_windows.cpp` 1112 `flush_retire`: `pipe->flush` + `AgxWin32AsahiContextRetire(INFINITE)`; `DO_NOT_WAIT`면 시간 0으로 시도해 하나라도 남았으면 `WASSTILLDRAWING` | 모두 제출 + **GPU 전체가 끝날 때까지 기다림**(그 자원과 상관없는 일까지). 이어 asahi가 그 자원의 writer를 또 sync(914) | EXP1082/1083(DWM의 `ERROR_BUSY`) 무렵의 retire·프레젠트 회수 | **후보, 바꾸지 않음**(그 자원의 writer만 기다리게 바꿀 수 있으나 프레젠트 회수와 엮여 있어 이번에는 손대지 않음) |
| 런타임의 `ResourceIsStagingBusy`(앱의 `Map(DO_NOT_WAIT)`) | `build-native-asahi-state.py` 5862 → `agx_win32_asahi_scene.c` `AgxWin32AsahiResourceBusy` | 내보내지 않음(원래 주석: "Do not flush a pending batch merely to answer a busy query"), 제출된 배치는 시간 0으로 확인 | 묻기만 하는 함수 | 그대로. 대신 P49의 GPU 복사가 **스테이징 대상**이면 복사 직후 그 writer(계산 배치)를 기다림 없이 내보냄(아래 B) — 안 그러면 Flush 없이 되묻는 앱에게 영원히 바쁨 |
| `UpdateSubresource` | 투영 `Resource.cpp` `ResourceUpdateSubResourceUP` → asahi map `WRITE|DISCARD_RANGE`(EXP1040: 장치 전체 flush/retire 없음) | 전체 범위면 새 저장소, 일부면 6 MiB 이하 그림자 복사(`MAX_SHADOW_BYTES`, `agx_pipe.c` 83), 그보다 크고 쓰이는 중이면 "Unsynchronized write" 기다림 | asahi 원래 동작 | 그대로 |
| `IASetVertexBuffers`(동적 버퍼의 그림자가 BO보다 새것일 때만) | `build-native-asahi-state.py` 6075 `shadow_dirty` 갈래 → `flush_retire` | 전체 기다림(드묾: BO 매핑이 실패했던 동적 버퍼) | EXP1033 | 그대로 |
| `Begin(query)` | asahi `agx_query.c` 345 "Query overwritten" | 아직 그 쿼리를 쓰는 배치가 있으면 기다림 | asahi 원래 동작 | 그대로 |
| `End(EVENT/…fence 방식 쿼리)` | 투영 `Query.cpp` 395 `pipe->flush` | 활성 배치 모두 제출(기다림 없음), 그 뒤 fence 신호 | 이벤트가 "앞선 명령이 모두 끝남"을 fence로 알리려면 그 시점까지 제출돼 있어야 함 | 그대로(GetData 때로 미루는 것은 후보) |
| `GetData(occlusion·timestamp·통계)` | 투영 `Query.cpp` 498 `get_query_result(wait=false)` → `agx_query.c` 459 "Polling query results" | 그 쿼리를 쓰는 배치만 제출(`DO_NOT_FLUSH`여도 — 원래 주석: 기다리는 쪽이 영원히 못 끝나는 것을 막음) | 위 | 그대로 |
| `GetData(EVENT)` | 투영 `Query.cpp` 561 `AgxD3d10WindowsQueryPoll` → 571 `SetError(WASSTILLDRAWING)` | 없음 | DDI 규약 | 그대로 (실기의 `reject-seterror ... line=571 hr=0x887b0001` 260번이 이것) |
| `ClearUnorderedAccessView*`(텍스처) | `agx_d3d11_ddi.cpp` 780 `u_default_clear_texture`, ClearView 893 `texture_map(PIPE_MAP_WRITE)` | 렌더 경로 지우기(배치 하나 더) / 맵 쪽은 쓰이는 중이면 기다림 | asahi에 `clear_texture`가 없음(EXP1330) | 그대로 |
| `Flush` | 투영 `Device.cpp` 612(`build-native-asahi-state.py` 2060) | 모두 제출 | API 규약 | 그대로 |
| `Present`, `RotateResourceIdentities` | `agx_d3d10_windows.cpp` 1545 `AgxD3d10WindowsResourceBlt`의 `flush`, 1385 `AgxD3d10WindowsPresentationRotate`의 `flush_retire` | 모두 제출 / Rotate는 GPU 전체 기다림(프레임당 한 번) | 프레젠트 자원 교체 전 GPU가 놓아야 함 | 그대로(프레임당 한 번, 다음 후보) |

### B. 바꾼 것

| 파일 | 바꾼 것 |
|---|---|
| `mesa/winsys/agx_d3d10_wait_policy.h` (새) | 순수 함수 셋: `agx_d3d10_wait_switch`(환경 변수 "0"/"1" → 레지스트리 → 기본값), `agx_d3d10_dispatch_needs_barrier`, `agx_win32_buffer_copy_choose`(스위치 끔 → 2781 경로; 원본에 GPU writer 없음 그리고 대상을 쓰는 배치 없음 → 기다림 없는 memcpy; 그 밖 → GPU 복사; pipe_box(int32)에 안 들어가면 2781 경로), `agx_win32_buffer_copy_fits_box` |
| `mesa/winsys/agx_d3d10_wait_policy_test.c` (새) | 위 함수의 호스트 시험 |
| `mesa/d3d11/agx_d3d11_ddi.cpp` 1043~1072, 1421 | `Dispatch11`·`DispatchIndirect11`: `AgxD3d10WindowsDispatchBarrier()`가 참일 때만(스위치 끔) `memory_barrier` |
| `mesa/winsys/agx_win32_asahi_scene.c`·`.h` | 새 함수 `AgxWin32AsahiBufferCopyNoWait`: 원본의 writer(`agx_writer_get`이 활성·제출 상태인 배치)와 대상 사용(`agx_any_batch_uses_resource`)을 보고 경로를 고름. memcpy 갈래는 기존 함수의 memcpy·유효 범위 기록과 같고 sync가 없음(BO에 CPU 매핑이 없으면 — 2781에서는 여기서 실패 — GPU 갈래로). GPU 갈래는 `ctx->resource_copy_region`(asahi `agx_blit.c` 676: `agx_batch_reads(src)`, `agx_batch_writes_range(dst)`, `libagx_copy_uint4`+`libagx_copy_uchar`, 계산 배치). 대상이 스테이징(`PIPE_USAGE_STAGING`, 투영 `Resource.cpp` 486의 D3D 스테이징)이면 이어서 `agx_flush_writer("Windows staging buffer copy")`로 계산 배치를 기다림 없이 제출(2781에서는 CPU 복사가 이미 끝나 있었고, 텍스처 복사는 뒤에 `pipe->flush`가 있음). 기존 `AgxWin32AsahiBufferCopy`는 그대로(스위치 끔과 pipe_box 밖에서 씀) |
| `mesa/winsys/agx_d3d10_windows.cpp`·`.h` | 스위치 `AgxD3d10WindowsDispatchBarrier`·`AgxD3d10WindowsGpuBufferCopy`(프로세스마다 한 번 읽음, `measure-d3d11-p49 {Dispatch 켬, 복사 켬, 환경 변수 길이 둘}` 한 줄), `AgxD3d10WindowsBufferCopy`(스위치에 따라 새 함수 / 기존 함수, 경로 횟수 기록 `measure-d3d11-buffer-copy {CPU 동기, CPU 즉시, GPU, 실패, 이번 바이트}` — 처음 8번과 4096번마다). 성능 사유 기록 글자를 24자에서 40자로(D3D12 기록과 같게, 값 10개 → 14개; 기록만, 동작 변화 없음) |
| `mesa/scripts/build-native-asahi-state.py` 5416~5425, 5517~5526 | 투영 `Resource.cpp`의 `ResourceCopy`·`ResourceCopyRegion` 버퍼 갈래가 `AgxWin32AsahiBufferCopy` 대신 `AgxD3d10WindowsBufferCopy`를 부름(검사·`FlushStatus`·오류 처리는 그대로). 투영 해시는 스크립트가 실행 때 다시 계산하므로(`overlays[...]['after']`, 클로저 698줄의 비교도 그 값) 손댈 것 없음 |
| `build-p49.sh`, `agx-build-p49/15-d3d11-probe-p49.ps1` (새) | build-p50.sh 바탕, PACKAGE_BUILD 2784, 실행 이름 `j274p49-<시각>`, 15단계(D3D11 시험 프로그램 ARM64·x64를 결과물 폴더 맨 위에) |
| `nwoas-tests/p49-d3d11-copy/` (새) | 시험 프로그램 `nwd3d11_copy.cpp`와 `build.ps1`(아래 D) |

**왜 Dispatch 뒤 장벽을 빼도 순서가 맞는가 (코드로 확인한 것):**

1. 같은 계산 배치 안의 Dispatch 사이: asahi `agx_launch_internal`(`agx_state.c` 3297)이 매 launch 뒤에 CDM 장벽을 씁니다. 기본은 전체 장벽(`agx_win32_cdm_barrier.h`: 캐시 비우기·무효화 비트 0..19; 가벼운 장벽은 `APPLE_AGX_D3D12_LEAN_CDM_BARRIER`를 켤 때만). D3D11 프로세스에서 그 변수를 켜지 않는 한 2781과 같은 장벽입니다.
2. 계산 → 다른 배치(그리기·복사·다른 계산): D3D11 UAV는 모두 `PIPE_IMAGE_ACCESS_READ_WRITE`(`agx_d3d11_ddi.cpp` 510)·쓰기 가능 SSBO(`apply_uavs`의 `BITFIELD_MASK`)로 묶여, asahi가 쓰기로 기록합니다(`agx_batch_track_image`, `agx_upload_uniforms`). 그 자원을 다른 배치가 읽으면 `agx_batch_reads`가 계산 배치를 먼저 내보내고(`Read from another batch`), KMD 큐는 제출 순서대로 실행하며, rc105(`agx_win32_submit_order.h`, 이 UMD 빌드의 `agx_flush_batch` 1960)가 "쓴 배치가 읽는 배치보다 늦게 제출되는" 경우를 막습니다.
3. 그리기 → 계산: 계산이 읽는 자원을 열린 그리기 배치가 쓰고 있으면 같은 `agx_batch_reads`가 그리기 배치를 먼저 내보냅니다. 그리기가 읽는 자원에 계산이 쓰면 `Write from other batch`로 그리기 배치를 먼저 내보냅니다.
4. CPU: Map·UpdateSubresource는 asahi `agx_prepare_for_map`이 그 자원의 writer를 sync(914)하고, 스테이징 READ는 `flush_retire`가 모두 내보내고 기다립니다. Event 쿼리 End·Flush·Present는 모두 내보냅니다.
5. `incoherent_writes`(장벽이 보는 칸)는 위 쓰기 기록과 같은 곳에서만 켜집니다(`agx_pipe.c` 766, `agx_uniforms.c` 168, `agx_state.c` 4430 스트림 출력, 6128 전역 버퍼). 즉 장벽이 내보내던 배치의 쓰기는 모두 추적되는 쓰기입니다.

D3D12 경로는 같은 근거로 EXP1850부터 장벽 없이 돌았고(`agx_d3d12_windows.cpp` 4948, 2781 실기 GravityMark D3D12 59.9프레임), D3D11 경로는 그 asahi 컨텍스트·추적 코드를 그대로 씁니다. 다만 D3D11 앱이 실제로 이 순서만으로 맞게 그려지는지는 실기에서만 확인됩니다.

**버퍼 복사를 GPU로 넣어도 맞는 이유:** GPU 복사는 원본 읽기·대상 쓰기를 asahi에 기록하므로(위 2·3), 복사 뒤의 그리기·계산은 순서가 맞고, 복사 뒤의 CPU 맵은 대상의 writer(계산 배치)를 sync합니다. 복사 뒤 원본을 DISCARD 맵이나 UpdateSubresource로 덮으면 원본은 "계산 배치가 읽는 중"이라 asahi가 새 저장소로 바꾸거나 그림자 복사·기다림을 합니다(`agx_prepare_for_map` 923~939). CPU가 버퍼 내용을 `buffer_map` 없이 읽는 곳을 찾아봤습니다: `AgxWin32AsahiBufferCurrentMap`/`WriteMap`(NO_OVERWRITE 맵, 동적 그림자 올리기 — CPU 쓰기만), `counter_trace`(진단 스위치에서만, `buffer_map READ` 사용), 간접 인자·인덱스(GPU가 읽음, `draw_indirect`는 `resource_copy_region`). 그림이 틀어질 CPU 읽기는 찾지 못했습니다. 동적 버퍼를 NO_OVERWRITE로 매핑해 GPU 복사가 아직 쓰는 범위를 덮는 것은 D3D 규약 위반이고 2781에서도 같은 위험이었습니다.

### C. 스위치

| 고침 | 환경 변수(그 프로세스) | 레지스트리(`HKLM\SOFTWARE\NWOAS\AgxD3d`, REG_DWORD, 모든 프로세스) | 기본 | 끄면 |
|---|---|---|---|---|
| Dispatch 뒤 장벽 없앰 | `APPLE_AGX_D3D11_DISPATCH_KEEP_BATCH=0|1` | `D3d11DispatchKeepBatch` | 1 | 매 Dispatch 뒤 `memory_barrier`(2781) |
| 버퍼 복사 기다림 없앰 | `APPLE_AGX_D3D11_GPU_BUFFER_COPY=0|1` | `D3d11GpuBufferCopy` | 1 | `AgxWin32AsahiBufferCopy`(2781: 두 sync + memcpy) |

환경 변수는 길이 1의 "0"/"1"만 받고, 그 밖이면 레지스트리, 레지스트리 값이 없으면 기본값입니다. 두 스위치는 첫 Dispatch 또는 첫 버퍼 복사 때 한 번 읽습니다(P45처럼 도중에 규칙이 바뀌지 않게).

### D. 시험

호스트(이 맥의 clang): `clang -std=c11 -Wall -Wextra -Werror drivers/apple-agx/mesa/winsys/agx_d3d10_wait_policy_test.c -o <임시>/t && <임시>/t` → `WPTEST_PASS`. 같은 파일을 `clang++ -std=c++17 -Wall -Wextra -Werror -x c++`로도 → `WPTEST_PASS`(UMD의 C++ 파일이 같은 헤더를 씀). 바꾼 Dispatch·복사 본문은 투영된 asahi와 Windows 콜백 위에서만 컴파일되어(P50 B의 호스트 시험 설명과 같은 사정) 이 맥에서 돌릴 수 있는 시험이 없습니다. 그 부분은 아래 시험 프로그램과 실기가 가릅니다.

시험 프로그램 `nwoas-tests/p49-d3d11-copy/nwd3d11_copy.cpp`(D3D11, 창 없음, 셰이더는 실행 때 `D3DCompile`): 프레임마다 Dispatch 4번(앞 결과를 읽는 사슬), 정렬 안 된 오프셋(대상 12 ← 원본 20, 2000바이트)·홀수 바이트(3001 ← 1001, 7바이트)·16바이트 미만(12바이트) 버퍼 복사, 상수 버퍼·간접 인자 버퍼·인덱스 버퍼로의 복사, 방금 그리기가 읽은 버퍼에 복사한 뒤 다시 그리기, DISCARD + NO_OVERWRITE 맵 → 복사 → 다시 DISCARD → 복사(첫 복사본이 첫 내용을 지켜야 함), UpdateSubresource 전체 → 복사 → 일부 → 복사, 간접 그리기(인스턴스 수를 덧셈 섞기로 셈), 가림 쿼리, 프레임마다 이벤트 쿼리(DONOTFLUSH로 한 번 묻고, 3프레임 뒤에 기다림). `--check-every`(기본 10)마다와 마지막 프레임에 스테이징으로 읽어 CPU 계산과 비교(C는 한 번 더: 스테이징으로 복사한 뒤 Flush 없이 `Map(READ, DO_NOT_WAIT)`를 될 때까지 되묻는 `chain-C-nowait`; 복사가 제출되지 않으면 감시 타이머가 `hung=1`로 끝냄, 되물은 횟수 `NWD3D11 readback nowait_polls=`), `NWD3D11 check ... ok=`, 프레임 시간 `mean/p50/p95/max`, `NWD3D11 summary ... result=PASS|FAIL`. `--only copy,discard,draw,indirect,query`로 나눠 돌릴 수 있음(사슬은 늘 돎). `build.ps1`이 VM의 MSVC(`C:\VS2022Community`, `/W4 /WX /MT`)로 ARM64·x64를 빌드합니다.

### 빌드 기록

`build-p49.sh`를 처음부터 한 번(실행 이름 `j274p49-11270550`, 2026-11-27 05:50~05:58): 15단계 모두 rc=0, prlctl 재시도 없음. DriverVer 30.0.2784.0, KMD 빌드 경고 46 · 오류 0(2783과 같음), STAMPINF/INF2CAT/SIGN 0, `Package versions coherent: 30.0.2784.0`. INFVERIF_RC 1627, 내용은 2783과 같은 ERROR(1322) 넷(63줄 셋, 68줄 하나). D3D UMD 셋(ARM64 클로저 링크 `ARM64_BUILD_LINK_PASS`, x64·x86 `/W4 /WX`)은 바뀐 winsys·D3D11 소스로 오류 없이 빌드. ICD 단계(바꾸지 않음, 새 winsys 함수가 같이 링크됨): 생성기 `screen=78 context=148`, `COMPILE_PASS 25 warnings=63`, `LINK_PASS`, `PE AA64 machine (ARM64)`, `EXPORTS_DRV 19/19`(2783과 같음). 15단계: `nwd3d11_copy-arm64.exe`(AA64)·`-x64.exe`(8664)를 `/W4 /WX`로 빌드. UMD 세 개 안에 `measure-d3d11-p49`, `measure-d3d11-buffer-copy`, `Windows staging buffer copy`, `APPLE_AGX_D3D11_DISPATCH_KEEP_BATCH`, `APPLE_AGX_D3D11_GPU_BUFFER_COPY`(ASCII)와 `D3d11DispatchKeepBatch`, `D3d11GpuBufferCopy`(UTF-16)가 모두 들어 있음을 확인. 빌드에 쓰인 공유 폴더 사본(`vm-share/media/nwoas/gpu-driver`)의 바뀐 소스 파일이 저장소와 바이트까지 같음을 `cmp`로 확인. 결과물 `vm-share/media/nwoas/out/j274-full-20261127-0550-p49`(맨 위에 `nwd3d11_copy-arm64.exe`, `nwd3d11_copy-x64.exe`, `nwgl_probe.exe`), 단계 기록 `build-logs/p49-20261127-0550-p49-step*.log`, 전체 출력 `build-logs/p49-full-run.txt`.

- 앞선 시도 둘도 15단계 모두 rc=0이었습니다. `j274p49-11270528`(결과물 `out/j274-full-20261127-0528-p49`, 기록 `build-logs/p49-full-run-attempt1.txt`) 뒤에 고친 것: 기다림 없는 memcpy 갈래에서 BO에 CPU 매핑이 없으면 실패 대신 GPU 복사로. `j274p49-11270537`(`out/j274-full-20261127-0537-p49`, `p49-full-run-attempt2.txt`, 그 VM 실행 `p49-probe-vm-run-attempt2.txt`·`-only-attempt2.txt`) 뒤에 고친 것: 스테이징 대상 GPU 복사의 즉시 제출(B 표, 검토에서 `ResourceIsStagingBusy`가 활성 배치를 내보내지 않는 것을 확인)과 시험 프로그램의 `chain-C-nowait`. 두 결과물 폴더는 기록으로 남겼고 실기에는 쓰지 않습니다.

| 파일 | 바이트 | sha256 |
|---|---|---|
| AppleAgxRenderAdmission.sys | 654096 | `ce1717504e5015dbd2bdea1561f651a3c2400de6e71b1738e42b1641aea5d4eb` |
| AppleAgxRenderAdmissionUmd.dll (ARM64X 전달) | 14848 | `4a1b31fc243fb403fbe986b89c324ea3dd07cc0674b911b5712906344ce083fc` |
| AppleAgxRenderAdmissionUmdArm64.dll | 13528064 | `6256ddd6490607cfdc443dcee317c52b938f607e1dcbcb1edd76b65b1aaf7bfe` |
| AppleAgxRenderAdmissionUmdX64.dll | 14098432 | `5a77857fff74b14ff80fbc50238012f32884b2336c32151f3653ebd48b04b731` |
| AppleAgxRenderAdmissionUmd32.dll (x86) | 13743616 | `9113297b0dc6040d4655578d46799f73a6c81898f58a0a9ea978b4c93d772e46` |
| AppleAgxOpenGL64.dll (ARM64 ICD) | 18392576 | `39c7f801b46256699b45f5f3f349ce967b4db08d812950a4408d043fd9717da9` |
| AppleAgxRenderAdmission.arm64xwow.inf | 5824 | `152589c2fa111fee8ef75bb57d6d29dd594df7b6ba768d176232d03672fe5e95` |
| appleagxrenderadmission.cat | 5101 | `0d0c715d87abe693ab71e212da3a7ff49fdff62227ad5a21807927b1944e069d` |
| nwd3d11_copy-arm64.exe (결과물 폴더 맨 위, 패키지 밖) | 165376 | `cdcaba6330249d6ad4f155a09e8fc4f079d30d873cb773e86289f3636e04468d` |
| nwd3d11_copy-x64.exe (같음) | 179712 | `82313977cf793bffc1e67f9b0c692ac8974c2dd811c99150c5d726c45b74f358` |
| nwgl_probe.exe (P50 시험 프로그램, 소스 그대로 다시 빌드) | 254464 | `5d691e834d63af2cf5fa680e1270514890461b1e1faf63713f8d3570a126b827` |

KMD 소스는 바뀌지 않았습니다(`P49-driver.diff`에 `render-admission/`이 없음). `.sys`와 ICD는 다시 빌드되어 바이트가 다릅니다. 패키지는 2783과 같은 8개 파일입니다.

### 시험 프로그램(VM에서 돈 것만 확인)

결과물 폴더의 두 exe를 VM의 로그인 사용자 세션에서 `--frames 300 --timeout 300`으로, WARP(`--warp`)와 VM의 D3D11 장치(Parallels Display Adapter)에서 돌렸습니다. 우리 드라이버가 아니므로 시험 프로그램의 기대값(CPU 계산)이 맞는지만 본 것입니다(전문 `build-logs/p49-probe-vm-run.txt`; 기능별 `p49-probe-vm-run-only.txt`; 되풀이 `p49-probe-vm-warp-repeat.txt`·`p49-probe-vm-indirect-repeat.txt`; 개발 중 `p49-probe-vm-dev-build1~4.txt`).

| 실행 | 장치 | 결과 | 평균 / p95 (ms, 확인 안 한 프레임 270장) | DO_NOT_WAIT 되물음 |
|---|---|---|---|---|
| arm64 --warp | Microsoft Basic Render Driver | `checks=390 failed=0 result=PASS` | 0.183 / 0.299 | 150 |
| arm64 | Parallels Display Adapter (WDDM) | `checks=390 failed=0 result=PASS` | 0.911 / 1.737 | 0 |
| x64 --warp | Microsoft Basic Render Driver | `checks=390 failed=0 result=PASS` | 0.177 / 0.320 | 196 |
| x64 | Parallels Display Adapter (WDDM) | `checks=390 failed=0 result=PASS` | 0.885 / 1.707 | 0 |
| arm64 --warp 전체, 다섯 번 더 | WARP | 다섯 번 모두 `checks=390 failed=0 result=PASS` | — | — |
| arm64 --warp --only copy / discard,query / draw (60프레임) | WARP | 각각 `failed=0 result=PASS`(검사 36 / 36 / 42) | — | — |

- **WARP의 `--only indirect`만 가끔 틀립니다**: 300프레임 실행 아홉 번 중 둘에서 검사 하나가 `indirect-instances ok=0 ... got=<앞 프레임의 인스턴스 수> want=<이번 값>`이었습니다(60프레임 한 번 중 한 번도). 같은 프레임의 `copy-args`(인자 버퍼를 나중에 읽은 값)는 맞았으므로, 간접 그리기가 바로 앞의 `CopySubresourceRegion`이 쓰기 전의 인자를 읽은 것입니다. D3D11은 이 순서를 보장하므로 WARP 쪽 순서 문제로 봅니다 [VM에서만 본 것, 원인 확인 안 함]. Parallels에서는 같은 모드(300프레임 한 번)가 PASS였고, 전체 모드(그 사이에 그리기 묶음이 끼어 있음)는 WARP에서도 일곱 번 모두 PASS였습니다. 우리 드라이버에서는 이 검사의 실패도 실패로 봅니다(`P49-HW-REQUEST.md`).
- 개발 중 첫 빌드 둘은 시험 프로그램 쪽 `/W4 /WX` 경고(이름 가림 C4456, 도달 못 하는 `return` C4702)로 실패했고 고친 뒤 통과했습니다.

### 아직 모르는 것 (실기에서 가를 것, `P49-HW-REQUEST.md`)

- 우리 드라이버에서 `nwd3d11_copy`가 PASS인지(장벽 없는 Dispatch 사슬, GPU 버퍼 복사, 복사 뒤 DISCARD·UpdateSubresource, 그리기가 읽은 버퍼로의 복사, Flush 없는 스테이징 되묻기).
- GravityMark D3D11이 같은 그림으로 그려지는지, 점수·초당 프레임과 프레임당 제출 수가 얼마가 되는지. 스위치를 하나씩 끈 실행으로 두 고침의 몫을 가릅니다.
- 남는 제출·기다림 중 무엇이 큰지(40자 사유 기록). 후보는 A-2 표의 "후보" 줄: 스테이징 Map의 GPU 전체 기다림(`flush_retire`), 텍스처 복사 뒤 `pipe->flush`, 이벤트 쿼리 End의 `pipe->flush`, 프레젠트 자원 교체의 전체 기다림.
- 바탕화면(DWM)·Edge가 2783처럼 그려지는지(같은 UMD를 씀).

## P51 (NWOAS-J274, 2026-11-27) — OpenGL ICD: 층 여러 개 프레임버퍼 그리기를 층마다 되풀이, 색 버퍼 0이 빈 그리기, 살아 있는 버퍼 4096개 넘은 뒤의 제출 (판 2785)

결론: **층 여러 개 프레임버퍼에 그리기(`gl_Layer`)를 ICD에서 층마다 한 번씩 되풀이하게 했습니다(길 가). 층을 쓰는 셰이더는 그 층의 프리미티브만 남기는 변형으로, `gl_Layer`를 읽는 조각 셰이더는 상수를 읽는 변형으로 바꿔 끼우고, 프레임버퍼는 그 층 하나만 붙인 것으로 줍니다. KMD·G4 빌더는 바꾸지 않았습니다.** 그 밖의 거절 줄 중 둘은 코드로 원인을 확정해 고쳤습니다: B15·B18의 `reject-batch 6 0x10`은 "색 버퍼 0이 비어 있고 뒤의 색 버퍼가 붙은" 그리기를 winsys가 버린 것이고(GL에서는 맞는 그리기), `buffers`의 `reject-batch 3 0x494 0x146 0x100`은 살아 있는 칸이 4096개를 넘으면 UMD가 이후 모든 제출을 거절한 것입니다(칸 표 높이를 KMD의 질의 한도와 비교). **Blender 4.5 EEVEE의 그림자는 OpenGL에서 `gl_Layer`를 쓰지 않는다는 것을 공식 소스로 확인했습니다. B16 추적의 `reject-wgl-resource ... 00000d07 00000400`은 값으로 풀면 "R32UI 2D 배열, 너비 1024"의 텍스처 할당 실패이고, 이것은 EEVEE 그림자 아틀라스(기본 512 MiB)의 매개변수와 맞습니다 [추정: 매개변수 일치; 층 수는 잘린 값이라 확인 못 함].** 그래서 B16의 "태양 그림자·직사광 없음"은 층 그리기가 아니라 이 할당 실패일 가능성이 높습니다 [가설; 할당이 왜 거절됐는지는 잘린 추적 값 때문에 확정하지 못함 — `P51-HW-REQUEST.md` 5장]. [빌드만, 실기 전]

### A. 층에 한 번에 그리기 — 길 가(ICD에서 층마다 되풀이)를 고른 까닭

| 근거 | 내용 |
|---|---|
| 길 나(KMD·빌더)는 펌웨어 칸 위치가 확정되지 않음 | KMD 장면 저장소가 층 1개로만 만들어짐(`render-admission/src/gpuva_g3_windows.c` 2930 `q.Layers!=1u`, 2969 `render.Layers=1`), 빌더가 층 1을 강제(`shared/src/apple_agx_g4_builder.c` 33·181·285). `shared/include/apple_agx_g4_submit.h` 333~340은 타일맵·TPC 크기에 층을 곱하고 `raw[5]`에 층 여러 개 표시(0x100)를 넣지만, 그 결과가 들어갈 펌웨어 렌더 명령의 층 칸(템플릿 객체 18·19 안의 위치)은 이 저장소 어디에도 적혀 있지 않습니다. 과제 지시대로 추측으로 넣지 않았습니다 |
| 길 가는 KMD를 건드리지 않음 | 층 1개 렌더 N개가 되므로 KMD·빌더·D3D 경로가 그대로입니다. P50의 층마다 지우기와 같은 생각이고, D3D 소유자가 지우기에 이미 쓰는 방식입니다 |
| Asahi의 층 처리 | 고정 Mesa `src/asahi/lib/agx_nir_lower_uvs.c` 82~129: 층·뷰포트는 정점 단계의 `layer_viewport` 시스템 값으로 하드웨어에 넘어가고, 타일 버퍼·끝 프로그램은 `tib.layered`일 때만 층 좌표를 씁니다(`agx_bg_eot.c` 75~94·166~173, `agx_tilebuffer.c` 45~49). 층 1개 렌더에서 하드웨어가 0이 아닌 층 값을 어떻게 다루는지는 공개 코드에 없어서, 변형은 층 값으로 0을 씁니다(아래) |

구현(ICD만, `windows/icd/`):

| 파일:줄 | 하는 일 |
|---|---|
| `agx_wgl_draw_hook.c` 570~628 (`hook_context_create`) | 컨텍스트의 `create/bind/delete_{vs,tes,gs,fs}_state`를 감쌈(`APPLE_AGX_ICD_LAYERED=0`이면 감싸지 않음 = 2784). 드라이버 함수는 정적 표에도 둠(303~307: `hook_destroy`가 칸을 지운 뒤 드라이버가 u_blitter 셰이더를 지울 때) |
| 같은 파일 309~321 `AgxWglLayerShaders` | 층을 쓰는 셰이더의 표는 **화면에 하나**: Asahi 화면은 Gallium 기본값 `pipe_caps.shareable_shaders = true`를 그대로 둠(`gallium/auxiliary/util/u_screen.c` 108, `agx_pipe.c`는 2438에서 `u_init_pipe_screen_caps`를 부르고 이 캡을 바꾸지 않음), 그래서 st는 한 컨텍스트에서 만든 셰이더를 다른 컨텍스트에서 묶고 지움(`st_program.c` 241·1434, `st_context.c` 659~684 `shader_has_one_variant`; Blender는 작업 컨텍스트에서 컴파일하고 메인에서 그림). 표는 ICD의 드라이버 한 잠금(P48 `agx_wgl_serialize.c`) 아래에서만 바뀜 — `APPLE_AGX_ICD_SERIALIZE=0`으로 잠금을 끄면 이 표도 보호받지 못함. 어느 컨텍스트에서 지워도(`layer_delete` 409~427, 컨텍스트를 없애는 중의 지우기 포함) 항목과 변형이 함께 사라짐 |
| 같은 파일 357~397 `layer_create` | 셰이더를 드라이버에 넘기기 전에 층 사용을 봄(`agx_wgl_layer_usage`). 층을 쓰는 정점·테셀레이션 평가·지오메트리 셰이더와 층을 읽는 조각 셰이더만 NIR 사본과 stream output을 드라이버 CSO 주소를 열쇠로 위 표에 둠. TGSI(u_blitter, st 내부)는 Asahi가 스스로 하는 것과 같은 `tgsi_to_nir(tokens, screen, false)`로 바꿔서 넘김. 그리기 안에서 드라이버가 만드는 셰이더(통과 지오메트리 셰이더, `agx_state.c` `agx_get_passthrough_gs`)는 드라이버가 `agx_delete_uncompiled_shader`로 직접 지우므로 표에 넣지 않음(`draw_depth`) — 지워진 주소가 표에 남지 않게 |
| 같은 파일 442~498 `hook_layered_draw` | 프레임버퍼 층 수가 2 이상이면: 마지막 래스터 앞 단계(GS > TES > VS 중 묶인 것)가 층을 쓰면 층 수만큼, 안 쓰면 한 번(GL 4.6 9.8: 층을 쓰지 않으면 층 0). 층마다 그 층 하나만 붙인 프레임버퍼(P50 `fb_slice`), 층을 쓰는 단계의 변형, 층을 읽는 조각 셰이더의 변형을 드라이버에 직접 묶고 같은 그리기(병합·primconvert 포함, `hook_draw_vbo_body`). 끝나면 원래 셰이더와 프레임버퍼로 되돌리고, 그리는 동안 드라이버가 감싼 표로 바꾼 프레임버퍼(u_blitter)가 있어도 `h->fb`를 원래 것으로(P50 `hook_clear`와 같음). 처음 16번 `measure-wgl-layered-draw` |
| 같은 파일 259~275 `note_layered_draw` | 되풀이하지 못한 그리기(2784처럼 층 렌더로 감)만 `reject-wgl-layered-draw`에 일곱째 값으로 까닭: 0 스위치 꺼짐, 1 변환 피드백 묶임(되풀이하면 층 수만큼 잡힘), 2 층 2048개 초과, 3·4 셰이더를 바꾸지 못함 |
| 같은 파일 332~355 `layer_variant` | (셰이더, 층)마다 변형을 처음 쓸 때 한 번 만들고 셰이더가 지워질 때 함께 지움 |
| `agx_wgl_layered_nir.c` 62~139 `rewrite_writer` | 변수 단계 NIR(Asahi가 입출력을 스스로 낮추므로 `agx_state.c` `agx_shader_initialize`, 변수로 들어옴): `gl_Layer` 저장마다 그 값을 지역 변수에 두고 출력에는 0을 저장. 정점·테셀레이션 평가 셰이더는 끝에서, 지오메트리 셰이더는 `EmitVertex`마다 그 값이 이번 층이 아니면 위치를 클립 공간 밖 한 점(4,4,0,1)으로 — 그 층이 아닌 프리미티브는 넓이 0이고 화면 밖. 창 공간 위치 셰이더(`window_space_position`)는 (-1e6,-1e6,0,1). 자기 `gl_Layer`를 다시 읽는 셰이더는 바꾸지 않음(→ 까닭 3) |
| 같은 파일 141~171 `rewrite_reader`, 23~48 `agx_wgl_layer_usage` | 조각 셰이더의 `gl_Layer` 읽기(입력 변수, 시스템 값 변수, `load_layer_id`)를 상수로. 층 사용은 변수와 함께 수집된 정보(`outputs_written`·`inputs_read`·`system_values_read`)로도 봄: 변수 없이 정보에만 있으면 변형이 거절되어 까닭 3·4로 기록됨(층 0에만 그려지고 말없이 지나가지 않게). TGSI를 바꾼 NIR도 층 출력을 int 변수로 만듦(`tgsi_to_nir.c` 423~424, 2200~2202) |
| `agx_wgl_icd.cpp` 365~370·408~412 | 스위치 `APPLE_AGX_ICD_LAYERED`, `APPLE_AGX_ICD_SPARSE_COLOR`, 시작 때 `measure-wgl-p51` |
| `build-icd-arm64.ps1` 60 | 새 파일 `agx_wgl_layered_nir.c` |

**이 변형 코드는 VM에서 컴파일만 됐고 실행된 적이 없습니다**(VM의 OpenGL은 Parallels 것이라 우리 ICD가 돌지 않음). 실기에서 `layered`·`shadowatlas`(empty-layered)가 처음 실행합니다.

알려진 한계: 한 프리미티브의 정점들이 서로 다른 층을 쓰면(GL은 기준 정점의 층) 그 층이 아닌 정점만 옮겨지므로 그 프리미티브는 틀린 모양이 됩니다(헤더 주석). 변환 피드백이 묶인 층 그리기, 기본 도형 수 질의(`GL_PRIMITIVES_GENERATED`는 층 수만큼 셈)는 맞추지 않았습니다. 비용: 층을 쓰는 그리기 하나가 층 수만큼의 그리기와 프레임버퍼 교체가 됩니다. 프레임버퍼 교체는 제출하지 않습니다: `agx_set_framebuffer_state`는 `ctx->batch = NULL`과 `agx_dirty_all`만 하고(투영 Asahi `agx_state.c` 1115~1136), 다음 그리기의 `agx_get_batch_for_framebuffer`가 같은 키의 활성 배치를 다시 씁니다(`agx_batch.c` 334~349). 그래서 층마다 배치 하나가 열린 채로 그리기가 쌓이고, 활성 배치가 `AGX_MAX_BATCHES`(128, `agx_state.h` 561)를 넘을 때만 가장 오래된 것을 내보냅니다("Too many batches", `agx_batch.c` 385~407). 새 배치마다 Windows 쪽 `AgxWin32AsahiBatchBegin`이 한 번(`agx_batch.c` 185). 대신 층을 바꿀 때마다 상태 전체를 다시 냅니다(`agx_dirty_all`). [줄 번호는 P50 빌드의 투영 소스 `C:\agx\AD04-fullcompiler-001\asahi-native-arm64wgl-j274p50-11270444\src\gallium\drivers\asahi`; 실기 비용은 미측정] 층 프레임버퍼를 쓰지 않는 그리기에는 층 수 계산 한 번만 더해집니다.

#### Blender 4.5 EEVEE의 그림자 (공식 소스, VM에서 `curl`로 `projects.blender.org/blender/blender`의 `blender-v4.5-release` 가지 원문을 받아 읽음(2026-11-27), 읽은 뒤 사본은 지움)

| 파일:줄 | 내용 |
|---|---|
| `source/blender/draw/engines/eevee/eevee_shadow.cc` 24, 569~584 | `shadow_technique = ATOMIC_RASTER`. Metal 타일 GPU용 `TILE_COPY`는 `#if 0`으로 꺼져 있음 → OpenGL은 항상 ATOMIC_RASTER |
| 같은 파일 1293~1300 | ATOMIC_RASTER는 첨부 없는 프레임버퍼 `render_fb_.ensure(fb_size)`, `fb_size = SHADOW_TILEMAP_RES(32) * shadow_page_size_(256)` = 8192 |
| 같은 파일 660~670, 1373 | 뷰포트 16개: i번째는 `min(1<<i, 32)` 페이지 크기, `GPU_framebuffer_multi_viewports_set` |
| `shaders/infos/eevee_material_info.hh` 270~289 | `eevee_surf_shadow`: `BUILTINS(VIEWPORT_INDEX)`; `_atomic`: `IMAGE(..., GPU_R32UI, read_write, uimage2DArrayAtomic, shadow_atlas_img)`. `LAYER`는 `_tbdr`(Metal)에만 |
| `shaders/eevee_surf_lib.glsl` 133~144 | ATOMIC_RASTER면 뷰 번호는 flat 변수로, `gpu_ViewportIndex = lod`만 씀 |
| `shaders/eevee_surf_shadow_frag.glsl` 79~103 | 페이지를 찾아 `imageAtomicMin(shadow_atlas_img, out_texel, u_depth)`. 페이지가 없으면 층을 -1(범위 밖)로 |
| `eevee_shadow.cc` 613~630 | 아틀라스 `ensure_2d_array(R32UI, page*4, ceil(pages/16))`, 실패하면 1x1x1로 바꾸고 "Could not allocate shadow atlas" |
| `source/blender/gpu/opengl/gl_framebuffer.cc` 216~218 | 첨부 없는 프레임버퍼는 `GL_FRAMEBUFFER_DEFAULT_WIDTH/HEIGHT`만(층 수 설정 없음) |
| `gl_shader.cc` 742~757, 1060~1063, 1090 | `GL_ARB_shader_viewport_layer_array`가 있으면 정점 셰이더에서 `gl_Layer`/`gl_ViewportIndex`를 직접, 없으면 지오메트리 셰이더로 |

그래서 EEVEE 그림자 경로는 층 렌더가 아니라 "큰 첨부 없는 프레임버퍼 + 뷰포트 번호 + 이미지 원자 연산 + 범위 밖 층 쓰기"이고, 시험 `shadowatlas`가 이것을 그대로 재현합니다(D).

### B. 거절 줄마다 원인

| 줄 | 값 풀이 | 원인 | 이번 판 |
|---|---|---|---|
| `reject-batch hr=0x80004005 00000006 00000010`(B15 8줄, B18 8줄) | 종류 6 = 그리기를 버림(`mesa/winsys/agx_win32_gpuva_batch.c` 697~721 `AgxWin32AsahiBatchDrawRefused`, 이번 작업 트리 줄), 까닭 0x10 = "색 버퍼 수가 0이 아닌데 색 버퍼 0이 비어 있음" | **확정(코드)**: GL은 `glDrawBuffers({GL_NONE, GL_COLOR_ATTACHMENT1, ...})`나 1번 이후에만 붙은 FBO를 허용하는데, winsys가 그 그리기를 버리고(`AgxWin32AsahiBatchDrawAllowed`) 제출도 거절했음(`AgxWin32AsahiBatchFinish`의 `!batch->key.cbufs[0].texture`). 까닭은 KMD가 첨부 0의 색 클래스를 `cbufs[0]` 형식으로 받기 때문(`gpuva_color_class(cbufs[0].format)`). 첨부 목록(`append_attachments`)은 이미 빈 칸을 건너뛰어 첫 번째 붙은 색 버퍼가 첨부 0이므로, 클래스만 그것으로 주면 KMD 검사(`apple_agx_g4_builder.c` 172~183: 첨부 0 크기 ≥ 너비×높이×바이트×표본)와 맞음 | 백엔드 칸 `GlSparseColor`(ICD만 1, `APPLE_AGX_ICD_SPARSE_COLOR=0`이면 0): `agx_win32_gpuva_batch.c` 636~648 `first_color`·`sparse_color`, 671~681(`AgxWin32AsahiBatchDrawAllowed` 663~688 안) 그리기 허용, 1009 제출 조건, 914~929 `gpuva_render_color_class`(첫 번째 붙은 색 버퍼의 클래스, 없으면 NONE = 깊이만/아무것도 없는 렌더와 같은 길). 시험 `drawbuf0none` |
| `reject-batch hr=0x80004005 00000003 00000494 00000146 00000100`(`buffers`, 2만 개 뒤 2줄) | 종류 3 = 제출 실패, 0x494 = `agx_win32_gpuva_batch.c` 1172(2783 줄: `AgxWin32GpuvaSubmit`), 0x146 = `agx_win32_gpuva.c` 326 `!submitted`, 0x100 = `Ops.Submit`이 0을 돌려줌 | **확정(코드)**: UMD `submit`(`umd_gpuva_windows.c` 2751~)이 부르는 `native_held_ready`가 칸 표의 높이(`ScreenBufferHighWater`)가 `APPLE_AGX_G3_NATIVE_QUERY_BATCH_MAX`(4096)보다 크면 곧바로 0. P50이 ICD 칸 표를 2^18로 넓혔으므로 살아 있는 버퍼가 4096개를 한 번 넘으면(높이는 내려가지 않음) 그 뒤 모든 제출이 거절됨. KMD의 실제 한도는 질의 개수(`gpuva_g3_windows.c` 1997 `batch.Count > MAX`)이고 질의는 붙들린 칸 하나에 하나 | `umd_gpuva_windows.c` 2531~2568: 높이가 아니라 질의 수로 판정, 질의 배열은 min(높이, 4096)칸. D3D 장치는 칸 표가 4096칸 고정(`ScreenBufferReserved` 0)이라 앞의 검사가 걸린 적이 없고 배열 크기도 같음. 시험 `buffers`(after 줄) |
| `reject-wgl-layered-draw ... 00000006 ...` → `reject-private-escape ... 00000006 00000001` → `reject-batch 3 0x3f5` | 층 6개 렌더를 KMD가 거절(P50 A) | 확정(P50) | A의 되풀이. 시험 `layered` |
| `reject-wgl-resource hr=0x8007000e 00000d07 00000400 …`(B16 1줄) | 첫 값 = 대상 \| 형식<<8: 대상 7 = `PIPE_TEXTURE_2D_ARRAY`, 형식 13 = `PIPE_FORMAT_R32_UINT`(빌드의 `u_format_gen.h` 열거 순서: NONE 0, R64_UINT 1 … R64G64B64A64_FLOAT 12, R32_UINT 13), 너비 0x400 = 1024 | 값 풀이는 확정(`p_defines.h` 열거: PIPE_BUFFER 0 … PIPE_TEXTURE_1D_ARRAY 6, PIPE_TEXTURE_2D_ARRAY 7). 그것이 EEVEE 그림자 아틀라스라는 것은 **추정(매개변수 일치)**: R32UI 2D 배열, 너비 = `shadow_page_size_`(`eevee_shadow.hh` 334 `= SHADOW_PAGE_RES` = 256, `eevee_defines.hh` 104) × `SHADOW_PAGE_PER_ROW` 4. 기본 풀 512 MB면 128층 = 512 MiB(층 수는 잘린 넷째 값) | 원인(왜 거절)은 미확정. 시험 `shadowatlas`의 `alloc`(32·64·128층 따로)과 `alloc-pressure`(64 MiB 텍스처 32개 = 2 GiB를 붙든 뒤 512 MiB)가 크기 한도인지 메모리 부족인지 가르고, 원문 값(아래 두 줄)이 이유를 줍니다 |
| `reject-screen-create hr=0x80004005 00000fc5 00000001`, `… 00000fef 00000001`(B16) | `umd_win32_screen.c` 1387~1406: 첫 값 = 살아 있던 칸(4037, 4079), 둘째 = 클래스 1(일반). 잘린 값: 바이트, `LastScreenError`, 장치 상태, 플래그 | 위 아틀라스 할당의 두 번 시도(처음 + `agx_win32_asahi_bo.c` 483 캐시 비운 뒤 재시도)로 보임 [추정: 바로 뒤 `reject-batch 5 5`·`reject-wgl-resource`와 한 묶음] | 다섯째 값(`LastScreenError`) 원문 요청 |
| `reject-batch hr=0x80004005 00000005 00000005 …`(B16) | 종류 5 = BO 만들기 실패(`agx_win32_asahi_bo.c` 488~493), 둘째 값 5 = `AgxWin32NativeDeviceCallback`(`agx_win32_native_device.h` 17~24: 화면 버퍼 만들기 콜백이 거절) | 위와 같은 할당 | 같음 |
| `reject-private-escape hr=0xd000009a 00000001 d000009a …`(B18, 16줄) + `reject-batch 3 0x3f5`(16줄) | 0xd000009a = `STATUS_INSUFFICIENT_RESOURCES`, 작업 1 = 장면 확보(ACQUIRE). KMD `gpuva_g3_windows.c` 2988~3045: 장면 표(9), 장면 객체(10), 장면 저장소 준비(11), 범위 매핑(12·13) 중 하나가 모자람(각 자리에서 이 상태를 돌려줌, 압박 시 캐시 장면 내보내기 후 재시도) | 미확정: 잘린 값(너비·높이·타일·층·표본)이 어떤 크기의 렌더였는지 알려 줌. Blender 5.0.1만의 렌더 모양일 수 있음 | 가르는 시험: `shadowatlas`의 첨부 없는 프레임버퍼 1024·8192·16384(EEVEE 그림자 렌더 = 8192). 원문 요청 |

### C. 시험 프로그램 `nwoas-tests/p51-gl-probe/` (P50 것을 복사해 늘림, P50 폴더는 그대로)

| 시험 | 바뀐 것 |
|---|---|
| `layered` | 층 그리기를 판정: vs-layer(큐브 6면, `gl_Layer = gl_InstanceID`, 층마다 다른 색), gs-layer(지오메트리 셰이더), fs-layer(조각 셰이더가 `gl_Layer`로 색), no-layer(보통 그리기 → 층 0만), array-layer(2D 배열 4층), viewport(`gl_ViewportIndex`, 층 없음), scissor-clear(층 큐브에 가위 영역 `glClear`: Asahi가 `clear_scissored`를 알리지 않으므로(`agx_pipe.c` 1333) st가 TGSI 층 정점 셰이더의 인스턴스 사각형으로 그림 = P50이 남긴 "Mesa 자신의 가위 층 지우기", 가위 안은 초록, 밖은 빨강), shared-context(vs-layer 프로그램을 공유하는 둘째 컨텍스트에서 링크하고 먼저 그린 뒤 메인 컨텍스트에서 그림 — 공유 셰이더 표를 봄). 면마다 기대 색과 비교 |
| `shadowatlas` (새) | A의 EEVEE 방식 그대로: 첨부 없는 프레임버퍼 1024·8192·16384(16384는 판정 안 함), 16개 뷰포트(1·2·4…32 페이지), 정점 셰이더 `gl_ViewportIndex`+flat 뷰 번호, 조각 셰이더 `imageAtomicMin`(R32UI 2D 배열 128x128x4), 범위 밖 층(-1, 4) 쓰기 둘. 덮인/안 덮인 모서리 값과 0이 된 텍셀 수 확인. `empty-layered`: 같은 것을 `GL_FRAMEBUFFER_DEFAULT_LAYERS=4` + 정점 셰이더 `gl_Layer` + 조각 셰이더 `gl_Layer`로(되풀이와 조각 셰이더 변형). `alloc`: 1024x1024 R32UI 2D 배열 32·64·128층을 만들고 마지막 층의 끝 텍셀을 쓰고 읽음. `alloc-pressure`(판정 안 함: 64 MiB 텍스처 32개를 붙든 채 128층), `alloc-slots`(판정 안 함: 64 KiB 버퍼 4000개를 붙든 채 128층 — B16의 두 줄이 살아 있는 칸 4037·4079를 적었으므로) |
| `layercopy` (새) | `glBlitFramebuffer`(2D 배열 층→층, 큐브 면→면, `glFramebufferTextureLayer`; 그리고 두 프레임버퍼 모두 `glFramebufferTexture`로 층째 붙인 blit-layered: GL 4.6 18.3.2대로 층 0만 읽고 씀), `glCopyImageSubData`(큐브 6면 통째, 배열 층 1~2 → 0~1), `glGenerateMipmap`(큐브·배열, 밉 3 = 1x1) |
| `drawbuf0none` (새) | B의 첫 줄: 첨부 0·1 둘 다 붙이고 `glDrawBuffers({GL_NONE, ATTACHMENT1})`, 첨부 1만 붙인 것. 삼각형이 첨부 1에만 그려지는지 |
| `buffers` | 그대로(2만 개 뒤 `after` 줄이 이번 고침을 봄) |

새 파일: `build-p51.sh`(build-p49.sh 바탕, PACKAGE_BUILD 2785, 실행 이름 `j274p51-<시각>`, 14단계를 `agx-build/scripts-p51`에서, 15단계(P49 D3D11 시험)는 그대로), `agx-build-p51/14-probe-p51.ps1`(14-probe-p50의 사본, `nwoas-tests/p51-gl-probe`).

### D3D 경로에 주는 영향 (바꾸지 않았다는 근거)

KMD 소스는 바꾸지 않았습니다(`P51-driver.diff`에 `render-admission/src`·`shared/`가 없음).

| 바꾼 공유 코드 | D3D 소유자에서 |
|---|---|
| 백엔드 칸 `GlSparseColor` (`agx_win32_asahi_bo.h`) | D3D 소유자는 0으로 할당되는 구조체(P48·P50 절의 `HEAP_ZERO_MEMORY`)라 0. `AgxWin32AsahiBatchDrawAllowed`는 0이면 새 갈래에 들어가지 않고 2784 식 그대로, `AgxWin32AsahiBatchFinish`의 조건은 `(!cbufs[0].texture && !GlSparseColor)` = 2784의 `!cbufs[0].texture`, `gpuva_render_color_class`는 0이면 2784 식(`nr_cbufs ? class(cbufs[0]) : NONE`) |
| `umd_gpuva_windows.c` `native_held_ready` | D3D 장치의 칸 표는 장치 안 4096칸(`ScreenBufferReserved` 0)이라 높이 ≤ 4096: 앞의 거절 검사는 2784처럼 남아 있으나 걸린 적이 없고, 배열 칸 수 `room` = min(높이, 4096) = 높이(2784와 같은 크기), 새 검사 `Count >= room`은 모든 칸을 다 담은 뒤에만 참이 될 수 있어 걸리지 않음 |
| ICD 파일들(`windows/icd/`) | D3D UMD 빌드에 들어가지 않음 |

### 빌드 기록

`build-p51.sh`를 처음부터 한 번(실행 이름 `j274p51-11270731`, 2026-11-27 07:31~07:40): 15단계 모두 rc=0, prlctl 재시도 없음. DriverVer 30.0.2785.0, KMD 빌드 `warning C` 줄 92 · `error C` 0(2784 `driver-build-20261127-0550-p49.log`와 같은 92·0), STAMPINF/INF2CAT/SIGN 0, `Package versions coherent: 30.0.2785.0`. INFVERIF_RC 1627, `ERROR(1322)` 넷(2784와 같음). D3D UMD(x64·x86, `/W4 /WX`)는 바뀐 `umd_gpuva_windows.c`로 경고 없이 컴파일. ICD 단계: 생성기 `screen=78 context=148`, `COMPILE_PASS 26 warnings=69`(2783·2784: 25개 63; 늘어난 6개는 새 단위 `agx_wgl_layered_nir.c` 하나에서 나온 것 — Mesa 헤더 `nir_builder.h`의 경고 4와 clang-cl의 쓰지 않는 인자 `/Zc:` 2, 개발 중 단독 컴파일로 확인), `LINK_PASS`, `PE AA64 machine (ARM64)`, `EXPORTS_DRV 19/19`, 내보내기 51개(2784와 같은 수). `AppleAgxOpenGL64.dll` 안에 `measure-wgl-p51`, `measure-wgl-layered-draw`, `reject-wgl-layered-draw`, `APPLE_AGX_ICD_LAYERED`, `APPLE_AGX_ICD_SPARSE_COLOR`, `agx_wgl_written_layer`(변형의 지역 변수 이름)가 있음을 `strings`로 확인. 결과물 `vm-share/media/nwoas/out/j274-full-20261127-0731-p51`(맨 위에 `nwgl_probe.exe`, `nwd3d11_copy-arm64/x64.exe`), 단계 기록 `build-logs/p51-20261127-0731-p51-step*.log`, 전체 출력 `build-logs/p51-full-run.txt`.

- 앞선 시도 셋(`j274-full-20261127-0659-p51` 기록 `p51-full-run-attempt1.txt`, `j274-full-20261127-0708-p51` 기록 `p51-full-run-attempt2.txt`, `j274-full-20261127-0717-p51` 기록 `p51-full-run-attempt3.txt`·VM 실행 `p51-probe-vm-run-attempt3.txt`)도 모든 단계 rc=0이었지만 그 뒤 소스를 고쳤으므로 **실기에 쓰지 마십시오**: 시험 프로그램에 `alloc-pressure`·`alloc-slots`·`scissor-clear`·`shared-context`·`blit-layered`를 더했고, ICD에서 되풀이 뒤 `h->fb`를 되돌리기, 층 사용을 수집된 정보로도 보기, 셰이더 표를 컨텍스트마다가 아니라 화면에 하나로(공유 셰이더) 바꿨습니다. 결과물 폴더는 기록으로 남겼습니다.

| 파일 | 바이트 | sha256 |
|---|---|---|
| AppleAgxOpenGL64.dll (ARM64 ICD) | 18402304 | `189db4132dfe6df05cfb8be2dab34256ad1584bd2dea343bbfe318f450742599` |
| AppleAgxRenderAdmission.sys | 654096 | `50535a737f587ab38c466b72c18c7f1b3f8825a47acdb3a6cdf116f000e7cc08` |
| AppleAgxRenderAdmissionUmd.dll (ARM64X 전달) | 14848 | `9c538962799479c9ddd829f7726aaedc69656949e8dd0623ac5af8d7910379a6` |
| AppleAgxRenderAdmissionUmdArm64.dll | 13529088 | `649517f7f054d63851bbbba1fe80fcadae7d7c7655df579042294c0fdf648e10` |
| AppleAgxRenderAdmissionUmdX64.dll | 14099456 | `5ef2f4fee0db419fb3484e47e680584e3a7d45aa4d20d1d5f7486ccbbce1a62a` |
| AppleAgxRenderAdmissionUmd32.dll (x86) | 13744128 | `86578f717ed12eb49183b3342e663981822f1484584de49e8765ec5b4e909239` |
| AppleAgxRenderAdmission.arm64xwow.inf | 5824 | `261d43dfd857034ad62ae9d786a747d16a35a67aad54b79c5f4475fd3550bbcf` |
| appleagxrenderadmission.cat | 5101 | `be4bb92389e857fd8e4b47d19555175b0f63315daddb1707b764ee2bbc81d230` |
| nwgl_probe.exe (P51 시험 프로그램, 결과물 폴더 맨 위, 패키지 밖) | 285184 | `452b9ce5184c1bc511cb2a06343bf0e2578aa9f1922b1f0437cd4bbebf953731` |
| nwd3d11_copy-arm64.exe (P49 시험 프로그램, 소스 그대로 다시 빌드) | 165376 | `e31d15a6b40ce07eef1714429729b23d3d0605c761c9ba3f656ae237e3c41ac6` |
| nwd3d11_copy-x64.exe (같음) | 179712 | `fdb9ef971b040aaea8c7636637b18db4d22ae55d60cbc4568e9a7ebe8000d017` |

패키지는 2784와 같은 8개 파일입니다. KMD 소스는 바뀌지 않았고 `.sys`는 판 번호 때문에 바이트가 다릅니다.

### 시험 프로그램(VM에서 돈 것만 확인)

패키지의 `nwgl_probe.exe`를 VM의 로그인 사용자 세션에서 `--isolate --timeout 240`으로 돌렸습니다(전문 `build-logs/p51-probe-vm-run.txt`). VM의 OpenGL은 Parallels 것(4.3, `GL_ARB_shader_viewport_layer_array` 없음)이고 우리 ICD가 아니므로, 14개 시험이 각자 새 프로세스로 돌고 `exit=`·요약 줄이 나오는지와 시험 프로그램의 기대값이 다른 드라이버에서 맞는지만 본 것입니다. **확장이 없어 건너뛴 경우(vs-layer, fs-layer, array-layer, viewport, shared-context, shadowatlas의 atomic·empty-layered)는 아무것도 증명하지 않습니다.**

```
NWGL buffers after alloc=0x0 draw=0x0 centre=0,255,0,255 ok=1
NWGL layered case=gs-layer layers=6 faces_ok=0/6 faces=255.255.255/0.0.0/0.0.0/0.0.0/0.0.0/0.0.0 status=0x8cd5 gl_error=0x0 ok=0
NWGL layered case=no-layer layers=6 faces_ok=6/6 faces=0.255.0/0.0.0/0.0.0/0.0.0/0.0.0/0.0.0 status=0x8cd5 gl_error=0x0 ok=1
NWGL layered case=scissor-clear layers=6 inside_ok=1/6 outside_ok=1/6 faces=0.255.0|255.0.0/0.0.0|0.0.0/... ok=0
NWGL layered cases=8 skipped=5 failed_checks=3 gl_errors=0 result=FAIL
NWGL layercopy case=blit-layered layers_ok=3/3 layers=0.255.0/0.0.0/0.0.0 gl_error=0x0 ok=1
NWGL shadowatlas case=alloc size=1024x1024x128 bytes=536870912 alloc=0x0 readback=0x0/0x0 ok=1
NWGL layercopy failed_checks=0 gl_errors=0 result=PASS
NWGL drawbuf0none failed_checks=0 gl_errors=0 result=PASS
NWGL summary isolate=1 info=PASS buffers=PASS cubemap=PASS readback=FAIL layered=FAIL recover=PASS blenderinit=PASS shared=PASS xfb=PASS msaa=PASS compute=PASS shadowatlas=FAIL layercopy=PASS drawbuf0none=PASS passed=11 failed=3
```

- `readback` FAIL은 P50 VM 실행과 같은 Parallels의 3D 장 쓰기 빠짐입니다. `layered`의 gs-layer·scissor-clear가 층 0에만 그려진 것도 P50 VM에서 본 "Parallels가 층 프레임버퍼에 층 0만 그림"과 같습니다(gs-layer에서 층 0이 흰색 = 마지막으로 내보낸 층 5의 색). `shadowatlas` FAIL은 확장이 없어 판정 부분을 건너뛴 것이고, 할당 줄(128 MiB·256 MiB·512 MiB, 4000개 버퍼를 붙든 채 512 MiB)은 Parallels에서 모두 `alloc=0x0`이었습니다(`readback=0x0`은 4.5 함수 `glGetTextureSubImage`가 없어 읽지 않은 것). `alloc-pressure`는 확장이 없는 갈래에서는 돌지 않습니다.
- 개발 중 단독 빌드 `C:\agx\p51-gl-probe-dev`·`-dev2`(지움)에서 처음 빌드는 `far`(Windows 헤더의 빈 매크로)를 변수 이름으로 써서 실패했고 이름을 바꿨습니다.

### 아직 모르는 것 (실기에서 가를 것, `P51-HW-REQUEST.md`)

- 층 변형이 실기에서 맞게 도는지(`layered`의 여덟 경우, `shadowatlas` empty-layered). 이 코드는 실행된 적이 없습니다.
- EEVEE 그림자 경로(`shadowatlas` atomic, 8192 첨부 없는 프레임버퍼 + 뷰포트 번호 + 이미지 원자 연산 + 범위 밖 층)가 맞는지. 맞다면 B16의 그림자 문제는 512 MiB 아틀라스 할당(`alloc`, `alloc-pressure`, `alloc-slots`와 B16 원문 값)으로 좁혀집니다.
- B18 `0xd000009a`가 어떤 크기의 렌더였는지(원문 값).
- 층 되풀이의 프레임당 비용(Blender가 층 그리기를 쓰는 경우가 있다면 `measure-wgl-layered-draw`로 보임).

## P53 (NWOAS-J274, 2026-11-27) — Blender 안에서 512 MiB 그림자 아틀라스 할당이 실패하는 원인 가르기 (판 2786, 차례 1)

결론: **이번 차례는 원인을 좁히고 가르는 시험을 넣은 판입니다. 드라이버 소스는 2785와 같습니다(`P53-driver.diff`: 차이 없음, 판 번호만 다름).** 코드로 확정한 것: B19의 512 MiB 아틀라스(1024x1024x128 R32UI 2D 배열)는 개수 한도로 실패한 것이 아닙니다. 코드상 남는 실패 자리는 **umd_* 장치의 `pfnAllocateCb`가 돌려준 `E_OUTOFMEMORY`** 하나입니다(2785 B19 추적의 `measure-memory-refusal` 단계 칸 = 1이 나오면 확정; `pfnAllocateCb` 전의 이른 거절은 `LastScreenError`를 새로 쓰지 않아 다섯째 값만으로는 가를 수 없음, `umd_win32_screen.c` 1036~1120). 그 아래 이유는 KMD 풀 약속(`AdmissionMemoryPoolReserve`)의 거절 넷(P38 승인 한도, Windows 저메모리, 백킹 페이지, 신호 없음)이나 dxgkrnl 자신 중 하나이고, 코드만으로는 고를 수 없습니다. **가장 가능성이 높은 것은 P38 승인 한도(구역 4096 MiB − 여유 256 MiB = 3840 MiB)입니다: Blender가 약 3.3 GiB 넘게 쥐고 있으면 512 MiB가 더 들어가지 못합니다** [가설: 이 기기의 구역·한도는 계산값, Blender가 쥔 양은 미측정]. 가르는 값은 이미 맥미니의 2785 B19 추적에 있는 `measure-memory-*` 줄과, Blender를 끈 직후의 KMD 풀 영수증 `Wom1M2PoolDemand`이며, 이것과 새 시험 `poolramp`을 `P53-HW-REQUEST.md`로 요청했습니다. 고침은 원인이 확정된 뒤에 합니다(추측으로 기본값을 바꾸지 않음). [빌드만, 실기 전]

### A. 거절 줄의 칸 풀이 (코드로 확정)

| 줄 (B19, 2785) | 칸 | 값 | 뜻 | 근거(이번 작업 트리) |
|---|---|---|---|---|
| `reject-screen-create hr=0x80004005 … 00000fee 00000001 20000000 00000000 8007000e 00000000 0000000f` | 1 | 0xfee = 4078 | 그 순간 umd_* 장치에서 살아 있던 칸 수 | `render-admission/umd/src/umd_win32_screen.c` 1393~1398 |
| | 2 | 1 | 클래스 1 = 일반(General) | 같은 곳 1398 |
| | 3·4 | 0x20000000 / 0 | 요청 바이트 = 512 MiB | 1399 |
| | 5 | 0x8007000e | `LastScreenError` = `E_OUTOFMEMORY` | 1400, 값을 넣는 곳 1277 |
| | 6 | 0 | `DrawTerminal`·`ScreenClosing` 모두 아님(장치는 멀쩡함) | 1401~1402 |
| | 7 | 0xf | CPU 읽기·쓰기 + GPU 읽기·쓰기 (`apple_agx_win32_device_info.h` 23~26) | 1403 |
| 둘째 `reject-screen-create … 00000fc4 …` | 1 | 0xfc4 = 4036 | 같은 할당의 두 번째 시도: winsys가 BO 캐시를 비운 뒤 한 번 더(`mesa/winsys/agx_win32_asahi_bo.c` 482~486 `cache_reclaim`), 칸 42개가 줄었는데도 실패 | |
| `reject-batch hr=0x80004005 00000005 00000005 00020000 00001001` | 1 | 5 | 종류 5 = BO 만들기 실패 | `agx_win32_asahi_bo.c` 488~494 |
| | 2 | 5 | 결과 `AgxWin32NativeDeviceCallback`(화면 버퍼 만들기 콜백이 거절, 깨끗한 거절) | `agx_win32_native_device.h` 17~24 |
| | 3 | 0x20000 | 4 KiB 페이지 수 = 512 MiB | 493 |
| | 4 | 0x1001 | 클래스 1 \| (정렬 0x10 페이지 = 64 KiB)<<8 | 494 |
| `reject-wgl-resource hr=0x8007000e 00000d07 00000400 00010400 00000080 0000800a 00000004 00000002 00000fc5 00000000` | 1 | 0xd07 | 대상 7 `PIPE_TEXTURE_2D_ARRAY` \| 형식 13 `PIPE_FORMAT_R32_UINT`<<8 (P51 B) | `windows/icd/agx_wgl_icd.cpp` 187~195 |
| | 2·3 | 0x400 / 0x10400 | 너비 1024 / 높이 1024 \| 깊이 1<<16 | |
| | 4 | 0x80 | 층 128, 밉 0, 표본 0 → **1024x1024x128 R32UI = 512 MiB, EEVEE 기본 그림자 풀과 같은 크기(확정)** | |
| | 5 | 0x800a | 바인드 `SHADER_IMAGE(1<<15) \| SAMPLER_VIEW(1<<3) \| RENDER_TARGET(1<<1)` (고정 Mesa `p_defines.h` 456~471, VM에서 확인) | |
| | 7·8·9 | 2 / 0xfc5 / 0 | 백엔드 상태 = `GpuvaReady`만(고장 아님), 살아 있는 BO 4037, BO 캐시 0개(이미 비움) | |

**4096 근처라는 점은 원인이 아닙니다.** ① ICD의 칸 표는 P50부터 262144칸이고(P50 C), ② 두 번째 시도는 4036칸에서도 실패했으며(첫 시도보다 42칸 적음), ③ `buffers` 시험은 2만 개를 쥔 채 할당·그리기가 되고(P51 실기), ④ Blender는 같은 실행에서 4078칸에 이르기까지 할당을 계속 받았습니다. 4096개 한도라면 4036·4078에서는 받아야 합니다. KMD에서 4096인 상수(`apple_agx_gpuva_g3_graph.h` 16·17·32·93, `apple_agx_g3_copy_abi.h` 73)는 해시 칸·질의 개수이고, 할당 만들기 경로(`allocation_windows.c` 440~721)는 개수 표를 쓰지 않습니다.

### B. `E_OUTOFMEMORY`가 나온 곳 (코드로 확정, 한 단계 아래부터는 후보)

| 단계 | 내용 | 근거 |
|---|---|---|
| ICD 장치는 `HeapStaging`을 켜지 않음 | 그 칸을 켜는 곳은 D3D12 소유자 하나(`mesa/winsys/agx_d3d12_windows.cpp` 1117). ICD 어댑터는 `HeapAlloc(HEAP_ZERO_MEMORY)`(`agx_wgl_icd.cpp` 339) | grep |
| 그래서 플래그 0xf 할당은 `systemDirect` | `umd_win32_screen.c` 1067(`systemDirect = !BorrowedStaging && Bytes <= MaximumBytes`), 1073~1075는 `HeapStaging`일 때만 끔 | |
| 단계 2(512 MiB `VirtualAlloc`)는 지나지 않음 | 1210 `!systemDirect`일 때만. **남는 실패 자리는 단계 1, 1174 `pfnAllocateCb`**. 이른 `return 0`(1036~1120: 인자·클래스·빈 칸 없음·장치 닫힘)은 `LastScreenError`를 쓰지 않으므로, 확정은 `measure-memory-refusal`(실패 뒤 되돌리기 전에만 나옴, 1237)의 단계 칸으로 | 2785 ICD에 `measure-memory-*`·`g4-native-allocate-cb` 이름이 들어 있음(`strings`, `APPLE_AGX_GPUVA_WINSYS` 경로가 컴파일됨) |
| `pfnAllocateCb` → KMD `DxgkDdiCreateAllocation` | 클래스 ≠ 0이고 풀이 있으면 `AdmissionMemoryPoolReserve(context, 512 MiB)`가 거절하면 `STATUS_NO_MEMORY`(런타임은 `E_OUTOFMEMORY`) | `render-admission/src/allocation_windows.c` 609~623 |
| 풀 약속은 **장치 전체**의 합 | `Context->PoolDemand`(어댑터 문맥), DWM·다른 프로세스 몫 포함. 약속은 할당이 없어질 때(`DxgkDdiDestroyAllocation`) 풀림 | `pool_windows.c` 788, `allocation_windows.c` 817~819 |

KMD 쪽 거절 이유(`pool_windows.c` 779~849 `AdmissionPoolReserveOnce`, 536~573 `AdmissionPoolMayGrow`, `render_pool_slab.c` 110~150):

| 사유 | 조건 | 이 기기에서 (계산·가설) |
|---|---|---|
| 6 SEGMENT (P38) | 약속 합 + 요청 > `AdmitGranules` = 구역 − `Wom1PoolAdmitMarginMiB`(기본 256 MiB) (805~810, 1787~1792) | DXGI가 알린 구역 3 = 4096 MiB이면 한도 3840 MiB → **약속 합이 3328 MiB를 넘으면 512 MiB는 거절** [계산]. 시험의 `alloc-pressure`는 2048 + 512 MiB라 한도에 닿지 않음 |
| 1 LOW_MEMORY | Windows `LowMemoryCondition`이 켜짐(2초 기다린 뒤 실패, 851~932) | Blender의 CPU 메모리와 풀 약속(약속은 Windows 페이지를 그 자리에서 가져옴, `allocation_windows.c` 614~618)이 13 GiB를 거의 다 쓰면 [가설] |
| 3 BACKING | `MmAllocatePagesForMdlEx`가 2 MiB·64 KiB 덩이를 주지 못함 (355~418) | 같음 |
| 5 HEADROOM | 기본 몫 너머의 성장(565~571) | `BaseGranules < ReserveCap`일 때만. 기본 몫 크기 = min(창, 중개 표 − 256 MiB, RAM의 50% − 256 MiB)이고 구역도 같은 식에 더 큰 몫이라, 창(4096)이 둘 다 정하면 같아서 일어나지 않음 [계산: RAM 13 GiB 기준] |
| (KMD는 통과) | dxgkrnl/VidMm이 만들기를 거절(커밋 등) | 코드로 볼 수 없음 |

가장 가능성이 높은 것을 6으로 보는 까닭 [가설]: 시험 프로그램은 같은 크기를 2 GiB를 쥔 뒤에도 받는데, Blender 무거운 장면(136만 면, 물체 36개, 솔리드·재질 미리보기·EEVEE 렌더를 차례로 돌림)은 그보다 많이 쥐고 있을 수 있고, 6은 그 차이 하나로 설명됩니다. 1·3은 Windows가 13 GiB 거의 전부를 쓴 상태여야 합니다. 지운 할당의 약속이 dxgkrnl의 늦은 파괴 때문에 바로 풀리지 않을 가능성도 있습니다(UMD는 제출이 끝난 뒤에만 `pfnDeallocateCb`를 부름: `umd_win32_screen.c` 1838~1839·1894, 그 뒤 KMD의 `DestroyAllocation`이 언제 오는지는 dxgkrnl이 정함) [미확인]; `poolramp`의 churn 줄이 가릅니다.

이미 있는 기록으로 가를 수 있는 것: `AdmissionUmdScreenMemoryRefusal`(`umd_win32_screen.c` 702~827)은 화면 버퍼 만들기가 실패한 순간 되돌리기 전에 `measure-memory-refusal/storage/system/process/state/residency`를 남기고(장치마다 처음 4번, 714), `measure-` 줄은 거절 전용 필터를 통과합니다(`umd_runtime_device.c` 308~310, 454~459). 실패 단계(1·2), 이 프로세스가 쥔 GPU 할당 바이트, 남은 물리·커밋이 거기 있습니다. KMD 쪽 이유는 장치 키의 `Wom1M2PoolDemand` 영수증 v16(`render_pool_demand.h` 118~206)의 `LastReserveFailure`·`SegmentRefusals`·`RefusalCounts`에 있습니다. 단, 사유 6 거절은 영수증을 곧바로 쓰게 하지 않습니다(`pool_windows.c` 617~637의 실패 합계에 `SegmentRefusals`·`HeadroomRefusals`가 없음). 약속 합이 16 MiB 넘게 움직이면 그때 쓰이고 `LastReserveFailure`는 남으므로, Blender가 끝난 직후에 읽으면 됩니다. 그래서 KMD는 바꾸지 않았습니다.

### C. 새 시험 프로그램 `nwoas-tests/p53-gl-probe/` (P51 것을 복사, P51 폴더는 그대로)

| 바뀐 것 | 내용 |
|---|---|
| `poolramp` (새, 15번째 시험) | 256 MiB씩(RGBA8 2048x2048 텍스처 12개 = 192 MiB, `glTexStorage2D` + 1텍셀 쓰기, 64 KiB 버퍼 1024개) 3.75 GiB까지 또는 쌓는 자원이 처음 거절될 때까지. 2 GiB부터 단계마다 Blender처럼 `glTexStorage3D(GL_TEXTURE_2D_ARRAY, 1, GL_R32UI, 1024, 1024, 128)`, 마지막 텍셀 쓰고 읽고 지움; 실패하면 64층·32층도. 단계마다 Windows 메모리 줄(남은 물리·커밋, 사설 커밋, DXGI 로컬 예산·사용량)과 KMD 풀 영수증 줄. 3.25 GiB 이상 쥐었으면 churn: 가장 최근 1 GiB를 지우고 곧바로·`glFinish` 뒤·0.1초·1초 뒤 512 MiB. 판정: 2 GiB를 쥔 채 512 MiB, 전부 지운 뒤(`glFinish`, 1초) 512 MiB와 보통 그리기. 2 GiB 넘는 단계와 churn은 판정하지 않음 |
| `--pool-receipt` (새 선택) | GL 없이 `HKLM\SYSTEM\CurrentControlSet\Enum\ACPI\APPL0002\0\Device Parameters`의 `Wom1M2PoolDemand`를 읽어(지휘 세션의 `nwoas_scripts/gpucov/probe/nwgpuprobe_mem.inc`와 같은 키) `render_pool_demand.h`의 v16 구조로 풀어 찍음: 구역·승인 한도·기본 몫·RAM, 약속 합·최고·전체 약속, 쥔·커밋된 크기, 거절 수(사유별), 마지막 거절(사유, 요청 바이트, 그때의 약속 합, High/Low). 판·크기가 맞지 않으면 `layout=mismatch` |
| `--ramp-steps N` | `poolramp`의 마지막 단계(빌더 VM 점검용, 기본 15) |
| `build.ps1` | 저장소의 `drivers/apple-agx/render-admission/include`를 include 경로로, `advapi32.lib dxgi.lib dxguid.lib` 추가 |

새 파일: `build-p53.sh`(build-p51.sh 바탕, PACKAGE_BUILD 2786, 실행 이름 `j274p53-<시각>`, 14단계를 `agx-build/scripts-p53`에서), `agx-build-p53/14-probe-p53.ps1`(14-probe-p51의 사본, `nwoas-tests/p53-gl-probe`).

### D3D 경로에 주는 영향

드라이버 소스(`drivers/`)를 바꾸지 않았습니다(`git diff 1265aec -- drivers/`가 비어 있음). D3D UMD·KMD의 동작은 2785와 같고, 바이트는 판 번호 때문에 다릅니다.

### 빌드 기록

`build-p53.sh`를 처음부터 한 번(실행 이름 `j274p53-11270814`, 2026-11-27 08:14~08:23): 15단계 모두 rc=0, prlctl 재시도 없음. DriverVer 30.0.2786.0, KMD 빌드 `warning C` 92 · `error C` 0(2785와 같음), STAMPINF/INF2CAT/SIGN 0, `Package versions coherent: 30.0.2786.0`. INFVERIF_RC 1627, `ERROR(1322)` 넷(2785와 같음). ICD 단계: 생성기 `screen=78 context=148`, `COMPILE_PASS 26 warnings=69`, `LINK_PASS`, `PE AA64 machine (ARM64)`, `EXPORTS_DRV 19/19`, 내보내기 51개(모두 2785와 같음). 결과물 `vm-share/media/nwoas/out/j274-full-20261127-0814-p53`(맨 위에 `nwgl_probe.exe`, `nwd3d11_copy-arm64/x64.exe`), 단계 기록 `build-logs/p53-20261127-0814-p53-step*.log`, 전체 출력 `build-logs/p53-full-run.txt`.

| 파일 | 바이트 | sha256 |
|---|---|---|
| AppleAgxOpenGL64.dll (ARM64 ICD) | 18402304 | `e0931308ec7c19f4238dc5ad433ef1f0e86106c711fe1a5c725945ce99825b84` |
| AppleAgxRenderAdmission.sys | 654096 | `0f2c1e1bc87c061e0daf32679b61fe46c3a285212190a628c961ee5627ef3be1` |
| AppleAgxRenderAdmissionUmd.dll (ARM64X 전달) | 14848 | `03e92fd41eb6caf43533144d15a6b84d3abbddcc8d8207a070bf9ab263dd6d48` |
| AppleAgxRenderAdmissionUmdArm64.dll | 13529088 | `4ffa2623e1c65b3b72469e402e8054b9b102ffcaf1bfb95b7d9ff17973b662b2` |
| AppleAgxRenderAdmissionUmdX64.dll | 14099456 | `7882fa010d600c3f154adf60ec754e892fd5c5f17f0415251d90401208f6e012` |
| AppleAgxRenderAdmissionUmd32.dll (x86) | 13744128 | `51303f6fc4f31aa9e61b740a5b58be37ab13e067b284e2bcbbd9370621485f34` |
| AppleAgxRenderAdmission.arm64xwow.inf | 5824 | `a19208980b30afdbe6301aa01a9616fced8c3becb3a41538c57b08950bf7bd4f` |
| appleagxrenderadmission.cat | 5101 | `5c9007c6d2851723fc42bdec1fc7c4abe2f3a457c7e2fa985444ece8b3bf5fa5` |
| nwgl_probe.exe (P53 시험 프로그램, 결과물 폴더 맨 위, 패키지 밖) | 291840 | `48df1ca9cef6ee0f47598901613db15a63e57ae5bb4ba0aa0f6920086c14f5e2` |
| nwd3d11_copy-arm64.exe (P49 시험 프로그램, 소스 그대로 다시 빌드) | 165376 | `14ab28c21b9ea050fef00a1287637b752a39a5b580915f6fb2c8440041c399f0` |
| nwd3d11_copy-x64.exe (같음) | 179712 | `46c1d9b775e98e8832ebfa57b57c9e2d3f34b7fd36e8da4938cab51e80158d1a` |

패키지는 2785와 같은 8개 파일이고 크기도 모두 같습니다(소스가 같고 판 번호만 다름).

### 시험 프로그램(VM에서 돈 것만 확인)

패키지의 `nwgl_probe.exe`를 VM의 로그인 사용자 세션에서 `--isolate --timeout 240 --ramp-steps 9`로 돌렸습니다(전문 `build-logs/p53-probe-vm-run.txt`; 개발 중 단독 빌드의 `--pool-receipt`·`poolramp` 실행 `p53-probe-vm-dev-run1.txt`). VM의 OpenGL은 Parallels 것이고 우리 ICD가 아닙니다. 요약 `passed=12 failed=3`: readback·layered·shadowatlas FAIL은 P51 VM 실행과 같은 Parallels 쪽 사정(P51 절), `poolramp`은 `judged_2g=1 after_release=1 draw=1 ... result=PASS`(9단계 = 2.25 GiB까지). **VM에서 돌지 않은 갈래**: 영수증 풀이(VM에는 우리 장치가 없어 `read=0 error=2`; 구조는 이 맥의 clang으로 `sizeof(ADMISSION_POOL_DEMAND_RECEIPT)` = 768, `AdmitGranules` 752·`SegmentRefusals` 760·`LastReserveFailure` 312·`SegmentBytes` 16을 계산해 P38 절의 v16 기록(752·760에 두 칸)과 지휘 세션 도구의 칸 위치(16·24)와 맞음을 확인, 크기·판이 다르면 시험 프로그램이 `layout=mismatch`를 찍음), churn(3.25 GiB 이상에서만), 3.75 GiB까지의 단계. 실기가 처음 돌립니다. 개발용 VM 폴더 `C:\agx\p53-gl-probe-dev`는 지웠습니다(빌드 중간물, 실행 출력은 위 파일로 남김).

### 아직 모르는 것 (실기에서 가를 것, `P53-HW-REQUEST.md`)

- B19의 실패 단계(1이어야 함)와 그때 Blender가 쥔 GPU 할당 바이트, Windows의 남은 물리·커밋(2785 B19 추적의 `measure-memory-*`, 요청서 R0).
- KMD가 거절했는지, 거절했다면 어느 사유인지(Blender를 끈 직후 `--pool-receipt`의 `pool-last-refusal`).
- 이 기기에서 512 MiB가 처음 실패하는 쥔 양(`poolramp`의 `first_atlas_failure_held_mib`)과, 지운 할당이 바로 풀에 돌아오는지(churn).
- 그림자 풀을 256·128 MB로 줄이면 EEVEE 그림자가 생기는지(B22).
- 원인이 사유 6이고 Blender의 실제 사용량이 3.3 GiB를 넘는다면 드라이버 쪽 낭비(64 KiB 올림, 캐시 등)로 줄일 수 있는 양이 있는지, 아니면 풀 창(4 GiB)이 정말 모자란 것인지 — 다음 차례가 숫자로 판단합니다.

## P53 차례 2 (판 2787) — 지운 할당이 늦게 풀리는 것 고치기(ICD), 3,202 MiB 내역 영수증, 풀을 4 GiB보다 크게 쓰는 조건, 승인 여유분 256 MiB의 근거

결론: **① 실기 값으로 근거가 있는 드라이버 쪽 낭비는 하나입니다: 거절 뒤 BO 캐시를 비워 돌려준 54 MiB가 KMD 약속에서 아직 빠지지 않은 채 재시도가 거절됐습니다(아래 A의 계산). 그 54 MiB가 빠졌다면 약속 합은 3,852 − 54 = 3,798 MiB로 한도 3,840 안입니다 [계산]. 그래서 ICD에서만 ⑴ 압박 때의 캐시 비우기를 동기 파괴(`SynchronousDestroy`)로 하고 ⑵ 16 MiB 이상의 거절은 최대 1초 동안 기다리며 다시 시도하게 했습니다(스위치 있음, 추적 줄 `measure-wgl-alloc-retry`)** [빌드만, 실기 전; 가설: 늦게 풀림]. 그 밖에 "확실한 낭비"로 말할 수 있는 것은 아직 없습니다. 실기 값이 지운 것: ICD가 붙인 CPU 사본·병합 기준 사본은 풀에 하나도 없고(`measure-memory-storage` 2·3번 줄이 0), BO 캐시는 거절 순간 이미 비워졌습니다(`reject-wgl-resource` 마지막 값 0, 재시도에서 42개 54 MiB를 돌려줌). 남은 후보 중 코드로 "개수 × 64 KiB까지"의 낭비가 확실한 것은 작은 BO의 64 KiB 올림(특히 셰이더 변형마다 BO 하나인 `Executable`)인데, 그 크기는 크기별 분포가 없어 모릅니다. 그래서 이번 판은 **거절 순간 살아 있는 BO를 라벨·크기별로 세는 영수증(`measure-wgl-census*`)** 을 ICD에 넣었고, 줄이는 고침은 그 숫자를 보고 넣습니다(추측으로 셰이더 묶기 같은 큰 변경을 실기 없이 넣지 않음). **② 풀 구역을 4 GiB보다 크게 쓰는 것은 KMD가 이미 하이퍼바이저가 알리는 창 크기를 읽어 따릅니다(코드 변경 불필요).** 창 말고 구역을 묶는 것은 하이퍼바이저의 중개 표 크기와 Windows의 그래픽 메모리 정책(기본 RAM의 50%)이고, 이 기기에서 기본 정책 그대로 창을 8 GiB로 키우면 구역은 6400 MiB에서 멈춥니다 [계산]. **③ 여유분 256 MiB는 측정으로 정한 값이 아니라 P38이 고른 어림값입니다.** 2774 fill2의 장치 초기화는 약속 합이 구역(4096)을 넘었을 때 났고, 여유가 0이어도 그것은 막힙니다. 더 작은 값이 안전하려면 "새 할당이 들어갈 연속 빈 자리가 구역 안에 있다"가 필요한데, 그것은 여유분이 아니라 배치 상태가 정합니다(아래 C). 드라이버 소스는 ICD와 winsys(공유, 고리가 NULL인 D3D 소유자는 2786과 같은 길)만 바뀌었고 KMD·D3D 동작은 2786과 같습니다. [빌드만, 실기 전]

지휘 세션의 2차 정정(`P53-HW-RESULTS.md` 2차)을 반영합니다: EEVEE 태양 그림자는 원래 나오고 있었고(하늘 텍스처의 태양 때문에 Cycles와 달라 보였던 것), 끝 기준 2는 충족으로 봅니다. 남은 본론은 끝 기준 1(풀 승인 한도에 걸리는 512 MiB 거절)입니다. 그래서 P51 절의 "B16 그림의 태양 직사광·그림자 없음은 이 할당 실패일 가능성이 높다"는 가설은 틀렸습니다.

실기 값 바로잡기: `P53-HW-RESULTS.md`의 "남은 커밋 약 13 GiB"는 총 커밋 한도(`ullTotalPageFile` 0x379e9f000 = 14,238 MiB)입니다. 거절 순간 **남은 커밋은 0x50334000 = 1,283 MiB** 였고(`measure-memory-system` 12·13칸), Blender 프로세스의 사설 커밋은 0x18bfa4000 = 6,335 MiB(`measure-memory-process` 8·9칸, 작업 집합 1,468 MiB)였습니다. 이번 거절의 원인은 아니지만(단계 1, 사유 6), 풀을 키우면 Windows 커밋이 다음 한도가 될 수 있습니다 [가설: 풀 덩이(`MmAllocatePagesForMdlEx`)가 커밋에 잡히는지는 확인하지 않음].

### A. 3,202 MiB 내역 — 지금 아는 것과 새 영수증

| 묶음 (2786 B21 `measure-memory-*`, 첫 시도) | 개수 | MiB | 근거 |
|---|---|---|---|
| Blender의 umd_* 칸 전부 (모두 상주) | 4,079 | 3,202 | `measure-memory-storage` 1번 줄 7~9칸, `measure-memory-residency` 1번 줄 7~9칸 |
| 그중 CPU에 매핑된 칸 | 3,708 | 1,086 (평균 300 KiB) | 같은 줄 10~12칸 |
| 그중 매핑되지 않은 칸 | 371 | 2,116 (평균 5.7 MiB) | 같은 줄 13~15칸 |
| 제출에 묶여 있던 칸 | 47 | 48 | `measure-memory-residency` 1번 줄 10~12칸 |
| ICD의 CPU 사본·병합 기준 사본 | 0 | 0 | `measure-memory-storage` 2·3번 줄 |
| BO 캐시가 재시도 전에 돌려준 것 | 42 | 54 | 첫·둘째 시도의 칸 차이(0xc81b9600 − 0xc4be9600), `agx_win32_asahi_bo.c` 482~486(2785·2786 트리) |
| KMD 약속 합(둘째 시도) − Blender 칸 합(둘째 시도) | — | 3,340 − 3,148 = 192 | Blender 앞 영수증의 다른 프로세스 몫 119 MiB(764개)를 빼면 73 MiB가 설명되지 않음: Blender 창 때문에 늘어난 DWM 몫, 또는 dxgkrnl의 늦은 파괴 [미확인] |

계산(지운 할당이 늦게 풀린다는 근거): 2차의 여유분 64 MiB 실행은 거절이 없어 캐시도 비우지 않았는데 최고 약속이 `peak_reserved_mib=3850` ≈ 3,340 + 512였습니다. 캐시를 비운 54 MiB가 곧바로 빠졌다면 B21 첫 시도의 약속 합은 3,394였어야 하고, 거절이 없는 실행의 최고는 3,906 이상이었어야 합니다. 그래서 B21의 첫 시도도 약 3,340이었고, **재시도 때 그 54 MiB는 UMD 칸에서는 사라졌지만(3,202 → 3,148) KMD 약속에는 아직 남아 있었다**고 봅니다 [가설: 두 실행은 다른 부팅이라 장면 상태가 똑같다는 보장은 없음]. 위 표의 "설명되지 않는 73 MiB" 가운데 54 MiB가 이것으로 설명되고 나머지 19 MiB는 Blender 창 때문에 늘어난 DWM 몫일 수 있습니다. KMD 약속은 `DxgkDdiDestroyAllocation`에서 풀리는데(`allocation_windows.c` 817~819), ICD의 `pfnDeallocateCb`는 `D3DKMTDestroyAllocation2`를 플래그 없이 불러(`windows/icd/agx_kmt_gpuva_bridge.c` 222~234, 2786까지) 그 호출이 언제 KMD에 닿을지는 dxgkrnl이 정합니다.

고친 것(ICD만; D3D 소유자는 고리가 NULL이라 2786과 같은 길):

| 파일:줄 | 바꾼 것 |
|---|---|
| `mesa/winsys/agx_win32_asahi_bo.c` 30, 486~524 | 거절된 BO 만들기의 캐시 비우기 앞뒤에 고리 `AgxWin32AllocPressureHook`(사건 1·2). `GlRecover` 백엔드(ICD)이고 고리가 있으면, 고리가 허락하는 동안(사건 3) 캐시를 다시 비우고 다시 만듦, 끝에 사건 4. 깨끗한 거절(남긴 자원 없음)만 다시 시도하는 조건은 그대로. 고리가 NULL이면 2786과 같은 한 번 비우기 + 한 번 재시도 |
| `agx_win32_asahi_bo.h` | 고리 선언과 사건 설명 |
| `windows/icd/agx_kmt_gpuva_bridge.c` 219~240 (`deallocate`의 플래그, `AgxKmtGpuvaSyncDestroy`), `.h` 선언 | 세는 값이 0보다 크면 `deallocate`가 `D3DKMT_DESTROYALLOCATION2.Flags.SynchronousDestroy = 1`(WDK `d3dukmdt.h` 666). 이 브리지는 ICD에만 있음 |
| `windows/icd/agx_wgl_icd.cpp` 166~230 `wgl_alloc_pressure`, 472 | 사건 1·2에서 동기 파괴를 켜고 끔(`APPLE_AGX_ICD_SYNC_DESTROY=0`이면 안 켬). 사건 3: 16 MiB 이상이면 10, 20, 40, 80, 150, 300, 400 ms 기다림(합 `APPLE_AGX_ICD_ALLOC_RETRY_MS`, 기본 1000, 0 = 끔, 최대 5000). 사건 4: 만들어지면 `measure-wgl-alloc-retry`, 끝내 거절이면 `reject-wgl-alloc-retry` {재시도 수, 기다린 ms, 0/1, MiB, 캐시에서 돌려준 BO 수, 동기 파괴}, 처음 32번 |

기다림은 ICD의 드라이버 한 잠금(P48) 안이라 그동안 같은 프로세스의 다른 GL 스레드도 기다립니다(거절이 난 때에만, 최대 1초). `SynchronousDestroy`의 동작(호출이 파괴가 끝난 뒤 돌아옴)은 Microsoft 문서에서 기억하는 뜻이고, 이 저장소의 WDK 헤더에는 설명이 없습니다 [미확인: 실기의 `measure-wgl-alloc-retry` 재시도 수 0과 1 이상이 가름]. 이것이 맞으면 첫 재시도(10 ms)에서 만들어져야 하고, 늦게 풀림이 동기 파괴로도 앞당겨지지 않으면 기다림만으로 풀리는지가 기다린 ms로 보입니다.

드라이버가 만들 수 있는 낭비 후보와 코드상 상한:

| 후보 | 코드 | 이번 실기 값으로 | 크기 |
|---|---|---|---|
| 작은 BO의 64 KiB 올림 | winsys `agx_bo_create`가 모든 BO를 64 KiB로 올림(`agx_win32_asahi_bo.c` 432~436; KMD·VidMm의 할당 정렬 64 KiB, 풀 단위 64 KiB). asahi는 셰이더 변형마다 BO 하나(고정 Mesa `agx_state.c` 1571 `"Executable"`, `agx_linker.c` 123), 쿼리마다 BO 하나(`agx_query.c` 190, 16바이트), 일괄 처리 풀은 256 KiB 덩이(`pool.c` 17·22) | 확정 못 함 | 최대 4,079 × 64 KiB = 255 MiB(모든 칸이 1바이트일 때). 실제는 새 영수증의 `rounding KiB` |
| 밉·표본 과할당, 압축 메타데이터 | asahi의 레이아웃(`ail`) 크기를 그대로 받음(`agx_pipe.c` 725 `layout.size_B`) | 확정 못 함 | 라벨별 영수증(`Texture`·`Render_target`)으로 크기 범위만 |
| BO 캐시 | 64 MiB·128개 상한(`agx_win32_asahi_bo.h` 19~20), 거절 때 비움 | 이미 비워짐 | 거절 순간 0 |
| 지운 뒤 늦게 돌려주기 | UMD는 제출이 끝난 칸만 `pfnDeallocateCb`(`umd_win32_screen.c` 1838~1839); 지운 VA만 늦게 풂(`agx_win32_asahi_bo.c` 283~292, 64개) | 아래 계산: 73 MiB 가운데 54 MiB가 이것으로 보임 [가설] | 이번 고침의 대상 |
| ICD가 붙인 사본 | `AGX_WIN32_BO_SHADOW`는 CPU 메모리(malloc), 풀 밖. T13 사설 사본은 ICD에서 꺼짐(`HeapStaging` 0) | 0 (위 표) | 0 |
| 앱이 쥔 것 | Blender 4.5의 RENDERED 뷰포트 EEVEE와 최종 렌더 EEVEE는 각자 그림자 아틀라스를 가짐 [가설: 371개 2,116 MiB 안에 뷰포트의 512 MiB 아틀라스가 있는지 새 영수증의 크기 칸(>256M)으로 확인] | — | 드라이버 낭비 아님 |

새 영수증(ICD에서만, 거절된 자원 뒤 프로세스마다 처음 2번; D3D 소유자는 부르지 않음):

| 파일:줄 | 바꾼 것 |
|---|---|
| `mesa/winsys/agx_win32_asahi_bo.c` 73~75, 433, 467, 589 | `struct windows_bo`에 `RequestBytes`(Mesa가 요청한 크기, 64 KiB 올림 전). 새 BO와 캐시에서 다시 쓰는 BO에 기록만 함 |
| 같은 파일 끝 `AgxWin32AsahiCensus`(1292~1340) | 핸들 색인(`HandleMap`)을 훑어 BO마다 할당 크기(GPU 주소 길이, 가상 BO는 자기 64 KiB 닻), 요청 크기, 캐시·가상·가져온 것·실행·LOW_VA·CPU 매핑·GPU 전용을 세고, 크기 구간 8개, Mesa 라벨(문자열 비교, 처음 24개)별로 합함. 아무것도 바꾸지 않음 |
| `agx_win32_asahi_bo.h` 끝 | 구조체 `AGX_WIN32_ASAHI_CENSUS`와 선언 |
| `windows/icd/agx_wgl_icd.cpp` 232~290 `wgl_census_note`, 326(`wgl_resource_create` 안) | `reject-wgl-resource` 바로 뒤 `measure-wgl-census`(총계 17칸), `measure-wgl-census-size`(구간마다), `measure-wgl-census-label-<라벨>`(라벨마다). KiB 단위. GL 자원 하나가 끝내 거절됐을 때(winsys 안의 재시도들 뒤) 한 번, 프로세스마다 처음 2번. 핸들 색인을 훑는 동안 드라이버 한 잠금을 다시 잡음(되잡기 가능한 잠금) |

이 영수증의 `rounding KiB`(할당 − 요청)가 올림 낭비의 정확한 양이고, `Executable`·`Batch_pool`·`Constant_buffer` 같은 라벨 줄이 어디서 나오는지를 줍니다. 다음 차례는 그 숫자로 고칠 것을 고릅니다: 셰이더 변형 묶기(작은 실행 BO 여러 개를 BO 하나에 나눠 담기), 작은 버퍼 묶기, 또는 낭비가 작으면 "풀이 모자람"으로 확정.

### B. 풀 구역을 4096 MiB보다 크게 — 지금 코드가 하는 일과 바뀌어야 하는 것

| 무엇 | 지금 코드 | 큰 창에서 |
|---|---|---|
| 창 크기를 KMD가 아는 법 | 하이퍼바이저의 풀 창 레지스터를 읽음: `AGX_POOL_WINDOW_REG_IPA`(주소), `REG_CAPACITY`(크기), 상태에 `BROKER` 비트가 있으면 `REG_BROKER_PAGES` × 16 KiB(중개 표 크기) (`pool_windows.c` 86~123, 103~110). ACPI·레지스트리·하이퍼콜이 아님 | 하이퍼바이저가 `CAPACITY`를 크게 알리면 KMD는 그대로 따름(아래 식). **KMD 코드 변경 없음** — 4 GiB 창인 지금은 2786과 같음 |
| 구역 3 크기 | `AdmissionPoolDemandStart`(`pool_windows.c` 1747~1771): min(창, 중개 표 − 256 MiB, 몫 − 어퍼처 여유 256 MiB), 64 MiB 단위(`render_pool_demand.c` 329~351). 몫 = `AdmissionPoolDemandShareBytes`(`render_pool_demand.c` 314~327): `Wom1PoolPercent`(기본 75%)를 바라되 VidMm의 정책 몫을 넘지 않음 | 이 기기(RAM 13,342 MiB, 정책 기본 50%): 몫 6,671 MiB → 구역 상한 6,400 MiB [계산]. 8 GiB를 쓰려면 Windows 정책 `HKLM\SYSTEM\CurrentControlSet\Control\GraphicsDrivers\MemoryManager\SystemPartitionCommitLimitPercentage`를 64 이상으로(최대 80%) 쓰고 재부팅(VidMm이 시작 때 한 번 읽음, `render_pool_demand.h` 246~264; 부팅 뒤에 쓴 값은 KMD가 기본 몫으로 낮춤 `render_pool_demand.c` 323) [계산: (8192+256)/13342 = 63.3%] |
| 기본 몫 너머 성장 | 기본 정책 몫으로 잰 크기(`BaseGranules`)를 넘는 덩이는 Windows가 `HighMemoryCondition`을 알릴 때만, 중립이면 512 MiB까지만 (`pool_windows.c` 553~572, rc109·rc115) | 정책을 올려 구역이 기본 몫(6,400)보다 커지면 이 규칙이 켜짐: 6,400 + 512 MiB 너머는 Windows 메모리가 넉넉할 때만. 지금(창 4096 < 6,400)은 꺼져 있음(영수증 `base_segment_mib=4096` = `segment_mib`) |
| 승인 한도 | 구역 − 여유(기본 256 MiB, `pool_windows.c` 1787~1792) | 구역을 따라 자동으로 커짐 |
| 풀 상태 표 | 64 KiB 단위 수만큼 `ExAllocatePool2`(1796~1803), CPU 창 `MmMapIoSpaceEx(창 주소, 구역 크기)`(1843) | 8 GiB = 131,072칸, 비페이지 풀 약 3 MiB [계산]. 바꿀 것 없음 |
| VidMm에 알리는 구역 주소 | `ADMISSION_MEMORY_POOL_GPU_VA` 0x1700000000 + 구역 크기 (`pool_windows.c` 26, 1906~1908) | 0x1700000000 + 8 GiB = 0x1900000000. 구역 1·2와 겹치면 `AppleAgxPhysicalTopologyAddPool`이 거절해 풀이 켜지지 않고 영수증에 상태 6이 남음(`apple_agx_physical_topology.c` 73~76, `pool_windows.c` 1906~1911): 겹침이 조용히 지나가지는 않음. 이 보드에서 구역 1·2의 실제 주소는 확인하지 못함 [미확인: 시험 코드의 값 0x100000000·0x1500000000이 실제와 같은지 모름] |
| 한 덩이 최대 | 일반 BO는 구역 크기와 4 GiB − 64 KiB 중 작은 쪽(`allocation_windows.c` 80~95, VidMm의 FILL/TRANSFER가 MAXULONG 넘게 못 함), UMD도 한 덩이 `Bytes > MAXUINT32` 거절(`umd_win32_screen.c` 1039) | 그대로(한 덩이 4 GiB 미만은 구역이 커도 같음). 총량은 제한하지 않음 |
| GPU 주소(UAT) | winsys가 VidMm `ReserveGpuVirtualAddress`로 BO마다 받음, 일반 범위 2^39 = 512 GiB(`agx_win32_gpuva.c` 6, 92~96), 셰이더(LOW_VA)는 4 GiB 창(`apple_agx_g4_submit.h` 75) | 일반 범위는 충분. 셰이더 4 GiB 창은 구역과 상관없음 |
| UMD·ICD | 구역 크기를 읽지 않음. 일반 클래스 최대(`lifecycle.c` 735 `AdmissionGeneralMaximumBytes`)만 받음 | 바꿀 것 없음 |
| 하이퍼바이저 | 창 주소 0xd00000000, 크기 4 GiB(실행기 `NWOAS_AGX_POOL_IPA`), 중개 표는 RAM에서 정함 | 창 크기와 중개 표(구역 + 256 MiB 이상)를 함께 키워야 함. 영수증 `pool-bounds`의 `broker_mib`로 지금 값을 봄 |
| `DESIGN-P46-pool-split.md`(구역 둘로 나누기) | 설계만, 구역 3·4는 같은 창을 나눔 | 창을 키우는 것과 따로입니다. 키운 창 위에서도 나누기는 그대로 적용되고, 키우기에는 나누기가 필요 없습니다 |

시험 프로그램 `--pool-receipt`에 `pool-bounds` 줄을 더했습니다: `segment_mib`, `broker_mib`와 그 한도(−256), `graphics_share_mib`와 그 한도(−256), `base_segment_mib`, 정책 값. 구역이 둘 다보다 작으면 창이 정한 것입니다. 하이퍼바이저가 창을 키운 뒤 이 줄로 어느 한도가 남았는지 봅니다.

### C. 승인 여유분 256 MiB

| 물음 | 답 | 근거 |
|---|---|---|
| 왜 256인가 | 측정으로 정한 값이 아니라 P38이 고른 어림값. 주석의 까닭은 "VidMm 자신의 배치와 조각남" | `render_pool_demand.h` 114~117, `PATCHES.md` P38, `RESULT-2774.md` 17·133 |
| P38이 막으려던 것 | 2774 fill2: 256 MiB 힙 15개(3,840)까지 정상, 16번째(합 4,096 + 다른 프로세스 103 = 4,199 > 4,096)는 사용량이 늘지 않음, 17번째에서 장치 초기화(0x887A0007) | `RESULT-2774.md` 2.2 |
| 여유 0이면 그것이 막히는가 | 예. 약속 합 ≤ 구역이면 16번째부터 거절됨. 장치 초기화는 "약속 합 > 구역"에서 났으므로 여유분 크기와는 따로임 | 승인 검사는 약속 합 전체(모든 프로세스)를 봄(`pool_windows.c` 805~810) |
| 구역 3에 약속 없이 놓이는 것 | 드라이버 쪽으로는 없음: 클래스 ≠ 0이면 모두 약속(`allocation_windows.c` 609~623), 클래스 0과 native staging은 구역 3 집합에 없음(582~586, 704~709) | 코드 |
| 그러면 여유분이 지키는 것 | VidMm은 할당 하나를 구역 안의 연속 범위에 놓습니다. 총 빈자리가 충분해도 연속 빈자리가 모자라면 다른 할당을 내보내야 하고, 풀 전용(GPU 전용) 할당은 내보낼 곳이 없으며 CPU가 보는 것은 어퍼처의 4 KiB 페이지로 가서 UAT가 매핑하지 못함(`allocation_windows.c` 593~603) [가설: VidMm의 연속 배치 규칙은 문서·관찰 기반, 코드로 확인 못 함] | |
| 더 작은 값이 안전한 조건 | 새 할당 크기 이상의 연속 빈 범위가 구역 안에 있을 때. KMD는 배치를 알고 있으므로(페이징 때 `AdmissionPoolDemandPlace`, `gpuva_g3_paging_windows.c` 536; 64 KiB 단위마다 주인, `render_pool_demand.h` 20~36) 가장 큰 빈 범위를 계산할 수 있습니다. "약속 합 + 요청 ≤ 구역 이고 요청 ≤ 가장 큰 빈 범위"로 바꾸면 여유분 없이도 같은 보호가 됩니다 [설계: 넣지 않음 — 생성 뒤 배치 전인 할당의 자리를 셈할 방법이 필요하고, KMD 승인 동작을 바꾸는 일이라 지휘 세션 판단] | |
| 위에서부터 놓기(P43) | CPU가 보는 것은 위에서, 큰 GPU 전용은 아래서 놓여 조각남이 줄어듦 | `allocation_windows.c` 631~633 |

실기 한 번(`P53-HW-RESULTS.md` 2차 1): 여유분 64 MiB(승인 한도 4,032)에서 같은 무거운 장면이 `segment_refusals=0`, 거절 줄 0, `peak_reserved_mib=3850`으로 끝났습니다. 약속 합이 구역의 94%까지 갔는데 장치 제거가 없었다는 한 번의 관찰이고, 조각남이 다른 순서에서도 괜찮다는 근거는 아닙니다. 낮춘 값을 기본으로 하려면 같은 실험을 다른 순서(poolramp, D3D12 큰 힙 채우기)에서도 거쳐야 합니다. 볼 것: 장치 제거(0x887A0005/7), 추적의 `reject-batch 3`, 영수증 `commit_failures`.

### D3D 경로에 주는 영향 (차례 2)

| 바꾼 공유 코드 | D3D 소유자에서 |
|---|---|
| `struct windows_bo`의 `RequestBytes` | 기록만 하고 읽는 곳은 `AgxWin32AsahiCensus` 하나 |
| `AgxWin32AsahiCensus` | D3D UMD는 부르지 않음(ICD의 `wgl_census_note`만) |
| `agx_bo_create`의 거절 경로 | `AgxWin32AllocPressureHook`은 ICD만 설정(0으로 시작하는 전역). NULL이면 `released = cache_reclaim(b)`, 되돌려 준 것이 있고 고장·닫힘이 아니면 한 번 다시 만들기 — 2786의 `cache_reclaim(b) && !Failed && !Closing`과 같은 계산. 기다리는 갈래는 `GlRecover && 고리`일 때만 |
| `agx_kmt_gpuva_bridge.c` | ICD 빌드에만 들어감(`build-icd-arm64.ps1` 51). D3D UMD는 런타임의 `pfnDeallocateCb`를 씀 |

KMD 소스(`render-admission/src`)와 D3D UMD 소스는 바뀌지 않았습니다(`P53-driver.diff`).

### 빌드 기록 (차례 2)

`build-p53.sh`(기본 판을 2787로 바꿈, 차례 1은 `PACKAGE_BUILD=2786`)를 처음부터 한 번(실행 이름 `j274p53-11270905`, 2026-11-27 09:05~09:13): 15단계 모두 rc=0, prlctl 재시도 없음. DriverVer 30.0.2787.0, KMD `warning C` 92 · `error C` 0, STAMPINF/INF2CAT/SIGN 0, `Package versions coherent: 30.0.2787.0`, INFVERIF_RC 1627·`ERROR(1322)` 넷, ICD `screen=78 context=148`·`COMPILE_PASS 26 warnings=69`(2786과 같음: 새 코드의 경고 없음)·`LINK_PASS`·`EXPORTS_DRV 19/19`·내보내기 51개. `AppleAgxOpenGL64.dll`에 `measure-wgl-census`, `-size`, `-label-`, `measure-wgl-alloc-retry`, `reject-wgl-alloc-retry`, `APPLE_AGX_ICD_SYNC_DESTROY`, `APPLE_AGX_ICD_ALLOC_RETRY_MS` 문자열이 있음(`strings`). 결과물 `vm-share/media/nwoas/out/j274-full-20261127-0905-p53`, 단계 기록 `build-logs/p53-20261127-0905-p53-step*.log`, 전체 출력 `build-logs/p53t2-full-run.txt`.

- 앞선 시도 하나(`j274p53-11270849`, 결과물 `out/j274-full-20261127-0849-p53`, 기록 `build-logs/p53t2-full-run-attempt1.txt`·`p53t2-probe-vm-run-attempt1.txt`)도 15단계 모두 rc=0이었지만 영수증만 있고 고침(동기 파괴·기다려 다시 시도)과 집계 때의 잠금이 없습니다. **실기에 쓰지 마십시오.** 결과물 폴더는 기록으로 남겼습니다.

| 파일 | 바이트 | sha256 |
|---|---|---|
| AppleAgxOpenGL64.dll (ARM64 ICD) | 18405888 | `9570897a92d8a10d5fe4fc7105c6ffe636e32fbd25aeac5efa98597423f6ac7b` |
| AppleAgxRenderAdmission.sys | 654096 | `a6ab1fe33ec2cc6f202fbf596130ce241ba4a3d53e5e97f2b34630f75bfda4d9` |
| AppleAgxRenderAdmissionUmd.dll (ARM64X 전달) | 14848 | `24d7a14f0c63d8d3636c1903e48e61f5c5cd0438cceefe4d06ba58bf89a68346` |
| AppleAgxRenderAdmissionUmdArm64.dll | 13529600 | `aea3ee20cbcfd401ba3fbc8555600ea9e2d3abb5d69ccd77f94ee5de7fe7d67f` |
| AppleAgxRenderAdmissionUmdX64.dll | 14099456 | `64a0aacce6cf7a7c838865e4177beabd9a5beaf202c3db5f23c9516dae1763d7` |
| AppleAgxRenderAdmissionUmd32.dll (x86) | 13744640 | `29ebfda3b2c169f03861513931b62e297d1f6f6605f3b77d81eff1354bfd42c6` |
| AppleAgxRenderAdmission.arm64xwow.inf | 5824 | `d7b4871e37cd5a9b6c68405a944bf7597ba5492d7fec868b271b239ee7e89217` |
| appleagxrenderadmission.cat | 5101 | `69ae48a92eaeabd99841b12d6dfd6f011f1450c664258a2552afcf53b50e047a` |
| nwgl_probe.exe (결과물 폴더 맨 위, 패키지 밖) | 292352 | `8c3d83b7118cdcf156d174094b37a96145519c1f3e54f392a30b530878ba5bb6` |
| nwd3d11_copy-arm64.exe | 165376 | `c2f8e3b3c1a091b30af88a40f1e77495ca62c589806d2583992d5c4665316c74` |
| nwd3d11_copy-x64.exe | 179712 | `ed0601d7d6d44f2cbe0a4f371b8a808be3762a2f2fceafb09ea6d130ebf45338` |

D3D UMD 둘(ARM64·x86)은 2786보다 512바이트 큽니다: 공유 winsys의 새 함수 `AgxWin32AsahiCensus`와 고리 변수가 들어가서입니다(D3D 쪽에서는 부르지 않음, 위 D3D 영향 표).

VM 실행(`--pool-receipt`, `--isolate --timeout 240 --ramp-steps 9`, 전문 `build-logs/p53t2-probe-vm-run.txt`): 차례 1과 같은 `passed=12 failed=3`(Parallels 쪽 사정), `poolramp` PASS. VM의 OpenGL은 Parallels 것이라 **새 ICD 코드(집계, 동기 파괴, 기다려 다시 시도)는 VM에서 한 번도 돌지 않았고**, `pool-bounds` 줄도 VM에는 영수증이 없어 나오지 않습니다. 실기 B26·B27이 처음 돌립니다.

### 아직 모르는 것 (차례 2, `P53-HW-REQUEST.md`)

- 동기 파괴·기다려 다시 시도로 원래 무거운 장면의 512 MiB가 들어가는지(B26의 `measure-wgl-alloc-retry`와 거절 줄 0개 = 끝 기준 1). 들어가지 않으면 늦게 풀림 가설이 틀린 것입니다.
- 3,202 MiB 가운데 64 KiB 올림 낭비가 얼마인지, 어느 라벨(셰이더·작은 버퍼·일괄 처리 풀)에서 나오는지(B27의 `measure-wgl-census*`). 이것으로 다음 차례가 작은 BO 묶기를 넣을지, 풀 부족으로 확정할지 정합니다.
- 이 기기의 중개 표 크기와 정책 몫(`pool-bounds`): 풀 창을 키울 때 다음에 걸릴 한도.
- 원래 무거운 장면이 승인 한도에 걸렸을 때 EEVEE 그림에서 무엇이 빠지는지(지휘 세션 2차의 남은 물음).

## P53 최종 상태 (판 2787, 2026-11-27) — 끝났다는 기준 넷

결론: **기준 1~4를 모두 채웠습니다. 기준 1은 첫 시도의 거절 기록 1줄이 남지만, 다시 시도한 할당이 들어갑니다. 풀 창 4 GiB를 키우는 일과 여유분 256 MiB를 정하는 일은 지휘 세션에 넘깁니다(아래 숫자).** 근거는 `P53-HW-RESULTS.md` 2차·3차의 실기 원문입니다.

| 기준 | 상태 | 근거 |
|---|---|---|
| 1. 무거운 장면(B19와 같은 시험)에서 `reject-screen-create`·`reject-wgl-resource` 0줄 | **충족(뜻 기준)** — 첫 시도의 `reject-screen-create` 1줄은 남음, `reject-wgl-resource`·`reject-batch` 0줄 | 3차 B26(2787): 첫 시도가 승인 한도에 걸림(`pool-last-refusal reason=6 request_bytes=0x20000000 reserved_mib=3343 required_mib=3855` > `admit_mib=3840`, `segment_refusals` 0 → 1). 동기 파괴(`agx_kmt_gpuva_bridge.c` 232)와 다시 시도(`agx_win32_asahi_bo.c` 508~522, `agx_wgl_icd.cpp` 195~230) 뒤 할당이 만들어져 GL 쪽 거절(`reject-wgl-resource`)이 없음. EEVEE 결과 파일 697,285바이트 = 할당이 들어갔던 2차 실험과 같은 크기 |
| 2. EEVEE 그림에 태양 그림자 | **충족** | 2차: 지휘 세션의 정정 — 그림자는 원래 나오고 있었음(무거운 장면의 하늘 텍스처 태양 때문에 Cycles와 달라 보였던 것). 작은 장면 4종과 하늘 없는 무거운 장면에서 EEVEE 그림자가 Cycles와 일치, 거절 0줄 |
| 3. `nwgl_probe --isolate` 전부 PASS(새 시험 포함), Blender 4.5.9·5.0.1 기본 시험, D3D 기본 시험 유지 | **충족** | 3차 P1: 15/15 PASS(`poolramp` 포함). Blender 4.5.9 기본 시험 정상(거절 0줄). Blender 5.0.1 기본 시험(2787): 뷰포트 4방식·Workbench·EEVEE·Cycles CPU 렌더 모두 ok, `REJECTLINES 0`. D3D 기본 시험 arm64·x64 45/45 |
| 4. `PATCHES.md` P53 절에 원인과 근거(파일:줄), `P53-driver.diff`, 작업 트리 깨끗 | **충족** | 원인: 차례 1 A·B(칸 풀이 `umd_win32_screen.c` 1393~1403, 실패 자리 1174, 승인 한도 `pool_windows.c` 805~810·1787~1792), 차례 2 A(늦게 풀림 계산). 고침: 차례 2 A의 표(파일:줄). `P53-driver.diff`는 지금 트리의 `git diff 1265aec -- drivers/`와 같음(차례 3에서 다시 만들어 비교). 커밋 뒤 작업 트리 깨끗 |

`poolramp`(3차 P1)에서 본 것: 512 MiB가 처음 실패한 쥔 양은 3,328 MiB(다른 프로세스 약 131 MiB + 512를 더하면 한도 3,840을 넘음, 승인 한도 기전과 일치). churn(1 GiB를 지운 직후) `now=1`. 한도를 정말 넘는 거절에서는 이번 고침이 8번 다시 시도하며 1,000 ms를 기다린 뒤 거절합니다(`reject-wgl-alloc-retry … 00000008 000003e8 00000001`). 즉 진짜로 모자랄 때 16 MiB 이상의 거절 하나마다 최대 1초가 늦어집니다(`APPLE_AGX_ICD_ALLOC_RETRY_MS`로 줄이거나 0으로 끔).

### 지휘 세션에 넘기는 것 (숫자)

| 항목 | 값 (MiB) | 출처 |
|---|---|---|
| 풀 구역 3 = 하이퍼바이저 창 | 4,096 | B26 `pool-bounds segment_mib=4096` |
| 승인 한도 = 구역 − 여유 256 | 3,840 | `admit_mib=3840`, `pool_windows.c` 1787~1792 |
| 하이퍼바이저 중개 표 / 그 한도(−256) | 4,608 / 4,352 | `broker_mib=4608 broker_bound_mib=4352` |
| Windows 그래픽 몫(정책 50%) / 그 한도(−256) | 6,671 / 6,415 | `graphics_share_mib=6671 share_bound_mib=6415`, `policy_percent=50` |
| Blender 무거운 장면의 최고 약속 합(2787) | 3,802 | B26 뒤 영수증 `peak_reserved_mib` |
| 그 장면 첫 시도에 필요했던 합 | 3,855 | `required_mib=3855` |
| 여유 64 MiB 실험(2786)의 최고 약속 합, 거절·장치 제거 없음 | 3,850 | 2차 1 |

- **창만 키우면** 구역은 중개 표 한도에서 멈춥니다: 4,352 MiB [계산: `render_pool_demand.c` 333~348 min(창, 중개 표 − 256, 몫 − 256), 64 MiB 단위]. 그 위로는 중개 표도 키워야 합니다.
- **창과 중개 표를 함께 키우면** 기본 정책(50%)에서 구역은 6,400 MiB에서 멈춥니다. 8,192 MiB를 쓰려면 Windows 정책 `SystemPartitionCommitLimitPercentage` ≥ 64와 재부팅, 중개 표 ≥ 8,448 MiB가 필요합니다(차례 2 B).
- **여유분 256 MiB**는 P38이 고른 어림값입니다. 장치 초기화는 약속 합이 구역을 넘을 때 났고, 64 MiB 실행 한 번은 무사했습니다. 기본값을 바꿀지는 지휘 세션이 다른 순서의 시험(`poolramp`, D3D12 큰 힙 채우기)을 거쳐 정할 일입니다(차례 2 C).
- 돌리지 않은 것: B27(고침을 끄고 BO 내역 영수증 `measure-wgl-census*` 받기). 그래서 3,202 MiB 가운데 64 KiB 올림 낭비의 크기는 아직 모릅니다. 풀을 키우지 않고 여유를 더 만들려면 이것이 다음 단서입니다.

## P54 (NWOAS-J274, 2026-11-27) — D3D12: Godot 4.7이 시작하면 장치가 제거되는 문제 (판 2788, 차례 1)

결론: **원인은 코드로 확정했습니다. Godot의 D3D12 할당기(D3D12MA)가 기본 3D 텍스처(4×4×4, `R8G8B8A8_TYPELESS`)를 힙 안에 배치(placed)했는데, 우리 UMD의 3D 텍스처 생성 함수가 힙 설명이 없으면 영수증 없이 `E_NOTIMPL`을 돌려주었고, 런타임은 배치 자원 생성이 실패하면 장치를 제거합니다.** 1D 텍스처도 같은 모양이었습니다. 2788은 배치 1D·3D 텍스처를 배치 2D 텍스처(C36)처럼 자기 소유 텍스처로 받아들이고, 장치를 제거시키는 모든 자리에 `reject-d3d12-device-error` 영수증을, 실패하는 HRESULT DDI마다 `reject-d3d12-ddi-failure`를, 자원 생성 실패마다 `reject-d3d12-create-resource`를 남깁니다. 16384×16384 렌더 타깃은 표시 계약(최대 8192)으로 보내지 않고 일반 텍스처로 만들어, 풀이 받으면 만들어지고 못 받으면 그 생성만 `E_OUTOFMEMORY`로 실패합니다 [가설: 런타임이 그때 장치를 남긴다는 것은 실기 G6(`--oom-rt`)가 처음 확인]. 새 시험 프로그램 `nwd3d12_godotinit`(Godot 시작 순서 재현, 33단계)은 VM의 WARP에서 arm64·x64 모두 33/33 PASS입니다. **Godot가 이 판에서 끝까지 도는지는 모릅니다: 3D 텍스처 다음에 Godot가 부르는 것들(셰이더·PSO·그리기)은 실기에서 처음 지나갑니다.** [빌드만, 실기 전]

### A. 2786 실기 추적의 값 풀이 (코드로 확정)

`runs/D4-godot-trace-read-20261127-085614.txt`의 던지기 직전 줄들:

| 줄 | 칸 (`qpc=` 뒤, 0부터) | 값 | 뜻 | 근거 (2787 트리 = 이번 작업 전) |
|---|---|---|---|---|
| `measure-d3d12-volume-query-input` | 0 | 4 | `D3D12DDI_RT_TEXTURE3D` | `agx_d3d12_ddi.cpp` 1949~1953(2787), WDK `d3d12umddi.h` `D3D12DDI_RESOURCE_TYPE` |
| | 1·2 / 3 / 4 / 5 | 4·0 / 4 / 4 / 1 | 너비 / 높이 / 깊이 / 밉 = 4×4×4, 밉 1 | |
| | 6 | 0x1b = 27 | `DXGI_FORMAT_R8G8B8A8_TYPELESS` (Godot는 모든 텍스처를 형식 가족(`family`)으로 만듦: `rendering_device_driver_d3d12.cpp` 1280) | |
| | 7·8 / 9 | 1·0 / 0 | 표본 1, 품질 0 / 배치 `UNDEFINED` | |
| | 10 | 0x10 | 자원 플래그 `D3D12DDI_RESOURCE_FLAG_0003_SHADER_RESOURCE` | `d3d12umddi.h` 378 |
| | 11·12 | 0x10000·0 | 정렬 제한 64 KiB | |
| `measure-d3d12-volume-query-output` | 0 / 1·2 / 3 / 4 | 0 / 0x10000 / 2 또는 6 / **0x115** | 거절 없음 / 크기 64 KiB / 패턴 칸 수(0003 질의 2, 0022 질의 6) / **우리가 고른 배치 = 0x100 + 0x15** | `agx_d3d12_ddi.cpp` 1889(2787) `0x100u+selection.Layout` |
| `measure-d3d12-heap-sizes` | 0~4 / 5 / 6 / 7 / 8 | 0 / 1 / 4 / 4 / 0x115 | **힙 설명 없음** / 자원 있음 / 3D / 너비 4 / 배치 0x115(위 질의의 답) | `HeapAndResourceReceipt` 2014~2023(2787) |
| `measure-d3d12-create-heap-resource` | 9 | **2** | 힙 핸들 없음(1의 자리 0), 자원 핸들 있음(2) = **배치 자원(`CreatePlacedResource`)** | 2534~2535(2787) |

즉 과제 문서의 "플래그 0x115"는 자원 플래그가 아니라 배치(`Layout`) 칸이고, 그 값은 우리 UMD가 할당 정보 질의에 답한 배치 그대로입니다. 형식 0x1b·4×4×4·플래그 0x10은 Godot의 기본 3D 텍스처(`servers/rendering/renderer_rd/storage_rd/texture_storage.cpp` 372~417: `DEFAULT_RD_TEXTURE_3D_BLACK/TRANSPARENT/WHITE`, `R8G8B8A8_UNORM`, 깊이 4)와 같습니다. 그 앞의 2D·깊이·큐브·큐브 배열 13개(`measure-d3d12-committed-texture` 13줄 = 2D 5 + D16 깊이 1 + 2D UINT 1 + 큐브 배열 3 + 큐브 3)는 만들어졌고, 3D가 첫 실패입니다.

실패한 자리 (2787 트리):

| 단계 | 코드 | 결과 |
|---|---|---|
| 런타임 → `CreateHeapAndResource`(힙 설명 NULL, 힙 핸들 NULL, 자원 3D) | `agx_d3d12_ddi.cpp` 2527~2601 | 2D만 배치 갈래가 있음(2608~2611 `placed`, `own_heap`); 3D는 2600에서 `CreateVolumeResource`로 |
| `CreateVolumeResource` | 2400 `if(!device \|\| !heap_arg \|\| !heap \|\| ...) return E_NOTIMPL;` | **영수증 없이 `E_NOTIMPL`** |
| 런타임 | 배치 자원 생성이 실패하면 장치 제거 (D3D12Core가 `0x887a0005`를 던짐: `reject-cxx-throw`, 스택 `D3D12Core`·`d3d12.dll`) | Godot `CreateResource failed with error 0x887a0005` 뒤 모든 생성이 실패, 종료 |

`CreateLineResource`(1D, 2373)도 같은 첫 줄이었습니다. 런타임이 "배치 자원 실패 = 장치 제거"로 다루는 것은 이 추적이 보여 주는 관찰입니다(`E_NOTIMPL` 직후 다른 줄 없이 `0x887a0005`) [사실: 이 한 번의 추적; 런타임 내부 코드는 보지 못함].

### B. 고친 것 (`P54-driver.diff`, 바탕 2787 = 커밋 777bb6a의 `drivers/`)

| 파일:줄 (이번 트리) | 바꾼 것 |
|---|---|
| `d3d12/agx_d3d12_ddi.cpp` 2495~2561 `CreateLineResource`·`CreateVolumeResource` | 힙 설명이 NULL(배치)이면 힙 검사(CPU 페이지·힙 플래그·정렬·크기)를 건너뜀. 커밋 자원의 검사는 그대로 |
| 같은 파일 2731~2743 | 힙 설명이 없고 `ReuseBufferGPUVA`가 부모 힙의 자원을 가리키는 1D·3D 텍스처는 자원 안의 `own_heap`으로 만듦(배치 2D의 C36과 같은 방식: 부모 힙 메모리를 나눠 쓰지 않고 자기 텍스처를 가짐. 별칭(aliasing) 내용은 D3D12에서도 지우기·복사 전까지 정의되지 않음). 파괴는 기존 `DestroyHeapAndResource`(3003~3013)의 `own_heap` 갈래가 함 |
| 같은 파일 2771~2779 (`presentable`) | 너비·높이가 8192 이하일 때만 표시 계약(`AgxD3d12OwnerCreatePresentationTexture` → D3D10/11의 `AdmissionUmdCreateResource`, 주 화면 서술 `umd.c` 180~203은 8192 초과를 거절)으로 보냄. 그보다 크면 일반 소유자 텍스처(`AgxD3d12OwnerCreateTexture2D`) — 과제 C |
| 같은 파일 2867~2929 `CreateHeapAndResource`(새 겉 함수, 본문은 `CreateHeapAndResourceBody`) | ⑴ 만드는 동안 이 스레드에서 소유자 런타임 장치가 보고하는 `E_OUTOFMEMORY`(`OwnerError`)를 잡아 둠(다른 오류, 예컨대 `umd.c` 921이 같은 콜백으로 넘기는 장치 제거는 곧바로 런타임에 감)(`t_owner_error_capture`, 2164~2190): 표시 계약 등 D3D10/11 쪽 경로는 생성 실패를 오류 콜백 `E_OUTOFMEMORY`로 알리는데(`umd.c` 865·870 등, P32), D3D12에서 그 콜백은 장치 제거입니다. 생성이 성공했는데 잡힌 오류가 있으면 끝난 뒤 예전처럼 런타임에 넘김. 런타임이 커밋 자원의 `E_OUTOFMEMORY`를 장치 제거 없이 앱에 돌려준다는 것은 [가설]입니다: DDI 계약(생성은 `E_OUTOFMEMORY`만 실패로 돌려줌)과, BO 거절이 깨끗하면 "그 생성만 실패하고 런타임은 `E_OUTOFMEMORY`를 알리며 장치는 계속 일한다"는 앞선 기록(EXP1265-C, `mesa/winsys/agx_win32_asahi_bo.c` 533~536의 주석; 어느 API의 실기였는지는 주석에 없음)에 기댑니다. 시험 `oom-rt`(선택, 실기 전용)가 가릅니다. ⑵ 실패하면 `reject-d3d12-create-resource` {종류(0 힙, 1 커밋, 2 배치, 3 예약), hr, 잡힌 오류, 형, 너비, 높이, 깊이, 밉, 형식, 표본, 플래그, 배치, 힙 플래그, CPU 페이지, 힙 크기>>16, 잡힌 오류의 호출 자리}. ⑶ 배치 자원은 hr 그대로 + `reject-d3d12-device-error` 자리 50. 힙·커밋·예약 자원은 `E_OUTOFMEMORY`(생성 DDI가 돌려줄 수 있는 실패; 본문의 `E_NOTIMPL`·`E_INVALIDARG`가 그대로 가지 않게) |
| 같은 파일 66~138 | `reject-d3d12-device-error` {자리, hr, a, b, c, 호출 자리(이미지 안 위치), 몇 번째} 와 `reject-d3d12-ddi-failure` {표 종류, 멤버 위치, 표 크기, hr, 진입점(이미지 안 위치), 몇 번째}. `device-error`는 자리마다, `ddi-failure`는 표 멤버마다(64칸), `replay-list-error`는 따로 세어 처음 64줄은 모두, 그 뒤는 128·256·…번째만(목록 거절이 많아도 뒤의 장치 제거 줄이 빠지지 않게) |
| 같은 파일 `Rejected<>`(177~208), `ReportRejectedDeviceError` 891, `ReportRejectedQueueError` 3852, `ListErrorAt`·`ListError`·`ReportRejectedListError` 4461~4480, 오류를 넘기던 24곳 | 오류를 런타임에 넘기는 모든 자리가 자리 번호와 값을 함께 냄(아래 표). 재생 중인 목록의 오류(런타임에 가지 않음)는 `reject-d3d12-replay-list-error` |
| 같은 파일 `OwnerError` 2175 | 소유자 오류는 자리 30 + 마지막 `runtime-set-error`의 호출 자리 |
| 같은 파일 `ExecuteCommandLists` 7592 | 재생·제출 실패는 자리 31 {목록 수, 명령 수} |
| 같은 파일 210~238 `GuardTable`·`Guarded<>`·`AGX_ASSIGN` | 장치·큐·목록 표의 HRESULT DDI는 모두 감싼 진입점으로 나감: 실패하면 `reject-d3d12-ddi-failure`. 어댑터 표와 HRESULT가 아닌 DDI는 그대로. DXGI 표(`D3D12DDI_TABLE_TYPE_DXGI`)는 이 UMD가 채우지 않고(`FillDDITable`의 `default`), D3D12의 Present는 목록 표의 `pfnPresent`(VOID)이며 거절은 `ListError`(자리 40)로 나옵니다. (첫 두 빌드 시도는 "감싸지 않음" 표시로 0을 썼는데 `D3D12DDI_TABLE_TYPE_DEVICE_CORE`가 0이어서 장치 표가 하나도 감싸지지 않았고, `DdiFailureReceipt`가 쓰이지 않아 `C4505`(/WX)로 9단계에서 멈춤 → 표 종류 + 1로 고침. 영수증의 표 종류 칸은 원래 값) |
| `render-admission/umd/src/umd_runtime_device.c` 522~534, `umd_internal.h` 479 | `AdmissionUmdSetError`가 마지막 호출 자리를 기억하고 `AdmissionUmdLastSetErrorCaller()`로 내줌(기록만, D3D10/11 동작 같음) |

`reject-d3d12-device-error`의 자리 번호 (`AgxDeviceErrorSite`, `agx_d3d12_ddi.cpp` 81~107):

| 자리 | 언제 | a / b / c | 런타임에 가는 것 |
|---|---|---|---|
| 1 / 2 / 3 | 장치 / 큐 / 목록 표의 미구현 DDI(`AGX_REJECT`) | 표 종류 / 멤버 위치 / 핸들 없음 1 | `pfnSetErrorCb`(1·2), `pfnSetCommandListErrorCb`(3) |
| 10 | 셰이더 코드가 없거나 2 DWORD 미만 | DWORD 수 | `pfnSetErrorCb` |
| 11 | 스트림 출력 GS 인자 없음 | | 〃 |
| 12 | R1 셰이더 라이브러리 참조 거절 | | 〃 |
| 13 | 블렌드·깊이·래스터 상태에 설명 없음 | 종류 | 〃 |
| 14 / 15 / 16 / 18 | R1 블렌드 / R1 깊이 / R1 래스터 / 0025 깊이 투영 | 1 설명 없음, 2 라이브러리, 3 투영 | 〃 |
| 17 | 입력 배치 | 1 0003 인자, 2 0010 인자, 3 0010 라이브러리 | 〃 |
| 20 / 21 | `UpdateTileMappings` / `CopyTileMappings` 실패 | 영역 수, 범위 수 / 타일 수 | 〃 |
| 22 | `ExecuteCommandLists` 인자(1 큐, 2 다른 장치의 목록) | 1·2 / 목록 수 또는 순번 | 〃 |
| 30 | 소유자의 런타임 장치가 보고한 오류(D3D10/11 쪽 공유 코드) | 마지막 `runtime-set-error` 호출 자리 | 〃 |
| 31 | 목록 재생 또는 GPU 제출 실패 | 목록 수 / 명령 수 | 〃 |
| 40 | 기록된 명령 거절(`ListError` 32곳) — 호출 자리가 어느 명령인지 말함 | | `pfnSetCommandListErrorCb` |
| 41~45 | `OMSetDepthBounds`(≠[0,1]) / `SetSamplePositions` / 보호 세션 / `RSSetShadingRate`(≠1x1) / 셰이딩 비율 이미지 | 41~45마다 위 표의 값 | 〃 |
| 50 | 배치 자원 생성 실패 | 형 / 너비 \| 높이<<16 / 깊이 \| 형식<<16, 여섯째 칸 = 배치 | 런타임이 장치 제거 |

호출 자리·진입점 값은 이 판 DLL 안의 위치(이미지 기준 오프셋)입니다. 이 판의 PDB나 `dumpbin /disasm`으로 함수를 찾습니다. 판이 바뀌면 값도 바뀝니다.

### C. Godot가 시작 때 요구하는 것과 우리 UMD (Godot 4.7.2-stable 공식 소스를 받아 읽음)

| Godot가 쓰는 것 (Godot 소스) | 2787 UMD | 2788 |
|---|---|---|
| 배치 3D 텍스처: 기본 3D 텍스처 셋(`texture_storage.cpp` 372~417), D3D12MA가 `ALLOW_ONLY_NON_RT_DS_TEXTURES` 힙에 배치(`rendering_device_driver_d3d12.cpp` 1361~1404) | **거절(영수증 없음) → 장치 제거 = 이번 실패** | 받아들임(B) |
| 배치 1D 텍스처 | 같은 거절 | 받아들임 |
| 배치 2D·2D 배열·큐브·큐브 배열·D16 깊이(typeless + DSV)·밉 | 받아들임(C36, 2786 추적에서 13개 만들어짐) | 그대로 |
| 모든 텍스처가 형식 가족(typeless) + 형식이 있는 뷰(1280, SRV 1407~) | `FormatTranslate`(Mesa 9aa1215f `src/gallium/frontends/d3d10umd/Format.cpp` 165~199): typeless → UNORM 저장, 깊이 typeless → DS 플래그면 Z 형식. 2D·3D SRV/RTV/UAV는 뷰 형식을 따름(`agx_d3d12_ddi.cpp` UAV 3284·3295, RTV 3349~3365, SRV 3433·3446·3473) | 그대로. 1D 뷰는 자원 형식과 다르면 빈 칸(UAV 3274~3283, SRV 3420~3432의 reason 6) — Godot 시작 때 1D는 없음 |
| `R16G16B16A16_TYPELESS`(RGBA16F 렌더 버퍼), `R11G11B10_FLOAT`, `R32_TYPELESS`·`R24G8_TYPELESS` 깊이 | 저장 형식 `R16G16B16A16_UNORM`, `R11G11B10_FLOAT`, `Z32_FLOAT`, `Z24_UNORM_S8_UINT`(Format.cpp 182, 228, 193, 195) | 그대로 [가설: UNORM 저장에 FLOAT 렌더 타깃 뷰가 맞게 그려지는지는 실기에서 처음] |
| BC1·BC3·BC7 typeless | DXT·BPTC 형식(Format.cpp 170~175, 380), 4×4 블록 계산(`mesa/winsys/agx_d3d12_windows.cpp` 1909~1932) | 그대로 |
| MSAA(설정했을 때) | 2·4x, 밉 1(`TextureBytes` 2014~2025) | 그대로; 8x는 이제 `E_OUTOFMEMORY` |
| UAV 텍스처의 `ALLOW_SHADER_ATOMICS` 힙 플래그(1369) | DDI 힙 플래그(`d3d12umddi.h` 306~315)에는 대응 칸이 없음 | 시험 `heaps`의 `uav_atomics`로 실기 확인 |
| 16384² 렌더 타깃(A4 시험) | 표시 계약으로 가서 장치 제거 | 일반 텍스처(과제 C) |
| 루트 시그니처 1.1(셰이더 컨테이너 안의 직렬화본, 3331~3339) | `CreateRootSignature0013`(8086~)이 1.0으로 투영 | 그대로 |
| 셰이더 보이는 디스크립터 힙 65536·1024(`project_settings.cpp` 1833~1836) | CBV/SRV/UAV 칸 160 B(3120) = 10 MiB | 그대로 |
| `CreateCommandList`(2580; `CreateCommandList1`은 쓰지 않음) | 있음 | 시험 `list1`도 확인 |
| Enhanced barriers(OPTIONS12, 6216~6219) | 협상 인터페이스 0076에서 런타임이 알리는 값 [미확인: 시험 `caps`의 `enhanced_barriers`] — FALSE면 Godot는 `ResourceBarrier` 경로 | 시험이 찍음 |
| Relaxed casting | Godot가 스스로 끔(6258) | — |
| GPU 업로드 힙(`IsGPUUploadHeapSupported`, 6317) | 알리지 않음 [가설] → UPLOAD 힙 | — |
| `ExecuteIndirect`(개수 버퍼 포함, 4900~4940) | C14/C31(6360~, 개수 버퍼 6794) | 그대로 |
| 타임스탬프 질의(5585~5645) | `CreateQueryHeap`(4762) 종류 ≤ 파이프라인 통계 | 그대로 |
| `DiscardResource`, `ClearUnorderedAccessView*`, `ResolveSubresource`, `CopyTextureRegion`(3D 포함) | 있음(4831, 4746, 4596, C21 부피 복사) | 그대로 |
| 빈 RTV(R8_UINT, 자원 없음, `_initialize_frames` 6343~6365) | 빈 칸(`measure-d3d12-rtv` reason 1 = 2786 추적의 유일한 실패 hr 줄), `OMSetRenderTargets`는 빈 칸을 건너뜀(5224~5247) | 그대로 |
| `OMSetDepthBounds`, `RSSetShadingRate` | 우리 caps가 지원 안 함으로 알려 Godot가 부르지 않음(부르는 곳 4354·4828, 지원 판단 6176~6179·6202~6214) | 부르면 자리 41·44 |
| SM 6.0 이상, `TypedUAVLoadAdditionalFormats`(6154, 6166) | SM 6.5, 있음 — 2786에서 Godot가 자원 생성 단계까지 감 | 그대로 |
| 셰이더(DXIL, Godot의 NIR→DXIL)·PSO 스트림(`ID3D12Device2::CreatePipelineState`, 5347~5355) | 2786에서는 3D 텍스처에서 멈춰 한 번도 지나지 않음 | **실기에서 처음** — 실패하면 `reject-d3d12-ddi-failure`·`device-error`가 자리를 말함 |

### D. 새 시험 프로그램 `nwoas-tests/p54-d3d12-godotinit/` (ARM64·x64)

| 단계 | 하는 일 |
|---|---|
| `caps` | 기능 수준, SM, OPTIONS(형식 있는 UAV 읽기, 바인딩·타일·힙 단계), OPTIONS1 웨이브, OPTIONS12 Enhanced barriers·relaxed casting, 루트 시그니처 1.1을 찍음. PASS = FL ≥ 11_0이고 `TypedUAVLoadAdditionalFormats`(Godot가 요구) |
| `queue`, `heaps` | 직접 큐·할당기·목록·펜스; DEFAULT 힙 넷: 텍스처 16 MiB(`ALLOW_ONLY_NON_RT_DS_TEXTURES`), RT/DS 32 MiB, UAV 텍스처 4 MiB(+ `ALLOW_SHADER_ATOMICS`, Godot 1369), MSAA 8 MiB(4 MiB 정렬) |
| `placed-*` 19개 | Godot 기본 텍스처(2D 4×4 RGBA8 typeless, D16 깊이, 2D UINT, 큐브 배열, 큐브, **3D 4×4×4**, 2D 배열, 2D 배열 깊이)와 렌더러가 다음에 만드는 것(밉 7단 2D, BC1·BC3·BC7, R11G11B10·RGBA16F 렌더 타깃, D32·D24S8 깊이, 1D, UAV 3D 8×8×8 R32 typeless, RGBA8 렌더 타깃). D3D12MA처럼 4 KiB 정렬을 먼저 묻고(장치가 그 정렬로 답할 때만 씀), `GetResourceAllocationInfo` 뒤 `CreatePlacedResource`, 처음 상태 `COPY_DEST`, 렌더 타깃·깊이는 지우기 값 |
| `committed-3d`, `reserved-2d` | 커밋 3D(대조), 예약 2D(타일 자원을 알릴 때) |
| `views` | 셰이더 보이는 CBV/SRV/UAV 65536칸·샘플러 1024칸 힙, typeless 자원의 형식 있는 SRV 14개(UNORM·SRGB·큐브·큐브 배열·3D·2D 배열·R16_UNORM·BC1·1D·RGBA16F·R32_FLOAT·R24_UNORM_X8·밉·BC7 SRGB), 3D UAV, Godot의 빈 RTV(R8_UINT, 자원 없음), RTV 3개, DSV 3개 |
| `copy-3d`, `copy-2d` | 업로드 버퍼 → 배치 3D(4×4×4 텍셀 모두 다른 값) → 리드백 버퍼, 전부 비교; 2D와 큐브 면 3도 |
| `draw` | 루트 시그니처 1.1(SRV 표 + 정적 점 샘플러 + 루트 상수 4개), SM 5.1 셰이더, PSO는 Godot처럼 파이프라인 상태 스트림(`ID3D12Device2::CreatePipelineState`, Godot 5347~5355; 줄에 `pso=stream`), 화면 전체 삼각형이 3D 텍스처를 z 조각마다 샘플링해 배치 RGBA8 렌더 타깃에 씀, 4번 읽어 16텍셀씩 비교 |
| `compute` | `cs_5_1`이 `RWTexture3D<float>`(R32 typeless 배치 부피의 R32_FLOAT UAV)에 x + 10y + 100z, 읽어 512텍셀 비교 |
| `list1` | `ID3D12Device4::CreateCommandList1` |
| `big-rt` | 커밋 16384×16384 RGBA8 렌더 타깃: `S_OK` 또는 `E_OUTOFMEMORY`면 PASS, 장치는 남아 있어야 함(과제 C) |
| `placed-msaa4-rgba8`, `msaa4-clear` | 4x RGBA8 렌더 타깃 배치·지우기(4x를 알리지 않으면 건너뜀). VM의 Parallels D3D12 드라이버가 이 배치에서 장치를 잃어서, 앞 단계를 가리지 않게 뒤에 둠 |
| `oom-rt` (선택, `--oom-rt`) | 실기 전용, 따로 한 번, 다른 시험 뒤에: 커밋 16384² RGBA8 렌더 타깃(1 GiB)을 최대 12개 쥐며 첫 거절까지. 거절은 `E_OUTOFMEMORY`이고 그때 장치가 남아 있어야 하며, 모두 놓은 뒤 작은 렌더 타깃을 만들어 지우기까지 돼야 PASS(`big-rt`는 1 GiB 하나가 들어가면 거절 갈래를 지나지 않으므로). 잠깐 GPU 풀을 채움. VM에서는 돌리지 않음(WARP가 VM 메모리 12 GiB를 잡게 되어서) |

단계마다 `GetDeviceRemovedReason`을 찍고, 장치가 제거되면 그 단계부터 FAIL입니다. 마지막 줄 `NWGI summary passed=N failed=M removed=0x… result=PASS|FAIL`. 감시 스레드가 `--timeout`초(기본 120) 뒤 `NWGI hung=1`로 끝냄.

새 파일: `build-p54.sh`(build-p53.sh 바탕, PACKAGE_BUILD 2788, 실행 이름 `j274p54-<시각>`, 16단계 추가), `agx-build-p54/16-d3d12-godotinit-p54.ps1`(15-d3d11-probe-p49의 사본, 새 시험 프로그램을 결과물 폴더 맨 위에).

### D3D 경로와 다른 경로에 주는 영향

| 바뀐 것 | 영향 |
|---|---|
| D3D12 UMD 동작 | 배치 1D·3D 텍스처를 받아들임(전에는 장치 제거). 8192보다 큰 커밋 렌더 타깃은 표시 계약 대신 일반 텍스처(전에는 장치 제거). 힙·커밋·예약 자원 생성이 실패하면 `E_OUTOFMEMORY`(전에는 `E_NOTIMPL`·`E_INVALIDARG`가 그대로 감). 만드는 동안 소유자 쪽 공유 코드가 콜백으로 알린 `E_OUTOFMEMORY`는 그 생성의 실패로(전에는 장치 제거; 다른 오류는 예전처럼 곧바로 장치 제거). 그 밖에는 영수증만 |
| HRESULT DDI 감싸기 | 진입점 한 번의 함수 호출이 더해짐. 동작은 같음 |
| `umd_runtime_device.c` | D3D10/11과 ICD에도 들어가는 공유 코드: `AdmissionUmdSetError`가 호출 자리를 전역 하나에 적을 뿐. D3D10/11 동작은 같음 |
| KMD | 바뀌지 않음(`drivers/apple-agx/render-admission/src` 차이 없음) |
| ICD | 소스 차이는 공유 `umd_runtime_device.c`의 위 한 줄뿐. 크기 18,405,888 → 18,406,400 B |

### 빌드 기록

`build-p54.sh`를 처음부터 한 번(실행 이름 `j274p54-11271040`, 2026-11-27 10:40~10:50): 16단계 모두 rc=0, prlctl 재시도 없음. DriverVer 30.0.2788.0, KMD 빌드 `warning C` 92 · `error C` 0(2787과 같음), STAMPINF/INF2CAT/SIGN 0, `Package versions coherent: 30.0.2788.0`, INFVERIF_RC 1627·`ERROR(1322)` 넷(2787과 같음). ICD `screen=78 context=148`·`COMPILE_PASS 26 warnings=69`·`LINK_PASS`·`PE AA64`·`EXPORTS_DRV 19/19`·내보내기 51개(2787과 같음). UMD 셋(ARM64·x64·x86)에 `reject-d3d12-device-error`, `-ddi-failure`, `-create-resource`, `-replay-list-error` 문자열이 있음(`strings`), ARM64 링크 맵(`symbols/AppleAgxRenderAdmissionUmd.map`)에 `Guarded` 진입점 119개와 `DdiFailureReceipt`·`DeviceErrorReceipt`·`CreateHeapAndResourceBody`가 있음. 결과물 `vm-share/media/nwoas/out/j274-full-20261127-1040-p54`(맨 위에 `nwd3d12_godotinit-arm64/x64.exe`, `nwgl_probe.exe`, `nwd3d11_copy-arm64/x64.exe`; `symbols/`에 PDB와 x64·ARM64 UMD 링크 맵), 단계 기록 `build-logs/p54-20261127-1040-p54-step*.log`, 전체 출력 `build-logs/p54-full-run-attempt5.txt`.

| 파일 | 바이트 | sha256 |
|---|---|---|
| AppleAgxOpenGL64.dll (ARM64 ICD) | 18406400 | `8bb0bbc72f2401402feba894df5bb2abdd25d4e21d380310bb668f149460bffd` |
| AppleAgxRenderAdmission.sys | 654096 | `028b6a396dbbe147708c86c7bffccdd40038e1a257a9d6a836aff973e8941a26` |
| AppleAgxRenderAdmissionUmd.dll (ARM64X 전달) | 14848 | `cc9f5c652e560f5b7cee55079dee7037e8815fe7300ce035e8a407d542fca5fd` |
| AppleAgxRenderAdmissionUmdArm64.dll | 13539840 | `1d515a340a979d21745463f75fe6b4edea1c16a65e15310286496a4601e9b950` |
| AppleAgxRenderAdmissionUmdX64.dll | 14108160 | `d6c16ad3185dd6832ff4d39af0a02026a57a48bd673acde65623c50c59ca4986` |
| AppleAgxRenderAdmissionUmd32.dll (x86) | 13751808 | `60044af42ab868f6da55f3d91efd684bd6abef870a48490a70e194c1007c439d` |
| AppleAgxRenderAdmission.arm64xwow.inf | 5824 | `9c390a0e81e5674c1ab55e07478b00663d816b1f13bd2bc263d4c4ae36e229aa` |
| appleagxrenderadmission.cat | 5101 | `9e3b8b8aacb600dc67a87cf3b0da4835b0fb721d849a8e17ce0ce0e9a6ca2f68` |
| nwd3d12_godotinit-arm64.exe (P54 시험 프로그램, 결과물 폴더 맨 위, 패키지 밖) | 168448 | `0c1ad87e5e62ddd29531ed68d6cf618230c286c9bd4c60f931e444d14cc57e3f` |
| nwd3d12_godotinit-x64.exe | 171520 | `1b27a9a2c94c3385417e33d7f42c464dc5a4f98f517cf54053cbb9c270e73659` |
| nwgl_probe.exe (P53 시험 프로그램, 소스 그대로 다시 빌드) | 292352 | `4a5c09d3c6f0073810bdbd61b067db16822457ea140a0112615de8cee8874c1a` |
| nwd3d11_copy-arm64.exe (P49) | 165376 | `5af6aac44dc5a40756d9652f88df7e43ed1bc804753600ff3e47c5865f146ae3` |
| nwd3d11_copy-x64.exe (P49) | 179712 | `0e9d076228122bd3ee8615e4eb6c6fbea8f8271f8afa06c3fbdad14d47360839` |

D3D UMD 셋은 2787보다 ARM64 +10,240, x64 +8,704, x86 +7,168 B입니다(새 영수증과 감싼 진입점).

앞선 시도(실기에 쓰지 마십시오; 기록으로 남김):

| 시도 | 결과 | 기록 |
|---|---|---|
| 1 (`j274p54-11270955`) | 9단계(ARM64 UMD)에서 멈춤: `C4505` `DdiFailureReceipt` 쓰이지 않음(/WX). 장치 표 종류가 0이라 감싸기가 꺼져 있었음 | `build-logs/p54-full-run.txt`, VM `C:\agx\driver-build-20261127-0955-p54.log` |
| 컴파일만 확인(`cc1`) | 소스·목록·9단계만 다시 돌렸으나 앞 실행의 런타임 클로저가 새 소스 목록과 맞지 않아 9단계가 provenance 검사에서 멈춤(빌드 방법상 정상) | `build-logs/p54-compilecheck-20261127-cc1-p54-*.log` |
| 2 (`j274p54-11271005`) | 1과 같은 `C4505`(두 단계 템플릿으로 바꿨지만 원인은 표 종류 0) | `build-logs/p54-full-run-attempt2.txt` |
| 3 (`j274p54-11271012`) | 16단계 모두 rc=0. 영수증 한도가 모든 자리에 하나였고 소유자 오류를 종류 없이 잡아 두던 판, 시험 프로그램은 MSAA 배치가 중간에 있던 판(32단계) | `out/j274-full-20261127-1012-p54`, `build-logs/p54-full-run-attempt3.txt`, `p54-probe-vm-warp-attempt3.txt` |
| 4 (`j274p54-11271023`) | 16단계 모두 rc=0. 드라이버는 3과 같음, 시험 프로그램 33단계(MSAA를 뒤로) | `out/j274-full-20261127-1023-p54`, `build-logs/p54-full-run-attempt4.txt`, `p54-probe-vm-warp-attempt4.txt` |

### 시험 프로그램 (VM에서 돈 것만 확인)

패키지의 `nwd3d12_godotinit-arm64/x64.exe`를 VM의 로그인 사용자 세션에서(전문 `build-logs/p54-probe-vm-warp.txt`):

| 실행 | 결과 |
|---|---|
| arm64 `--warp` | `passed=33 failed=0 removed=0x00000000 result=PASS` (`draw`의 `pso=stream`) |
| x64 `--warp` | `passed=33 failed=0 removed=0x00000000 result=PASS` |
| arm64·x64 VM 기본 어댑터(Parallels D3D12, 우리 드라이버 아님; FL 11_1, SM 5.1, 힙 단계 1) | `passed=31 failed=2`: `placed-msaa4-rgba8`에서 Parallels 드라이버가 장치를 잃음(`0x887a0005` → `0x887a0020`), 나머지 31단계는 PASS. `--oom-rt`는 VM에서 돌리지 않음 |

WARP에서 `caps`: FL 12_1, SM 6.6, 바인딩 3·타일 3·힙 2단계, Enhanced barriers 1, relaxed casting 1. **VM에는 우리 드라이버가 없으므로 이 실행은 시험 프로그램이 맞게 짜였다는 확인일 뿐이고, 2788 UMD의 새 코드(배치 1D·3D, 8192 넘는 렌더 타깃, 영수증, 감싼 진입점, 오류 잡아 두기)는 한 번도 돌지 않았습니다.** 실기가 처음 돌립니다. 개발 중 VM 폴더 `C:\agx\p54-godotinit-dev`, `-dev2`, `-dev3`는 출력을 `build-logs/p54-probe-vm-dev-warp.txt`·`p54-probe-vm-dev2-runs.txt`·`p54-probe-vm-dev3-runs.txt`에 옮긴 뒤 지웠습니다(이번에 만든 빌드 중간물).

### 아직 모르는 것 (실기에서 가를 것, `P54-HW-REQUEST.md`)

- Godot가 3D 텍스처 다음 단계(셰이더 컨테이너의 DXIL·루트 시그니처, PSO 스트림, 첫 프레임 그리기)를 지나는지. 2786에서는 한 번도 그 단계에 가지 않았습니다. 막히면 `reject-d3d12-device-error`·`-ddi-failure`·`-create-resource` 줄이 자리를 말합니다.
- 우리 장치에서 `caps`가 알리는 Enhanced barriers 값(1이면 Godot는 `CreateResource3`·`Barrier` 경로로 갑니다. 그 DDI는 협상 인터페이스 0076에 없으므로 [가설] 0이 나와야 함).
- typeless로 만든 RGBA16F 렌더 버퍼(저장 `R16G16B16A16_UNORM`)에 FLOAT 뷰로 그린 결과가 맞는지 [가설: Mesa d3d10umd와 같은 방식이라 맞을 것].
- 16384² 렌더 타깃이 풀(승인 한도 3,840 MiB)에 들어가는지, 아니면 `E_OUTOFMEMORY`인지(둘 다 과제 C를 채움).
- x64(에뮬레이션)의 2786 실패(`0xC0000005`)가 같은 원인이었는지(같은 UMD 코드가 x64 DLL에도 있음).

## P54 차례 2 (판 2789) — Godot D3D12 그림이 비는 자리를 가르는 시험·영수증·스위치, 배치 1D 크기, 그리기 영수증 줄이기

결론: **Godot D3D12 그림이 배경색만 나오는 원인은 아직 확정하지 못했습니다(원인 미확정).** 코드와 2788 추적으로 갈래를 좁혔지만, 남은 갈래 가운데 어느 것인지 가를 실기 자료가 없어서 동작을 바꾸는 고침은 넣지 않았습니다(추측으로 고치지 않음). 대신 이번 판은 한 번의 실기로 그 갈래를 가르도록 세 가지를 넣었습니다.
- 시험 프로그램에 Godot와 같은 상태로 그리고 다시 읽는 단계 22개(`g-*`, `godot_stages.inc`). 단계마다 읽은 화소 값을 찍고, 그리기가 보이지 않으면 FAIL입니다.
- Godot 실행이 실제로 쓴 상태를 남기는 영수증 둘: `measure-d3d12-pso-state`(처음 64개 PSO), `measure-d3d12-draw-state`(셰이더·RTV 수·DSV 형식 조합마다 첫 그리기, 최대 64줄).
- 상태를 하나씩 바꿔 보는 진단 스위치 `APPLE_AGX_D3D12_DIAG`(기본 0 = 바꾸지 않음).

확정한 것은 두 가지이고 고쳤습니다.
- **배치 1D 텍스처의 크기(2788 G1 `placed-1d`):** 원인은 1D 배치 형식 목록이 `R32_UINT`·`R8G8B8A8_UNORM` 둘뿐이었던 것입니다(아래 B). WARP에서 `size_sane=1`, 55/55입니다.
- **추적 폭주:** 받아들인 그리기마다 한 줄씩이던 `measure-d3d12-draw`를 처음 64개와 65536번째마다로 줄였습니다(아래 C).

[빌드만, 실기 전]

### A. 그림이 비는 원인 — 지금 아는 것과 남은 갈래

2788 forward_plus 추적(`P54-HW-RESULTS.md` 2차, `apps-s282/runs/D8-godot-draw-receipts-*.txt`)에서 코드로 읽은 것:

| 관찰 | 뜻 | 근거 |
|---|---|---|
| `measure-d3d12-draw` 앞 6칸 `0 00003000 1 0 4 2` 등 | 거절 사유 0, 인덱스 12288개, 인스턴스 1, **RTV 0개**, 삼각형 목록, 16비트 인덱스 | 영수증 칸: `agx_d3d12_ddi.cpp` `RecordDraw`(2788 트리 6300) |
| RTV 0개 그리기(약 42만)의 PS 태그는 모두 `38203963` | 깊이만 쓰는 패스(그림자·깊이 선행 패스) | 같은 칸 7 |
| RTV 3개 그리기(약 5.9만, 프레임당 약 370)의 PS 태그 `eb0d061f` | Godot 불투명 색 패스: `blend_state_color_opaque = create_disabled(3)` | Godot `scene_shader_forward_clustered.cpp` 350 |
| 성능 사유 `submit ####x### dmany ca lZ zy` | 1280×720에 그리기가 100개 넘게 든 배치, 색 0 지우기, 깊이 불러오기 | 사유 문자열: `mesa/scripts/native-asahi-batch-lifecycle.py` 568~593 |
| `submit ####x### dmany cZS l- zy` | 깊이·스텐실을 지우고 많이 그리는 배치(깊이 선행 패스) | 같음 |
| `0 00000003 1 1 4 0`(프레임당 1) | 인덱스 없는 3정점 그리기 = 전체 화면 톤매핑 | |
| 캡처 색 #334d73 | 시험 장면의 배경색 Color(0.2, 0.3, 0.45)를 0~255로 그대로 옮긴 값. Godot는 3D 버퍼를 선형 값으로 지우고 톤매핑이 sRGB로 되돌리므로, **톤매핑 패스는 그려졌고 그것이 읽은 3D 버퍼에 지우기 색만 있었다**고 봅니다 [추론: 톤매핑 패스의 출력 지우기 값은 확인하지 않음] | Godot `main.gd` 배경색 |

그래서 톤매핑이 쓰는 것(DXIL 셰이더, 루트 상수, 텍스처 SRV 표, 인덱스 없는 그리기, RGBA16F 읽기)은 용의선상에서 내려갑니다. 남은 갈래는 3D 그리기만 쓰는 것이고, 갈래마다 가르는 것을 넣었습니다.

| 갈래 | 왜 의심하는가 (코드) | 가르는 것 |
|---|---|---|
| Forward+ 색 패스의 깊이 EQUAL | Godot는 깊이 선행 패스 뒤 불투명 색 패스를 **EQUAL**로 그림(`scene_shader_forward_clustered.cpp` 451~457). 두 패스는 다른 VS 변형이라 위치가 조금만 달라도 전부 탈락. 우리 쪽은 비교 함수를 그대로 넘김(`mesa/winsys/agx_d3d12_windows.cpp` 3872~3879, 4145). Mobile도 비었으므로 이것 하나로 둘 다 설명되지는 않음 | `g-prepass-equal`, DIAG `0x2` |
| 역방향 깊이(지우기 0, GREATER_EQUAL) | Godot 깊이 기본 비교(같은 파일 359) | `g-depth-reverse-d32/-d24s8/-d32s8`, `g-mobile`, DIAG `0x1` |
| 깊이 형식 | Forward+는 D32S8, Mobile은 D24S8(`render_scene_buffers_rd.cpp` 816~817). Asahi는 Z24를 Z32F로 옮겨 다룸(Mesa `agx_pipe.c` 2496~2497 `U_TRANSFER_HELPER_Z24_IN_Z32F`) | 같은 세 단계 |
| **동적 지속 버퍼** | Godot 4.7은 장면 데이터·인스턴스 데이터를 UPLOAD 힙 버퍼에 두고 **만들 때 한 번만 Map한 채** 프레임마다 쓰며(`rendering_device_driver_d3d12.cpp` 903~911, 946~955), 루트 CBV·SRV로 `주소 + 크기 × 프레임`을 묶음(4851~4862). 톤매핑은 이것을 쓰지 않음. 우리 UMD는 CPU가 보는 힙을 사설 사본 + 쓰기 감시로 두고 **제출이 묶은(`CopyHeld`) 칸만** 제출 때 올림(`render-admission/umd/src/umd_gpuva_windows.c` 1388~1500, 1934~1990) | **`g-dynamic-persistent`**(한 번 Map, 프레임 셋, 두 프레임이 동시에 GPU에 있음) |
| 컬링·앞면 | `rast.front_ccw = desc->FrontCounterClockwise`(4161), 뷰포트 y 뒤집기(5118) | `g-cull`, DIAG `0x4` |
| 시저 | `rast.scissor = 1`, 시저는 목록 상태(`RSSetScissorRects`) | `g-viewport-scissor`, DIAG `0x10` |
| 렌더 타깃 3개, 빈 RTV | 위 표 | `g-mrt3`, `g-mrt3-null` |
| 정점 입력 | Godot는 요소마다 `TEXCOORD` + 위치 번호, 없는 속성은 기본 버퍼(`rendering_device_driver_d3d12.cpp` 1987~2003, 4991~5001) | `g-index16`, `g-index32-base`, `g-stride0`, `g-instanced`, `g-vs-structured` |
| 샘플 마스크·쓰기 마스크 | Godot `SampleMask`(5229~5231) | DIAG `0x8`, `pso-state` 칸 3·9 |
| 표 안의 CBV | Godot 균일 집합의 UBO(3503~3514) | `g-dynamic-persistent`의 표 CBV |

남는 틈: Godot의 3D 셰이더는 DXIL(SM 6)이고 시험 프로그램은 DXBC(SM 5.1)입니다. 시험 단계가 모두 PASS인데 Godot만 비면, `pso-state`·`draw-state` 영수증과 DIAG 실행이 다음 차례의 자료입니다.

### B. 배치 1D 텍스처 크기 (확정, 고침)

| 단계 | 코드 (이번 트리) | 2788에서 |
|---|---|---|
| 앱의 `GetResourceAllocationInfo`(64×1, `R8G8B8A8_TYPELESS`) | DDI `CheckResourceAllocationInfo`의 1D 갈래 `agx_d3d12_ddi.cpp` 2097~2105 → `LineLayoutInfo` 1963~1975 → `AgxD3d12QueryTexture1DArrayLayout` → `texture1d_template` | |
| `texture1d_template` | 2788까지 `format != R32_UINT && format != R8G8B8A8_UNORM`이면 거절 | typeless 형식이라 거절 → `ResourceDataSize = ~0`, 배치 `UNDEFINED` |
| 런타임 | 그 값을 64 KiB로 내림한 `0xffffffffffff0000`을 앱에 돌려주고, 그 크기의 배치를 `E_INVALIDARG`로 거절 | G1 `placed-1d size=18446744073709486080 align=65536 hr=0x80070057` |

고침: `mesa/winsys/agx_d3d12_windows.cpp` 2150~2163. 형식 목록을 없앴습니다. 같은 함수의 남은 검사(한 텍셀 4바이트 비압축, `block_bytes(physical) != 4`이면 거절)와 뒤의 단계별 길이 검사(`4ull * w`)가 이미 4바이트 텍셀을 전제로 하므로, 4바이트 형식이면 모두 같은 배치를 받습니다(typeless는 Mesa `FormatTranslate`가 UNORM 저장으로 바꿈).

남은 것: 1D 텍스처의 SRV·UAV는 뷰 형식이 자원 형식과 다르면 여전히 빈 칸입니다(`agx_d3d12_ddi.cpp` 3284~3293, 3430~3442의 reason 6). 그래서 typeless 1D는 **생성만 됩니다**. Godot 시작 때는 1D 텍스처가 없어서 이번에는 바꾸지 않았습니다.

시험 프로그램: `Place()`가 크기 0 또는 1 GiB 초과를 시험 프로그램 자신의 코드 `0xa0540001`로 거절하고, 줄에 `size_sane=0|1`을 찍습니다. 2788 실기의 1/33 실패는 이제 `size_sane=0`으로 바로 보입니다.

### C. 그리기 영수증 줄이기

`agx_d3d12_ddi.cpp` 6422~6433: 받아들인 그리기의 `measure-d3d12-draw`는 프로세스마다 처음 64개와 65536번째마다만 씁니다. 여덟째 칸이 몇 번째인지입니다(칸 수 7 → 8). 거절한 그리기는 모두 씁니다. `APPLE_AGX_D3D12_DRAW_RECEIPTS=all`이면 예전처럼 하나씩 씁니다(6328~6335). 다른 `reject-*` 줄은 바꾸지 않았습니다. 2788 Godot 추적 563,747줄 가운데 494,784줄이 이 줄이었으므로, 같은 실행이면 약 7만 줄 남짓이 남아야 합니다 [계산].

### D. 새 영수증과 진단 스위치

| 무엇 | 파일:줄 | 내용 |
|---|---|---|
| `measure-d3d12-pso-state` | `agx_d3d12_ddi.cpp` 5498~5545 (`CompileGraphics`) | 처음 64개 그래픽 PSO: PS 태그, 깊이 켬·쓰기·스텐실·깊이 자르기·앞면 CCW·컬링·채우기, 깊이 비교, 샘플 마스크, RT 수·표본·스트립 끊기, RTV0~2·DSV 형식, 쓰기 마스크·섞기, 입력 요소 수와 요소 0~3의 형식·슬롯·오프셋·인스턴스, DIAG 값 |
| `measure-d3d12-draw-state` | 같은 파일 6316~6383 | (PS 태그, RTV 수, DSV 형식) 조합마다 첫 그리기: 뷰포트, 깊이 범위, 시저, RTV0~2 형식, DSV, VB0·VB1 보폭·오프셋, 인덱스 크기·오프셋, 시작 인덱스, base vertex, 인스턴스, 정점 수, VS·PS에 실제로 묶인 CBV·SRV·UAV·샘플러 수(`ResolveRoot` 뒤) |
| `APPLE_AGX_D3D12_DIAG` | 119~126(읽기), 5498~5512(PSO), 7296(재생의 시저) | `0x1` 깊이 시험 끔, `0x2` EQUAL → GREATER_EQUAL, `0x4` 컬링 끔, `0x8` 샘플 마스크·RT 쓰기 마스크 모두 켬, `0x10` 시저 없음. 진단 전용이며 기본 0 |

칸의 뜻은 `P54-HW-REQUEST.md` 3장의 표에 있습니다.

### E. 시험 프로그램 `g-*` 단계 (`nwoas-tests/p54-d3d12-godotinit/godot_stages.inc`)

모두 64×64 렌더 타깃에 그리고 화소를 다시 읽어 비교합니다. 정점·인덱스·기본 속성·인스턴스 버퍼는 Godot(D3D12MA)처럼 `ALLOW_ONLY_BUFFERS` 힙에 배치하고 복사로 채웁니다. 렌더 타깃·깊이는 typeless로 RT/DS 힙에 배치합니다. 루트 시그니처는 1.1이고 `ALLOW_INPUT_ASSEMBLER_INPUT_LAYOUT`입니다(Godot 컨테이너 751).

| 단계 | 하는 일 | 통과 |
|---|---|---|
| `g-setup` | 힙·셰이더·루트 시그니처·버퍼 | PASS |
| `g-index16`, `g-index32-base` | 정점 버퍼 + 입력 배치, 16비트 / 32비트 인덱스(start index 6, base vertex 4) | 가운데 녹색, 모서리 지우기 색 |
| `g-stride0` | 없는 속성을 보폭 0 버퍼로(Godot 기본 버퍼) | 빨강 |
| `g-instanced` / `g-vs-structured` | 인스턴스 정점 데이터 4개 / VS의 `StructuredBuffer` 인스턴스 2개 | 사분면 넷 / 좌우 |
| `g-rgba16f`, `g-r11g11b10` | Godot 색 형식(typeless + FLOAT 뷰), 1/64 오차 | 지정 색 |
| `g-depth-less` | 지우기 1, LESS | 녹색 |
| `g-depth-reverse-d32/-d24s8/-d32s8` | 지우기 0(+스텐실), GREATER_EQUAL, 쓰기 | 녹색 |
| `g-prepass-equal` | RTV 0개 깊이 선행 패스(GREATER_EQUAL, 쓰기, D32S8) 뒤 다른 VS 변형으로 EQUAL·쓰기 없음 | 가까운 것 녹색, 먼 것 파랑 |
| `g-mobile` | D24S8 한 패스, 지우기 0, GREATER_EQUAL 쓰기 | 녹색 |
| `g-mrt3`, `g-mrt3-null` | 렌더 타깃 3개 / RTV 1·2가 빈 칸(Godot의 빈 RTV) | 각 색 |
| `g-viewport-scissor` | 뷰포트 (16,16,32,32), 시저 (20,20)-(40,40) | 안만 빨강 |
| `g-blend` | SRC_ALPHA / INV_SRC_ALPHA | 섞인 색 |
| `g-cull` | 시계 방향 + BACK(보임), CCW 앞면 + BACK(안 보임), CCW 앞면 + FRONT(보임) | 셋 다 맞음 |
| `g-tonemap` | RGBA16F에 (3, 1, .25) → 전체 화면 패스가 SRV 표로 읽어 x/(1+x) | (.75, .5, .2) |
| `g-dynamic-persistent` | UPLOAD 버퍼 한 번 Map, 프레임 k가 `k × 256`(장면 데이터)·`768 + k × 256`(인스턴스)에 써서 루트 CBV·루트 raw SRV로 묶고 표 CBV(DEFAULT 버퍼)가 위치를 더함. 프레임 0·1은 연달아 제출(1의 데이터는 0을 제출한 뒤 씀), 2는 둘이 끝난 뒤 | 빨강·녹색·파랑 |
| `g-msaa-resolve` | 4x 그리기 → 해결 | 녹색(4x를 알리지 않으면 건너뜀) |

처음 짠 판은 사각형 감기 방향을 반대로 적어 WARP에서 그리기 단계가 모두 FAIL이었습니다(`build-logs/p54t2-probe-dev-run1.txt`, `g-cull`의 `ccw-back`만 보임). D3D의 앞면은 렌더 타깃(y가 아래로)에서 시계 방향이라 인덱스를 `0,2,1,0,3,2`로 고친 뒤 모두 PASS입니다. 시험 프로그램의 오류였고 드라이버와는 상관없습니다.

### Godot 요구 표 (차례 1의 C에 더함)

| Godot가 쓰는 것 | 2788 | 2789 |
|---|---|---|
| 배치 1D 텍스처(typeless) | 할당 정보 거절 → 배치 실패 | 생성됨(B). 다른 형식의 뷰는 아직 빈 칸 = **생성만 됨** |
| 동적 지속 버퍼(UPLOAD 힙 한 번 Map, 루트 CBV·SRV, 프레임 오프셋) | 실기 미확인 | 시험 `g-dynamic-persistent` |
| Forward+ 깊이 선행 패스 + EQUAL, D32S8 | 실기 미확인 | `g-prepass-equal`, DIAG `0x2` |
| Mobile D24S8 역방향 깊이 | 실기 미확인 | `g-mobile`, `g-depth-reverse-d24s8` |
| 불투명 색 패스의 렌더 타깃 3개 | 실기 미확인 | `g-mrt3`, `g-mrt3-null` |
| 받아들인 그리기의 추적 줄 | 그리기마다 1줄 | 처음 64 + 65536번째마다 |

### 빌드 기록

`build-p54.sh`(기본 판 2789)를 처음부터 한 번(실행 이름 `j274p54-11271217`, 2026-11-27 12:17~12:28): 16단계 모두 rc=0, prlctl 재시도 없음. DriverVer 30.0.2789.0, KMD `warning C` 92 · `error C` 0, STAMPINF/INF2CAT/SIGN 0, `Package versions coherent: 30.0.2789.0`, INFVERIF_RC 1627·`ERROR(1322)` 넷(2788과 같음), ICD `screen=78 context=148`·`COMPILE_PASS 26 warnings=69`·`EXPORTS_DRV 19/19`·내보내기 51개. UMD 셋(ARM64·x64·x86)에 `measure-d3d12-pso-state`, `measure-d3d12-draw-state`, `APPLE_AGX_D3D12_DIAG`, `APPLE_AGX_D3D12_DRAW_RECEIPTS` 문자열이 있음(`strings`). 결과물 `vm-share/media/nwoas/out/j274-full-20261127-1217-p54`, 단계 기록 `build-logs/p54-20261127-1217-p54-step*.log`, 전체 출력 `build-logs/p54t2-full-run.txt`.

| 파일 | 바이트 | sha256 |
|---|---|---|
| AppleAgxOpenGL64.dll (ARM64 ICD) | 18406400 | `ad57a6518fb7a1b2fab3d155ce9ab27807168b9f2316a0ce974d91a1a4eac656` |
| AppleAgxRenderAdmission.sys | 654096 | `35cdf55ba2a81e5d311d82c97fc72328bbc0774641509b35c7ea3db1b8aab8fa` |
| AppleAgxRenderAdmissionUmd.dll (ARM64X 전달) | 14848 | `1c39f3090bdf198df4d9367693477e31a4fa07098aad0f5f8728652426e6cfa9` |
| AppleAgxRenderAdmissionUmdArm64.dll | 13541888 | `a20915d40df5ff76079ad5138c5ee12f4d39da0b9f6ad328e4353c3effbc9bcf` |
| AppleAgxRenderAdmissionUmdX64.dll | 14110208 | `b187092e213b820f551c989d2cba5349d16913b19a6e362e3ac8157433b2264c` |
| AppleAgxRenderAdmissionUmd32.dll (x86) | 13754368 | `fe9f1df19bc83106ef85033d2b1c5640caf8f29009c1199d39294bb650a7ae57` |
| AppleAgxRenderAdmission.arm64xwow.inf | 5824 | `fe842690b165b93d4dbc353120483446cd73a41af9306559a493b20b0a9dcf57` |
| appleagxrenderadmission.cat | 5101 | `dc530a5236345f3f275bb5d35bdf09ebca978220ea871058cb72761626e91154` |
| nwd3d12_godotinit-arm64.exe (결과물 폴더 맨 위, 패키지 밖) | 203264 | `0cc588262475ef1c90746f31bf970a048dad529512f224be822bf7f7f949839b` |
| nwd3d12_godotinit-x64.exe | 208896 | `a313020166fa0c28bb000bc27f278436de6d69d0d9c742872c9d53efd5bbc412` |
| nwgl_probe.exe (P53, 소스 그대로) | 292352 | `703877c609e8e60da061ed9821b12c24c5e3448317bcee29e125884b3e46678e` |
| nwd3d11_copy-arm64.exe (P49) | 165376 | `eb11cf56c9e97bfcab59f0200b735fea79624cb9a00d51d94366fe61ef192d69` |
| nwd3d11_copy-x64.exe (P49) | 179712 | `785524b2f59c9054ab3a3b81010fff2018a01085618717ab7ffe09ab39b863b1` |

`P54-driver.diff`는 바탕 2787(커밋 777bb6a의 `drivers/`) 대비 차례 1·2를 합한 차이입니다(`git diff 777bb6a -- drivers/`).

### 시험 프로그램 (VM에서 돈 것만 확인)

패키지의 시험 프로그램을 VM 로그인 사용자 세션에서 `--warp --timeout 240`으로 돌렸습니다(전문 `build-logs/p54t2-probe-vm-warp.txt`). arm64·x64 모두 `passed=55 failed=0 removed=0x00000000 result=PASS`이고, `placed-1d size_sane=1 size=4096`, `g-dynamic-persistent` 세 프레임이 모두 제 색이었습니다. **VM에는 우리 드라이버가 없으므로 이것은 시험 프로그램이 맞게 짜였다는 확인일 뿐입니다.** 2789 UMD의 새 코드(1D 형식, 영수증, 스위치)는 한 번도 돌지 않았습니다.

### VM에서 일어난 일

`build.ps1 -Hardware`(VM의 Parallels D3D12 어댑터로도 실행)를 `g-*` 단계가 든 판으로 돌리자 Parallels가 VM을 두 번 일시 중지했습니다. VM 기록(`parallels.log` 2026-11-27 12:00:09)은 `Suspend on host graphics crash`입니다. 두 번 모두 `prlctl resume`으로 다시 켰고, 그 뒤로는 WARP로만 돌렸습니다. `build.ps1` 머리 주석에 "Parallels 빌더에서는 `-Hardware`를 쓰지 말 것"을 적었습니다. 개발 중 VM 폴더 `C:\agx\p54-godotinit-dev4`, `-dev5`는 출력을 `build-logs/p54t2-probe-vm-dev4-runs.txt`·`-dev5-runs.txt`로 옮긴 뒤 지웠습니다(이번에 만든 빌드 중간물). dev4 기록에 든 `run-*-hw.txt`의 실패는 감기 방향을 고치기 전 판의 Parallels 실행입니다.

### 아직 모르는 것 (`P54-HW-REQUEST.md`)

- 실기에서 처음 FAIL인 `g-*` 단계가 무엇인지. 그것이 고칠 자리를 정합니다.
- Godot의 `pso-state`·`draw-state` 값(깊이 비교, DSV 형식, 시저, 묶인 칸 수).
- DIAG `0x1`·`0x2`·`0x4`·`0x8`·`0x10` 가운데 Godot 캡처를 4,334바이트가 아니게 만드는 값이 있는지.
- 시험 단계가 모두 PASS인데 Godot만 빈다면, DXIL 경로(Godot의 SM 6 셰이더)와 시험 프로그램(DXBC)의 차이가 남은 갈래입니다.

## P54 차례 3 (판 2790) — Godot의 실제 셰이더를 받는 진단 스위치, DXIL(SM 6) 시험 단계, 3D 버퍼 뒤의 경로 시험

결론: **원인은 아직 미확정이고, 그래서 동작을 바꾸는 고침은 이번에도 넣지 않았습니다.** 2789 실기(`P54-HW-RESULTS.md` 3차)가 갈래를 크게 줄였습니다.
- 깊이 시험을 끄거나(DIAG `0x1`) EQUAL을 바꾸고(`0x2`) 컬링·마스크·시저를 풀어도(`0x4`·`0x8`·`0x10`) Godot 캡처는 그대로 4,334바이트였습니다. **그래서 깊이·컬링·마스크·시저는 원인이 아닌 것으로 봅니다. 다만 스위치가 Godot 프로세스에 실제로 들어갔는지는 아직 확인 전입니다**(결과 파일의 `pso-state`는 DIAG=0 실행 것뿐; 들어갔다면 그 실행의 `pso-state` 끝 칸이 그 값이고, `0x2`에서 `eb0d061f`의 깊이 비교 칸이 7이어야 함 — 요청서 3장).
- 시험 프로그램의 DXBC(SM 5.1) 단계 55개는 실기에서 모두 통과했습니다.
- 그래서 남은 것은 **Godot 색 패스의 그리기가 RT0에 화소를 하나도 쓰지 않는 경로**이고, 후보는 DXIL 셰이더(정점 입력, VS의 위치 계산, PS 출력 대응)입니다. 같은 DXIL이라도 톤매핑 패스는 보입니다.

이번 판이 넣은 것:
- **DIAG `0x20`:** UMD가 PSO를 만들 때 받은 셰이더 코드를 파일로 떨굽니다. Godot의 실제 DXIL을 받기 위해서입니다(B).
- **DXIL 단계 5개(`x-sm6-*`):** Windows SDK의 dxc로 빌드 때 컴파일해 exe에 넣었습니다(C).
- **3D 버퍼 뒤의 경로 단계 4개(`c-*`):** R11G11B10·RGBA16F의 샘플링 SRV 읽기, 자원 상태 전환과 복사, 스왑체인 뒤 버퍼(D).

시험 프로그램은 VM의 WARP에서 arm64·x64 모두 65/65입니다. 우리 드라이버가 아니므로 [빌드만, 실기 전]입니다.

### A. 2789 영수증 풀이 — 그리기가 화면 밖·면적 0·깊이 범위 밖인가

**아닙니다.** 칸 정의(`agx_d3d12_ddi.cpp` 차례 2의 `DrawStateReceipt`·`CompileGraphics` 영수증, 칸 순서는 `P54-HW-REQUEST.md` 3장)대로 풀면, 색 패스의 상태는 정상 범위 안입니다.

색 패스 `draw-state`(PS 태그 `eb0d061f`, 2789 실기 원문):

| 칸 | 값 | 뜻 | 판정 |
|---|---|---|---|
| 1~4 뷰포트 | 0, 0, 0x500, 0x2d0 | 0, 0, 1280, 720 | RT와 같은 크기 |
| 5·6 깊이 범위×1000 | 0, 0x3e8 | MinDepth 0, MaxDepth 1.0 | 정상(×1000으로 적는 칸이라 1000) |
| 7~10 시저 | 0, 0, 0x500, 0x2d0 | 화면 전체 | 정상 |
| 11~14 RTV | 3; 0x0a, 빈 칸, 빈 칸 | RT0 = R16G16B16A16_FLOAT, RT1·RT2는 Godot의 빈 RTV | |
| 15 DSV | 0x1407 | 종류 7(DSV) \| 형식 0x14 = D32_FLOAT_S8X24_UINT | Forward+의 깊이 형식(`render_scene_buffers_rd.cpp` 816) |
| 16·17 VB0 | 보폭 0xc, 오프셋 0x470000 | 위치 R32G32B32, 12바이트 | PSO 요소 0 형식 6과 맞음 |
| 18 VB1 보폭 | 8 | R16G16B16A16_UNORM 8바이트 | 요소 1 형식 0x0b와 맞음 |
| 19·20 인덱스 | 크기 2, 오프셋 0x490000 | 16비트 | |
| 21~25 | 시작 0, base vertex 0, 인스턴스 1, 시작 인스턴스 0, 인덱스 6 | 첫 그리기(바닥 평면, 6 인덱스) | 면적 있음 |
| 26 VS에 묶인 칸 | 0xb07 | CBV 7, SRV 11 | 거절 없음 = 셰이더의 묶음이 모두 대응됨(`ResolveMappedRoot`는 대응 못 한 묶음을 거절함: `agx_d3d12_ddi.cpp` 6268) |
| 27 PS에 묶인 칸 | 0x0a002a07 | CBV 7, SRV 42, 샘플러 10 | 같음 |

색 패스 `pso-state`(`eb0d061f`):

| 칸 | 값 | 뜻 |
|---|---|---|
| 1 | 0x3109 | 깊이 켬, 쓰기 끔, 깊이 자르기 켬, 앞면 CW, 컬링 1(NONE), 채우기 3(SOLID) |
| 2 | 3 | EQUAL (선행 패스 뒤, Godot 451~457) |
| 3·4 | 0xffffffff, 0x103 | 샘플 마스크 전부, RT 3개, 표본 1 |
| 5~8 | 0x0a, 0, 0, 0x14 | RTV0 RGBA16F, RTV1·2는 **UNKNOWN**, DSV D32S8 |
| 9 | 0x000f000f | RT0·RT1 쓰기 마스크 전부 |
| 10~18 | 3개; 6, 0x0b, 0x10; 슬롯 0, 1, 2 | R32G32B32_FLOAT, R16G16B16A16_UNORM, R32G32_FLOAT |

다른 그리기(그림자 2048·512·256, 선행 패스 1280×720 D32S8, 아틀라스 칸 (2048, 0, 1024, 1024)의 D16, 톤매핑 `0f61f582` RGBA8 1280×720, 마지막 복사 `b5bda082`, RTV·DSV가 없는 320×180 UAV 그리기 `80934bd0`)도 모두 뷰포트가 대상 크기 안이고 시저가 뷰포트와 같으며 깊이 범위가 0~1입니다. **영수증 값으로 보이는 이상은 없습니다.**

영수증이 말하지 못하는 것은 셰이더 안에서 계산되는 값(정점 위치, PS 출력)입니다. 그래서 B·C를 넣었습니다.

### B. DIAG `0x20` — PSO의 셰이더 코드를 파일로 (`agx_d3d12_ddi.cpp` 5397~5452, 부르는 곳 5556)

| 무엇 | 내용 |
|---|---|
| 언제 | 그래픽 PSO가 처음 컴파일될 때(첫 그리기). 프로세스마다 처음 256개 |
| 어디로 | `APPLE_AGX_D3D12_SHADER_DUMP_DIR`이 있으면 그 폴더, 없으면 `%TEMP%\agx-d3d12-shaders` |
| 파일 | `pso-<pid>-<번호>-<PS 태그>-<vs\|ps\|gs\|hs\|ds>.bin`: `StoreShader`가 보관한 단계 프로그램 그대로. SM 6이면 DXIL 프로그램 부분(프로그램 머리 {판 \| 종류<<16, DWORD 수}, `DXIL` 비트코드 머리, LLVM 비트코드), SM 5면 DXBC 토큰 |
| 목록 | `index.txt`에 파일마다 한 줄 {파일, 단계, DWORD 수, 앞 DWORD 셋, DXIL 0/1} |
| 영수증 | `measure-d3d12-shader-dump` {번호, PS 태그, VS DWORD 수, PS DWORD 수, 쓴 파일 수} |

진단 전용이고 PSO는 바꾸지 않습니다. PS 태그가 `draw-state`·`pso-state`의 칸 0과 같아서, 색 패스(`eb0d061f`)와 톤매핑(`0f61f582`)의 셰이더를 이름으로 찾을 수 있습니다.

winsys에는 같은 목적의 덤프가 이미 있었습니다(`mesa/winsys/agx_d3d12_windows.cpp` 1679~1714, `dump_shader_input` 1685). `APPLE_AGX_D3D12_SHADER_DUMP_DIR`과 `APPLE_AGX_D3D12_SHADER_DUMP_ALL=1`이면 변환기에 들어가는 모든 입력을 `<fnv64>-s<단계>-r<사유>.bin`으로 씁니다. 다만 PSO·PS 태그와 이어지지 않아서 이번 스위치를 더했습니다. 두 덤프는 같은 폴더 변수를 쓰므로 G7에서 함께 켭니다. NIR 텍스트 덤프(`APPLE_AGX_D3D12_SHADER_DUMP_NIR`, 1716~1740)는 패키지 UMD에 `nir_print`가 없어 빈 파일이 됩니다(그 함수의 주석).

파일의 형태는 컨테이너(`DXBC` 머리, 시그니처, 해시)가 없는 **DXIL 프로그램 부분**입니다. 이 형태 그대로 PSO를 만들 수는 없습니다. 대신 우리 변환기가 받는 입력과 같은 형태입니다(`translate_shader` 1747~1757이 `agx_dxil_to_nir(tokens, tokens[1] * 4, …)`에 넘김). 그래서 다음 차례에 이것을 읽어 보거나 우리 변환 경로(dxil-spirv → NIR)에 넣어 따라갈 수 있습니다.

### C. DXIL 시험 단계 (`nwoas-tests/p54-d3d12-godotinit/godot_sm6.hlsl`, `godot_stages_dxil.inc`)

VM에 Windows SDK의 dxc가 있습니다(`C:\Program Files (x86)\Windows Kits\10\bin\10.0.26100.0\arm64\dxc.exe`, 같은 폴더의 `dxil.dll`이 서명). `build.ps1`이 빌드 때 **`vs_6_2`/`ps_6_2`**로 7개 셰이더를 컴파일해 `dxil_shaders.h`를 만들고 exe에 넣습니다. SM 6.2로 한 까닭: 2789 추적의 `measure-d3d12-shader … 00000005 00000062 …`는 `StoreShader` 영수증 {단계, 판 토큰, DWORD 수}이고, Godot 셰이더의 판 토큰이 0x62(SM 6.2)입니다(그 줄들의 단계 5는 컴퓨트). 시험 프로그램의 `caps` 줄에 OPTIONS4의 `native16`(Godot가 읽는 `Native16BitShaderOpsSupported`, Godot 6195~6199)도 찍습니다. dxc가 없거나 실패하면 이 단계들은 `skipped=1`이 됩니다.

셰이더는 Godot의 모양을 따랐습니다.
- VS: 루트 상수(Godot의 푸시 상수), 루트 raw SRV(`ByteAddressBuffer`, 인스턴스마다 3×4 변환 행렬 48바이트 — Godot의 동적 저장 버퍼), 표 안의 CBV(장면 행렬)와 구조체 SRV(색표)를 읽습니다. `SV_InstanceID`·`SV_VertexID`를 쓰고, Godot 역방향 깊이처럼 z를 정합니다.
- PS: 텍스처 배열을 `NonUniformResourceIndex`로 동적 색인해 읽고 RTV 3개에 씁니다.
- 정점 입력: Godot 색 패스와 같은 세 형식을 슬롯 0~2에 둡니다.

| 단계 | 하는 일 | 통과 |
|---|---|---|
| `x-sm6-setup` | 텍스처 2개, 장면 CBV, 색표, 인스턴스 버퍼(UPLOAD, 계속 Map), 루트 시그니처 둘 | PASS |
| `x-sm6-small` | 작은 레지스터 번호, RGBA8 RT 하나, 깊이 없음 | `inst0` 빨강, `inst1` 녹색 |
| `x-sm6-godot-regs` | Godot의 레지스터 번호(루트 상수 `b1700000000`, set×1e8 + binding×1e5: 컨테이너 668·헤더 78) | 같음 |
| `x-sm6-mrt3-null` | PSO의 RTV 형식 {RGBA16F, UNKNOWN, UNKNOWN}(2789 `pso-state` 그대로), RTV 1·2 빈 칸 | RT0에 같음 |
| `x-sm6-prepass-equal` | SM 6 선행 패스(다른 VS 변형, 빈 PS, RTV 0, D32S8, GREATER_EQUAL + 쓰기) 뒤 EQUAL 색 패스, RTV 3 | 같음 |
| `x-sm6-mobile` | D24S8, GREATER_EQUAL + 쓰기 한 패스 | 같음 |

### D. 3D 버퍼 뒤의 경로 (`godot_stages_dxil.inc` `CopyStages`)

| 단계 | 하는 일 | 통과 |
|---|---|---|
| `c-r11g11b10-sample` | R11G11B10 RT에 사각형 → PIXEL_SHADER_RESOURCE → 전체 화면 패스가 점 샘플러로 읽어 RGBA8에 | 색 (.25, .5, 1) |
| `c-rgba16f-sample` | 같은 것을 RGBA16F(typeless + FLOAT SRV)로 | (.25, .5, .75) |
| `c-state-copy` | RGBA16F RT → NON_PIXEL\|PIXEL_SHADER_RESOURCE → COPY_SOURCE → `CopyResource` | 복사본이 같은 색 |
| `c-swapchain` | 숨긴 창의 flip-discard 스왑체인(RGBA8, 64×64) 뒤 버퍼를 전체 화면 패스로 그리고 Present 전에 읽음, 그 뒤 Present | 같은 색 |

처음 짠 판은 기록한 목록이 실행되기 전에 PSO를 놓아서, WARP에서 `c-*` 첫 단계에 장치가 제거됐습니다(`build-logs/p54t3-probe-dev-run3.txt`). 목록이 끝난 뒤에 놓게 고쳐(`Keep`) 65/65가 됐습니다. 시험 프로그램의 오류였습니다. 같은 이유로 창 함수용 `user32.lib`도 연결에 더했습니다.

### E. GPU 쪽 영수증 — 색 패스의 도형이 타일까지 갔는지 볼 수 있는 줄

2789 추적에는 KMD 완료 기록에서 나온 줄이 있는데, 아직 값을 읽지 않았습니다. 칸 정의(코드에서 확인):

| 줄 | 칸 (`qpc=` 뒤, 0부터) | 정의한 곳 |
|---|---|---|
| `measure-umd-submit` | 0 판, 1 RenderCB 순번, **2·3 명령 버퍼 VA**, 4 DMA 바이트, 5 사설 바이트, 6·7 사설 머리, 8 쓴 개수, 9 결과, 10~13 QPC 전후, 14·15 이 제출이 올릴 펜스, 16~23 기다림 | `render-admission/umd/src/umd_gpuva_windows.c` 2735~2762 |
| `measure-gpu-completion` | **0·1 순번**, **2·3 명령 버퍼 VA**, 4 펜스, 5 종류, 6 상태, 7~10 제출·완료 QPC, 11·12 주파수 | 같은 파일 3047~3051 |
| `measure-gpu-stages` | **0·1 순번**, 2~5 시작·끝 GPU 시각, **6~9 TA(정점·타일링) 시작·끝** | 3052~3056 |
| `measure-gpu-tvb` | 0·1 순번, 2 TVB 넘침 수, 3 최대 페이지 | 3064~3068 (렌더 제출이고 상태 0일 때만) |
| `measure-render-tile-layout` | 표본 바이트, 표본 수, utile 너비·높이, 렌더 너비·높이 | `mesa/winsys/agx_d3d12_windows.cpp` 590~596 (렌더 배치 모양마다 한 번) |

잇는 열쇠: `measure-umd-submit`의 명령 버퍼 VA(칸 2·3) = `measure-gpu-completion`의 칸 2·3 → 순번 → 같은 순번의 `measure-gpu-stages`·`-tvb`. 어느 제출이 색 패스인지는 바로 앞에 찍힌 `measure-perf-reason`의 `submit 1280x720 dmany ca lZ zy`(제출 직전, `native-asahi-batch-lifecycle.py` 588)로 고릅니다. TA 구간(칸 6~9)이 선행 패스 제출과 비슷한 길이면 색 패스의 정점은 처리된 것이고(그러면 픽셀 쪽), 0에 가까우면 정점·도형 쪽입니다. 요청서 4장에 받을 줄을 적었습니다.

### 이번에 고친 것 / 고치지 않은 것

| 무엇 | 상태 |
|---|---|
| UMD | DIAG `0x20`(B)만 더함. 기본 동작은 2789와 같음 |
| winsys·KMD | 바뀌지 않음 |
| 원인 고침 | **넣지 않음.** 2789 실기로 깊이·컬링·마스크·시저·DXBC 경로는 배제됐고, 남은 DXIL 경로의 어느 지점인지는 C의 단계와 B의 덤프가 실기에서 가릅니다 |

`P54-driver.diff`는 바탕 2787(커밋 777bb6a) 대비 차례 1~3을 합한 차이입니다.

### 빌드 기록 (차례 3)

`build-p54.sh`(기본 판 2790)를 처음부터 한 번(실행 이름 `j274p54-11271305`, 2026-11-27 13:05~13:14): 16단계 모두 rc=0, prlctl 재시도 없음. DriverVer 30.0.2790.0, KMD `warning C` 92 · `error C` 0, STAMPINF/INF2CAT/SIGN 0, `Package versions coherent: 30.0.2790.0`, INFVERIF_RC 1627·`ERROR(1322)` 넷(2789와 같음), ICD `COMPILE_PASS 26 warnings=69`·`EXPORTS_DRV 19/19`. 16단계에서 dxc 7개 모두 0, `DXIL_HEADER_OK=True`. UMD 셋(ARM64·x64·x86)에 `measure-d3d12-shader-dump`와 넓은 문자열 `APPLE_AGX_D3D12_SHADER_DUMP_DIR`·`agx-d3d12-shaders`가 있습니다. 결과물은 `vm-share/media/nwoas/out/j274-full-20261127-1305-p54`, 전체 출력은 `build-logs/p54t3-full-run-attempt2.txt`입니다.

| 파일 | 바이트 | sha256 |
|---|---|---|
| AppleAgxOpenGL64.dll (ARM64 ICD) | 18406400 | `dc869383de5928367c4f9ea30bace790ddd61f1821797587afb36f549ebd8442` |
| AppleAgxRenderAdmission.sys | 654096 | `1251d82733efe6dc5ff3608565a89be26e82b1a72f88890e5428e3aa70ad7499` |
| AppleAgxRenderAdmissionUmd.dll (ARM64X 전달) | 14848 | `91a1b7f205b44fdaea23ff5fd2ab775169349a815045502996fdac74ec9b7f5f` |
| AppleAgxRenderAdmissionUmdArm64.dll | 13543424 | `917d7287b22e5f07384ef604cc3fa6d3f974ad0ac1232416c35df905691b83d3` |
| AppleAgxRenderAdmissionUmdX64.dll | 14111744 | `ccd983870a65e85f8cbead52e0316c0a2c6dcf566415c85f0323ccd0b6488cc0` |
| AppleAgxRenderAdmissionUmd32.dll (x86) | 13755904 | `8d67d411a3384f7acd0e046e20781a842c5c070b7b1b435a1161be4f2ca51fe4` |
| AppleAgxRenderAdmission.arm64xwow.inf | 5824 | `40e0a6a71a5bb3f99f454302ee2b38ecdef8519347cb245b0c2a7e688e2336e0` |
| appleagxrenderadmission.cat | 5101 | `c6f32ff197a876457d6913b31d579bee8703ee64377d77c0e6fe7dd45c284a4c` |
| nwd3d12_godotinit-arm64.exe (결과물 폴더 맨 위, 패키지 밖) | 260096 | `508d76c0ce2175662f1968b998b0eff295369d8c60329d06579d36579544afcb` |
| nwd3d12_godotinit-x64.exe | 270336 | `0d9c6d9b16bdf8251e3eeef5007f69b73445d96cabfc02da15448bc215737a4a` |
| nwgl_probe.exe (P53) | 292352 | `cdf30e4cbbc330fe4ee619023e6ceed7b99c7f1d552c9abc7d48a1b67eac80bc` |
| nwd3d11_copy-arm64.exe (P49) | 165376 | `a2972822f381ddc61685155da07481dceb7c68e14018dad0d3cfba3a989dc065` |
| nwd3d11_copy-x64.exe (P49) | 179712 | `e457b1f7974d0a2cbffdd8de019d22860f66dff87be5b1f9103f58425bca8bb7` |

앞선 시도 하나(`j274p54-11271251`, 결과물 `out/j274-full-20261127-1251-p54`, 기록 `build-logs/p54t3-full-run.txt`·`p54t3-probe-vm-warp-attempt1.txt`)도 16단계 모두 rc=0이었습니다(5단계에서 prlctl 작업 오류로 한 번 다시 돎). 다만 그 판의 시험 프로그램은 SM 6.0이고 `caps` 줄에 `native16`이 없습니다. 드라이버 소스는 같지만 **실기에 쓰지 마십시오**. 결과물 폴더는 기록으로 남겼습니다.

시험 프로그램(VM의 로그인 사용자 세션, `--warp --timeout 240`, 전문 `build-logs/p54t3-probe-vm-warp.txt`): arm64·x64 모두 `passed=65 failed=0 removed=0x00000000 result=PASS`. DXIL 바이트는 VS 6,620·PS 4,668이고, WARP의 `native16=1`입니다. x64 첫 실행은 prlctl이 출력 없이 rc=255로 끝나 한 번 더 돌렸습니다(같은 파일에 둘 다 남김). **VM에는 우리 드라이버가 없으므로 이것은 시험 프로그램이 맞게 짜였다는 확인뿐이고, 2790 UMD의 새 코드(셰이더 덤프)는 한 번도 돌지 않았습니다.** 개발 중 VM 폴더 `C:\agx\p54-godotinit-dev6`는 출력과 dxc 기록을 `build-logs/p54t3-probe-vm-dev6-runs.txt`로 옮긴 뒤 지웠습니다.

### 아직 모르는 것 (`P54-HW-REQUEST.md`)

- 실기에서 `x-sm6-*`·`c-*` 가운데 처음 FAIL인 단계. 모두 통과하면 dxc의 DXIL과 Godot(Mesa nir_to_dxil)의 DXIL 차이가 남습니다.
- G7로 받는 Godot의 실제 색 패스 DXIL(`eb0d061f`)과 톤매핑 DXIL(`0f61f582`). 다음 차례에 이것을 시험 프로그램에 그대로 넣어 가릅니다.

## P54 차례 4 (판 2791) — Godot 색 패스 셰이더 풀이, 실기 한 번에 가르는 진단 스위치 셋, 시험 단계 6개

결론: **원인은 아직 확정하지 못했습니다. 그래서 동작을 바꾸는 고침은 넣지 않았습니다.** 대신 Godot의 실제 셰이더를 풀어, 색 패스 PS가 지금까지 실기에서 통과한 시험 셰이더와 다른 점 셋을 찾았습니다. 그 셋을 시험 단계로 넣고, 정점 쪽·픽셀 쪽·복사 쪽을 실기 한 번에 가르는 진단 스위치 셋을 UMD에 넣었습니다.
- **후보 1, 면 제거 흉내 (확인 전):** 우버셰이더 색 패스 PS(`eb0d061f`)와 깊이 선행 패스 PS(`38203963`)는 **셰이더 안에서 면 제거를 흉내 냅니다.** 푸시 상수 마지막 dword의 `& 3`이 2이면 `SV_IsFrontFace`가 거짓인 화소를, 1이면 참인 화소를 discard합니다. PSO의 컬링은 NONE입니다. 우리 변환에서 앞면 값이나 그 dword가 틀리면, 두 패스가 모든 화소를 버립니다. 지금까지의 시험 단계는 이 둘(셰이더 안의 앞면 판정, 8 dword 루트 상수의 뒤 절반)을 한 번도 쓰지 않았습니다.
- **그러나 이 후보만으로는 설명이 안 됩니다.** 같은 색 패스의 다른 PS `2c296d4b`(특수화된 파이프라인으로 보임)에는 discard도 `SV_IsFrontFace`도 푸시 상수도 없습니다. 이 PS도 2789 실기에서 RT0(RGBA16F)에 바닥 평면(인덱스 6개)을 그렸습니다(`P54-HW-RESULTS.md` 3차 `draw-state`, 상태는 `eb0d061f`와 같음). 깊이를 끈 DIAG `0x1`에서도 그림은 비었습니다. 따라서 면 제거 흉내가 틀려도, 그것 하나가 원인일 수는 없습니다. 다만 2789 DIAG 실행에서 `2c296d4b`가 실제로 그려졌는지는 그 실행의 `draw-state`를 받지 않아 확인 전입니다.
- **후보 2·3:** 두 색 패스 PS(`eb0d061f`, `2c296d4b`)에 공통이고, 실기에서 통과한 다른 셰이더에는 없는 **wave 연산**(WaveActiveMin·Max·BitOr, WaveReadLaneFirst)과 **반정밀도 변환**(f32tof16·f16tof32). 이 둘은 이제 후보 1보다 앞섭니다.
- 이 셋은 새 시험 단계 6개(`x-sm6-face-*`, `x-sm6-cull-*`, `x-sm6-wave`, `x-sm6-half`)가 실기에서 가릅니다. 진단 스위치(DIAG `0x40`·`0x80`·`0x100`)는 셋 다 아닐 때 어느 쪽인지 가릅니다.

모든 것은 [빌드만, 실기 전]입니다. 시험 프로그램은 VM의 WARP에서 arm64·x64 모두 71/71입니다. WARP는 우리 드라이버가 아니므로, 시험 프로그램이 맞게 짜였다는 확인뿐입니다.

### A. Godot 셰이더 풀이 (`nwoas_scripts/apps-s282/runs/G7-shaders/`)

**한 일:** 받은 DXIL 프로그램 부분에 `DXBC` 컨테이너 머리(`DXIL` 부분 하나)를 씌웠습니다. 그다음 VM의 dxc(`10.0.26100.0\arm64\dxc.exe -dumpbin`)로 LLVM 어셈블리로 풀었습니다. 결과는 `vm-share/media/nwoas/p54t4-shaders/*.ll`이고, 풀이 명령은 같은 폴더의 `dis.cmd`입니다. **우리 변환 경로(dxil-spirv → NIR → AGX)에 실제로 넣어 돌리지는 못했습니다.** VM의 dxil-spirv 빌드(`C:\agx\c49-dxspv-*`)는 라이브러리뿐이라 명령행 도구가 없고(`-DDXIL_SPIRV_CLI=OFF`), 우리 변환기는 UMD 안에서만 돕니다. 대신 변환기 코드(`mesa/dxil/agx_dxil_to_nir.c`)와 VM의 Mesa(`C:\agx\AD04-d3d10-frontend-build\mesa`)에서, 아래 기능이 어디서 처리되는지 읽었습니다.

| 기능 | 색 패스 `eb0d061f` PS | 색 패스 다른 재질 `2c296d4b` PS | 깊이 선행 패스 `38203963` PS | 톤매핑 `0f61f582` PS | 지금까지 실기에서 통과한 시험 셰이더 |
|---|---|---|---|---|---|
| RT0 쓰기 (`storeOutput` SV_Target0) | 4성분(15024~15027줄) | 4성분 | 없음(RT 없음) | 4성분 | 있음 |
| RT1·RT2 쓰기 | 없음(PSO에는 RTV 3개) | 없음 | — | — | `x-sm6-mrt3-null`은 셋 다 씀 |
| discard | 2곳(190·199줄), 둘 다 **면 제거 흉내** | **없음** | 2곳 = **면 제거 흉내뿐** | 없음 | 없음 |
| `SV_IsFrontFace` 입력 | 읽음(5행) | **없음**(입력은 TEXCOORD0~3, SV_Position) | 읽음(2행) | 없음 | **없음** |
| 푸시 상수 `cb1700000000` | 8 dword, 1행 .w(`& 3`)를 읽음 | **읽지 않음** | 1행 .w를 읽음 | — | 4 dword, 0행만 |
| wave 연산 (호출 수) | WaveActiveMin 5, Max 5, BitOr 5, ReadLaneFirst 15 | 같음 | 없음 | 없음 | **없음** |
| 반정밀도 변환 (호출 수) | `legacyF32ToF16` 4, `legacyF16ToF32` 4 | 같음 | 없음 | 없음 | **없음** |
| 16비트 연산(`half`·`i16`) | 없음(`i16`은 datalayout 줄뿐) | 없음 | 없음 | 없음 | — |
| 클립·컬 거리, 뷰 ID, SV_Coverage, SV_Depth | 없음 | 없음 | 없음 | 없음 | — |

면 제거 흉내(색 패스 PS 161~200줄, 선행 패스 PS 전체):

```
%15 = loadInput.i32(SV_IsFrontFace)          ; 앞면이면 참
%20 = cbufferLoadLegacy.i32(push_constants, 1) ; dword 4~7
%22 = and %20.w, 3                            ; Godot 우버셰이더의 uc_packed_0 (컬 모드)
if (%22 == 2 && !front) discard               ; 뒷면 버림
if (%22 == 1 &&  front) discard               ; 앞면 버림
```

Godot의 우버셰이더(파이프라인을 특수화하기 전의 셰이더)는 PSO에서 컬링을 하지 않습니다(`pso-state` 플래그 `0x3109`·`0x310b`의 컬 칸 1 = NONE). 대신 셰이더가 푸시 상수로 컬 모드를 받아 이렇게 버립니다.

**우리 쪽 처리 (코드에서 확인한 것):**
- `SV_IsFrontFace`: dxil-spirv가 SPIR-V `FrontFacing`으로 바꾸고, spirv_to_nir가 `load_front_face`로 받습니다. Asahi는 그것을 `!load_back_face_agx`로 낮추고(`agx_compile.c` 2767~2779), 하드웨어 `AGX_SR_BACKFACING`을 읽습니다(1426). 앞면 방향은 PSO의 `FrontCounterClockwise` 그대로입니다(`rast.front_ccw`, `agx_d3d12_windows.cpp` 4226). 하드웨어 컬링(`g-cull` 단계)은 2790 실기에서 통과했습니다. **하지만 셰이더가 읽는 앞면 값은 시험한 적이 없습니다.**
- wave 연산: 변환기가 subgroup 크기 32를 dxil-spirv와 spirv_to_nir에 줍니다(`agx_dxil_to_nir.c` 691, 1001~1003). Asahi는 `reduce`를 `agx_simd_reduce`로 내고(`agx_compile.c` 1630~1645), ReadFirstLane은 `agx_nir_lower_subgroups`에서 낮춥니다(`lower_read_first_invocation`). 거절 영수증이 없었으니 컴파일은 됐습니다. **화소 셰이더에서 맞는 값이 나오는지는 시험한 적이 없습니다.**
- 푸시 상수 8 dword: DXIL 경로의 CBV는 (공간, 레지스터) 순서의 조밀한 슬롯이고(`remap_cbv` 250), 루트 상수는 UMD가 그 슬롯에 올립니다. 8 dword는 DXBC 단계(`g-*`, `Constants`)에서만 썼습니다. **DXIL에서 뒤 절반(1행)을 읽은 적은 없습니다.**

VS(`eb0d061f`)의 위치 계산은 평범합니다. 위치는 TEXCOORD0.xyz(R32G32B32, 슬롯 0)에 인스턴스 버퍼(`t100200000`, 보폭 176바이트)의 +48·+64(압축된 AABB 위치·크기)를 곱하고 더한 값입니다. 여기에 변환 행렬을 곱하고, 장면 CBV로 투영합니다. 인스턴스 번호는 푸시 상수 0 + `SV_InstanceID`입니다. 시험 단계 `x-sm6-*`도 같은 종류의 읽기(루트 raw SRV, 인스턴스 번호)를 쓰고 통과했습니다.

### B. `g7-frame100.txt` — 정점 쪽인가 픽셀 쪽인가 (차례 3 E의 방법)

**결론: 이 기록으로는 가를 수 없습니다.** 렌더 제출의 시작 시각 칸이 쓸 수 없는 값이기 때문입니다.
- `measure-gpu-stages`의 칸 2(시작)와 칸 6(TA 시작)은 렌더 제출 96개 내내 두 값만 번갈아 나옵니다(`41238828`/`41237f73`와 `4123dd06`/`4123d478`). 커널이 채우는 `Start`·`TaStart`(`umd_gpuva_windows.c` 3052~3054)가 렌더에서는 갱신되지 않는 것으로 보입니다. 그래서 "끝 − 시작"(약 2.49×10⁹ 틱)은 의미가 없습니다. 컴퓨트 제출(종류 2)의 구간은 정상(129~9,905틱)입니다.
- 쓸 수 있는 것은 끝 시각 둘(칸 4 끝, 칸 8 TA 끝)입니다. **"TA 끝 → 픽셀 끝"** 구간은 아래와 같습니다. 주파수는 칸 11의 `016e3600` = 24 MHz입니다.

| 제출 (이 프레임의 순서) | 렌더 크기 (바로 앞 `render-tile-layout`) | TA 끝 → 끝 (틱) | (µs) |
|---|---|---|---|
| 12번째 | 4096×4096 (그림자 아틀라스) | 16,186 | 674 |
| 13번째 (DMA 304바이트) | 1280×720 | 2,646 | 110 |
| 15번째 | 320×180 | 3,326 | 139 |
| 16번째 | 4096×4096 | 9,095 | 379 |
| 표시 없는 작은 렌더 30여 개 | — | 1,160~2,016 | 48~84 |

- 1280×720 제출의 TA 끝 뒤 시간(110 µs)은 가장 작은 렌더들의 시간(48~84 µs)과 같은 자릿수입니다. 화소 셰이더가 화면 전체에서 돌았다면 이보다 훨씬 길 것으로 봅니다. 이것은 "화소가 거의 그려지지 않는다"와 맞습니다. 다만 **어느 제출이 색 패스인지 확정할 수 없습니다.** `render-tile-layout`은 배치 모양이 바뀔 때만 찍히고, Forward+의 선행 패스와 색 패스는 둘 다 1280×720입니다. 그리고 `measure-perf-reason`의 크기 숫자는 `#`로 가려져 있습니다(`submit ####x### done c- la zn`).
- `measure-gpu-coverage` 6줄: 잃은 수(칸 4·5) 0, 초기화(칸 6) 0, 시각 없는 수(칸 7·8) 0입니다. 즉 이 프레임의 모든 제출이 완료 기록을 남겼습니다. 102개 완료 모두 상태(칸 6) 0이고, TVB 넘침도 0입니다. **GPU 오류·멈춤은 없습니다.**

### C. 시험 단계 6개 (`godot_sm6.hlsl` 끝, `godot_stages_dxil.inc` 6번 블록)

루트 상수를 Godot처럼 **8 dword**로 둔 루트 시그니처(`root8`)와 `PUSH8=1`로 컴파일한 VS(`g_sm6_vs_p8`)를 씁니다. RGBA8 64×64 RT 하나, 깊이 없음, PSO 컬링 NONE입니다. 판정은 차례 3과 같은 두 인스턴스 화소와 구석 화소입니다.

| 단계 | PS | 기대 (`inst0`, `inst1`) | FAIL이면 |
|---|---|---|---|
| `x-sm6-face-cw` | `SV_IsFrontFace`를 색으로(앞면 녹색, 뒷면 빨강), 시계 방향이 앞면 | 녹색, 녹색 | 셰이더가 읽는 앞면 값이 틀림 |
| `x-sm6-face-ccw` | 같은 PS, `FrontCounterClockwise` TRUE | 빨강, 빨강 | 같음(방향 설정 반영) |
| `x-sm6-cull-back` | Godot의 면 제거 흉내, `uc_packed_0` = 2(뒷면 버림) | 빨강, 녹색 | **Godot이 빈 그림인 원인 후보 1** |
| `x-sm6-cull-front` | 같은 PS, `uc_packed_0` = 1(앞면 버림) | 구석색, 구석색 | 같음 |
| `x-sm6-wave` | Godot 광원 묶음 반복문 모양(WaveActiveMin·Max → 범위, WaveActiveBitOr → 비트, 모두 WaveReadLaneFirst). 자기 칸의 비트가 없으면 자홍. 반복은 8번까지로 묶어 GPU가 멈추지 않게 함. **한계:** 자기 비트가 빠질 때만 FAIL이고, 다른 레인의 비트가 더 들어오거나 범위가 넓어지는 잘못은 잡지 못함 | 빨강, 녹색 | 후보 2 |
| `x-sm6-half` | f32tof16 / f16tof32로 색을 한 번 오감 | 빨강, 녹색 | 후보 3 |

기존 71단계 가운데 앞 65단계는 바뀌지 않았습니다. `Sm6Root`·`Sm6Pso`·`Sm6Draw`·`Sm6Check`에는 기본값이 있는 인자만 더했습니다.

### D. DIAG `0x40`·`0x80`·`0x100`과 `APPLE_AGX_D3D12_DIAG_TAG`

**대상 PSO**(`D3d12DiagTarget`, `agx_d3d12_ddi.cpp` 5471~5491): `APPLE_AGX_D3D12_DIAG_TAG`(16진, 예 `eb0d061f`)가 있으면 PS 태그가 그 값인 PSO입니다. 없으면 깊이 시험이 켜져 있고 RT가 하나 이상인 PSO 전부입니다(Godot의 장면 그리기; 그림자·선행 패스는 RT가 없고, 후처리 패스는 깊이 시험이 없음). 기본 규칙은 하늘·반투명 그리기도 잡을 수 있으므로, Forward+는 태그를 주는 편이 정확합니다.

| 비트 | 하는 일 | 곳 |
|---|---|---|
| `0x40` | 대상 PSO의 PS를 **자홍(1, 0, 1, 1)만 내는 DXBC PS**(입력 없음)로 바꿈. 깊이·블렌드 등 다른 상태는 그대로이므로 `0x45`(깊이 끔, 컬링 NONE)와 함께 씀 | `CompileGraphics` 5620~5633, 토큰 `kDiagSolidPs` 132 |
| `0x80` | `0x40`에 더해 VS를 **정점 3개마다 뷰포트 전체를 덮는 DXBC VS**(`SV_VertexID % 3`, z 0.5)로 바꾸고 그 PSO의 깊이 시험을 끔(z 0.5는 EQUAL을 못 넘음). 바뀐 PS는 varying을 읽지 않음. **삼각형 (-1,-1)·(3,-1)·(-1,3)은 D3D 기본 방향에서 뒷면**이므로, 컬링이 BACK인 PSO에서는 버려짐. 그래서 `0x4`(컬링 NONE)와 함께 씀 | 같은 곳, 토큰 `kDiagTriangleVs` 135 |
| `0x100` | 대상 PSO로 그린 RT0를, 그 패스가 끝난 뒤(대상이 아닌 다음 그리기, 또는 다른 RT0로 가는 그리기 직전) UMD가 읽어 평균색을 찍음 | `DiagRtAverage` 7353(`ReplayDraw`가 7394에서 부름), winsys `AgxD3d12OwnerTextureAverage` 3127 |

- 토큰은 VM의 fxc(10.0.26100)로 컴파일한 `SHEX` 부분을 그대로 옮긴 것입니다. 원문은 `p54t4-shaders/diag.hlsl`, 풀이는 `diag-ps.asm`·`diag-vs.asm`입니다. owner는 단계마다 따로 번역하므로(`AgxD3d12OwnerCreateGraphics`의 `create_shader`), DXIL VS와 DXBC PS를 섞어도 됩니다. 입력 요소 3개에 입력 없는 VS도 받습니다(요소는 VS와 따로 검사).
- PS를 바꾼 PSO는 `pso-state` 마지막 칸에 `0x40000000`이 더해집니다(PS 태그 칸은 원래 값).
- `measure-d3d12-rt-average` {PS 태그, RTV 형식, 패스 번호, hr, pipe 형식, 너비, 높이, 평균 R·G·B·A ×1000, (0,0) 화소와 다른 화소 수, (0,0) 화소 R·G·B·A ×1000}. NaN·무한대는 `80000000`입니다. 패스 1~4와 32번째마다 찍고, 프로세스마다 최대 40줄입니다. 읽기는 Asahi `texture_map`(그 RT를 쓰는 배치를 내보내고 기다림)이라, 켜면 느려집니다. 압축·깊이·정수 형식은 `E_NOTIMPL`(0x80004001)입니다.

**가르는 표 (실기에서 기대하는 읽기):**

| 실행 | `rt-average` 평균색 | 뜻 |
|---|---|---|
| `0x100` (+ TAG) | 맑은 색 그대로, 다른 화소 0 | 색 패스가 RT0에 아무것도 쓰지 않음 (정점 또는 픽셀) |
| `0x100` | 장면처럼 여러 색, 다른 화소 많음 | 색 패스는 그렸음 → **복사·톤매핑·표시 쪽** |
| `0x145` | 자홍이 섞임 | 정점·래스터는 됨 → **원래 PS 쪽**(면 제거 흉내·wave 등, C의 단계가 가림) |
| `0x145` | 맑은 색 그대로 | PS가 아님 → 정점 위치·도형 쪽 |
| `0x1c5` | 자홍으로 가득 | RT0·뷰포트·출력 병합은 됨 → 원래 VS 쪽 |
| `0x1c5` | 맑은 색 그대로 | 그 PSO의 RT 묶음·출력 병합 쪽 |
| `0x145`·`0x1c5` | 대상 PSO에 `reject-` 줄(PSO 만들기 실패) | 바꿔 넣은 셰이더 자체가 거절된 것. 빈 그림의 뜻으로 읽지 않음 |

`0x145`·`0x1c5`의 `0x4`는 컬링 NONE, `0x1`은 깊이 시험 끔입니다. 이 값은 빌드에 넣은 것이 아니고 요청서에서 고른 조합이라, 다시 빌드하지 않아도 됩니다.

### E. x64 시험 프로그램을 배달 목록에

2790 실기에서 x64 시험 프로그램을 돌리지 못한 까닭: 지휘 쪽 배달 목록(`file-delivery-s243/manifests/agx-j274-2790.json`)과 작업 파일(`apps-s282/jobs/D12-godotinit-2790.cmd`)이 arm64 exe만 복사했습니다. exe 자체는 2790 결과물 폴더 맨 위에 있었습니다. 그 두 파일은 지휘 쪽 것이라 고치지 않았습니다. 대신 `build-p54.sh`가 빌드 끝에 결과물 폴더에 **`delivery-p54.json`**을 씁니다. 같은 형식의 목록이고, 패키지 8개 파일과 시험 프로그램 arm64·x64 둘의 경로·바이트·sha256이 들어 있습니다. 요청서 0장에 적었습니다.

### 이번에 고친 것 / 고치지 않은 것

| 무엇 | 상태 |
|---|---|
| UMD | DIAG `0x40`·`0x80`·`0x100`, `APPLE_AGX_D3D12_DIAG_TAG`. DIAG가 0이면 동작은 2790과 같음 |
| winsys | `AgxD3d12OwnerTextureAverage` 하나 더함(DIAG `0x100`에서만 부름) |
| KMD·ICD | 바뀌지 않음 |
| 원인 고침 | **넣지 않음.** 후보(wave, 반정밀도, 면 제거 흉내의 앞면 값과 8 dword 루트 상수)를 C의 단계가 실기에서 가립니다. 확인 전에 바꾸면, 맞는 값을 틀리게 만들 수 있습니다 |

`P54-driver.diff`는 바탕 2787(커밋 777bb6a) 대비 차례 1~4를 합한 차이입니다.

### 빌드 기록 (차례 4)

`build-p54.sh`(기본 판 2791)를 처음부터 세 번 돌렸습니다. 셋째가 16단계 모두 rc=0입니다.

| 시도 (실행 이름) | 결과 | 원인과 고침 |
|---|---|---|
| `j274p54-11271344` | 9단계(ARM64 UMD) 실패 | `agx_d3d12_windows.cpp(3143)` C4244 → `/WX`로 C2220. `pipe_box.z`가 16비트. `static_cast<int16_t>`로 고침 |
| `j274p54-11271351` | 9단계 실패: `Mesa package assertion gate failed` | UMD 컴파일은 경고 0·오류 0. 그러나 `assert-gate-result.json`에 `u_format.h` 경로 하나가 잡힘. `util_format_is_compressed`·`_is_depth_or_stencil`·`util_format_unpack_rgba`의 인라인 `assert`가 원인. 형식 설명(`util_format_description`의 layout·colorspace)과 `unpack_description()->unpack_rgba`를 직접 쓰게 고침 |
| **`j274p54-11271400`** (2026-11-27 14:00~14:09) | **16단계 모두 rc=0, prlctl 재시도 없음** | |

셋째 시도의 확인 사항:
- 패키지: DriverVer 30.0.2791.0, `Package versions coherent: 30.0.2791.0`, STAMPINF/INF2CAT/SIGN 0, INFVERIF_RC 1627.
- ICD: `COMPILE_PASS 26 warnings=69`, `EXPORTS_DRV 19/19`.
- 16단계: dxc 12개 모두 0, `DXIL_HEADER_OK=True`.
- UMD 셋(ARM64·x64·x86)에 문자열 `measure-d3d12-rt-average`와 `APPLE_AGX_D3D12_DIAG_TAG`가 있고, `u_format` 경로는 없습니다.
- 결과물은 `vm-share/media/nwoas/out/j274-full-20261127-1400-p54`이고, 전체 출력은 `build-logs/p54t4-build-2791-1400.txt`입니다. 배달 목록은 같은 폴더의 `delivery-p54.json`(10개 파일)입니다.
- 앞의 두 시도는 9단계에서 멈춰 결과물 폴더가 없습니다. 기록은 `build-logs/p54t4-build-2791-1344.txt`·`-1351.txt`입니다.

| 파일 | 바이트 | sha256 |
|---|---|---|
| AppleAgxOpenGL64.dll (ARM64 ICD) | 18406400 | `d7dbcd11c8c2276952af429a4fb78e48905ad3b4836e967299b17e595d673fe6` |
| AppleAgxRenderAdmission.sys | 654096 | `450a53a6c6a86973efa6a442a5a00edc26d48634602b3be626be3c0941ee60bd` |
| AppleAgxRenderAdmissionUmd.dll (ARM64X 전달) | 14848 | `6a3ef0d52fb386d555e97514a95f09e47e19075b765f9e67d8904b096e81accd` |
| AppleAgxRenderAdmissionUmdArm64.dll | 13545472 | `1f1017e8cfd807c952c2c6077d336775176e88e577cf00b8525326bcf3d1b800` |
| AppleAgxRenderAdmissionUmdX64.dll | 14114304 | `2341ba231f63ff8bada0a0f7c016d590a3dd4c8dcfbdea4a5b8d6eeef0798e22` |
| AppleAgxRenderAdmissionUmd32.dll (x86) | 13757952 | `38a3864c7f7f33f17b04caf0443987a6da1420c7490c537f40141b9f0bc23940` |
| AppleAgxRenderAdmission.arm64xwow.inf | 5824 | `be8fbbf4b40201cd0b73536b4d6d497dfee3726ec5b1b2f64d61ed06f92240d1` |
| appleagxrenderadmission.cat | 5101 | `f98d46f56c375a8367d37557f2c13e837ae3d4c684dad8daf6aeed756b42808a` |
| nwd3d12_godotinit-arm64.exe (결과물 폴더 맨 위, 패키지 밖) | 287744 | `b1e015968472fb8f3bbe0a17feaf09b2a02504cba5937b0977d2d119bee60f1d` |
| nwd3d12_godotinit-x64.exe | 296448 | `f38342e2e9f97f55176ab25478368a368cb4eab3bbf74fc8ea2f4f82b431e838` |
| nwgl_probe.exe (P53) | 292352 | `347452842fa91f9e91d7ae7bbfa0742bb85a52e7054792b6a104004cc9c22036` |
| nwd3d11_copy-arm64.exe (P49) | 165376 | `1592674d780a794f5bf4776b836a039268e6fa07b5f2e3c41eb7ee879b6f849e` |
| nwd3d11_copy-x64.exe (P49) | 179712 | `f358aa4297abf1b7e7edd4c736d0f74abbb12b54a17397c925dc3f8d548d4e7e` |

시험 프로그램은 결과물 폴더의 exe 둘을 VM의 로그인 사용자 세션에서 `--warp --timeout 240`으로 돌렸습니다(전문 `build-logs/p54t4-probe-vm-warp.txt`). arm64·x64 모두 `passed=71 failed=0 removed=0x00000000 result=PASS`입니다. **VM에는 우리 드라이버가 없으므로 이것은 시험 프로그램이 맞게 짜였다는 확인뿐입니다. 2791 UMD의 새 코드(DIAG `0x40`·`0x80`·`0x100`)는 한 번도 돌지 않았습니다.** 특히 바꿔 넣은 DXBC 셰이더가 owner에서 받아들여지는지와, `texture_map` 읽기가 재생 중에 문제없이 도는지는 실기에서 처음 확인됩니다. 개발 중 VM 폴더 `C:\agx\p54t4-godotinit-dev`는 출력과 dxc 기록을 `build-logs/p54t4-probe-vm-dev-runs.txt`로 옮긴 뒤 지웠습니다. 셰이더 풀이 자료 `vm-share/media/nwoas/p54t4-shaders/`(컨테이너, `.ll`, `diag.hlsl`·`.asm`, `dis.cmd`·`fxc.cmd`)는 기록으로 남깁니다.

### 아직 모르는 것 (`P54-HW-REQUEST.md`)

- 실기에서 새 단계 6개(`x-sm6-face-*`, `x-sm6-cull-*`, `x-sm6-wave`, `x-sm6-half`) 가운데 처음 FAIL인 단계. `x-sm6-wave`나 `x-sm6-half`가 FAIL이면, 두 색 패스 PS에 공통인 원인 후보가 됩니다. `x-sm6-cull-*`만 FAIL이면 그것도 고쳐야 하지만, `2c296d4b`가 비는 것은 따로 설명이 필요합니다.
- G8의 `measure-d3d12-rt-average`로 가르는 정점 쪽·픽셀 쪽·복사 쪽.
- x64 시험 프로그램과 x64 Godot(2790에서는 돌지 않음).

## P54 차례 5 (판 2792) — 셰이더 바꿔치기 거절의 원인과 고침, 바꿔치기 없이 가르는 영수증 둘

결론: **2791에서 바꿔치기 진단(DIAG `0x145`·`0x1c5`)이 `0x80004001`로 거절된 원인을 코드에서 찾아 고쳤습니다.** 바꿔 넣은 DXBC 셰이더는 SM 5.0이라 묶음 표가 없습니다. 그래서 루트 인자 풀기가 "SM 5.0 그대로 대응" 길로 갔고, 그 길은 Godot의 큰 레지스터 번호를 거절합니다. 이제 바꾼 단계는 묶을 것이 없다고 보고 건너뜁니다. 실기에서 이 고침만 따로 확인할 수 있도록, 시험 프로그램에 그 단계만 도는 스위치(`NWGI_DIAG_SWAP`)를 넣었습니다. 바꿔치기 없이도 가를 수 있도록 영수증 둘을 더했습니다. 하나는 색 패스 제출을 GPU 완료 기록과 정확히 잇는 영수증(DIAG `0x200`)이고, 다른 하나는 색 패스 첫 그리기에 묶인 버퍼의 주소·크기·앞 16바이트(DIAG `0x400`)입니다.

2791 실기로 확정된 것(`P54-HW-RESULTS.md` 5차): **색 패스가 RT0에 아무것도 쓰지 않습니다.** forward_plus의 두 색 PS와 mobile의 두 색 PS 모두, RT0의 모든 화소가 지운 색 그대로입니다. 셰이더 기능 단계 6개(면 방향, 면 제거 흉내, wave, 반정밀도)는 실기에서 arm64·x64 모두 통과했습니다. 그래서 그 넷이 원인이라는 가설은 지금 근거가 약합니다.

모든 것은 [빌드만, 실기 전]입니다.

### A. 바꿔치기가 거절된 까닭 (`agx_d3d12_ddi.cpp` `ResolveRoot` 6332~6349)

| 단서 | 풀이 |
|---|---|
| `reject-d3d12-device-error` 칸 0 = `0x28` | 자리 40 = `kErrList`(기록된 명령 하나가 거절됨, 99줄). 칸 5가 그 명령을 부른 곳 |
| 칸 5 = `0x002e2f4c` | ARM64 UMD의 이미지 오프셋. 2791 결과물의 `symbols/AppleAgxRenderAdmissionUmd.map`에서 `RecordDraw` + 0x78c이고, PDB(`llvm-symbolizer`)로 `agx_d3d12_ddi.cpp:6551` = `RecordDraw`의 `ListError(list, refusal == 3u ? E_INVALIDARG : E_NOTIMPL)`. 그리기 하나가 거절 사유와 함께 버려짐 |
| 왜 거절했나 (코드 읽기, 실기 사유 칸은 아직 못 봄) | 바꾼 PS 토큰은 `ps_5_0`(판 토큰 `0x50`)입니다. DXBC 변환기는 SM 5.1일 때만 묶음 표를 켭니다(`dxbc_parse.c` 829~836: `major != 5 \|\| minor != 1`이면 표 없이 끝남). 표가 꺼진 단계는 `ResolveRoot`가 루트 인자를 레지스터 번호 그대로 Gallium 칸에 놓는 옛 길로 갑니다. 그 길은 공간이 0이 아니거나 레지스터가 칸 수(CBV 14, SRV 128)를 넘으면 `5u`를 돌려줍니다. Godot의 루트 상수 `b1700000000`(보임 ALL)이 바로 그 경우라, **바꾼 PSO의 모든 그리기가 사유 5로 거절**되었다고 봅니다. 다만 PSO 컴파일 실패(사유 7)도 같은 `ListError` 줄로 옵니다. 2791 추적의 `measure-d3d12-draw` 거절 줄(첫 칸 = 사유)은 받지 못했으므로, 요청서 G9에 그 줄을 받는 일을 넣었습니다 |
| 입력 서명 | 문제가 아닙니다. 바꾼 PS는 입력이 없고, owner는 단계마다 따로 번역합니다(`create_shader`). 정점 요소 3개는 VS와 따로 검사합니다 |
| PS 출력 수와 RTV 3개 | 문제가 아닙니다. 바꾼 PS는 `o0`만 씁니다. Godot의 색 PS(`eb0d061f`)도 SV_Target0 하나만 쓰고, RTV 1·2는 빈 RTV입니다 |

**고침:** PSO에 `diag_swapped`(1 PS, 2 VS)를 두었습니다(`AgxD3d12PipelineState`, 1716~1719). `CompileGraphics`가 바꿀 때 그 값을 켭니다(5633). `ResolveRoot`는 바꾼 단계에 대해 아무것도 묶지 않고 0을 돌려줍니다(6339~6349). 바꾼 셰이더는 자원을 하나도 선언하지 않으므로 묶을 것이 없습니다. DIAG가 0이면 이 길은 타지 않습니다.

forward_plus `2c296d4b` 바꿔치기 실행에서 Godot이 50프레임/초로 돌면서 `reject-` 66줄(`80070057`)을 낸 것도 같은 거절입니다(그리기가 버려져 장면 없이 돎).

### B. 시험 단계 `x-sm6-diag-swap` (환경 변수로 그것만 돎)

`NWGI_DIAG_SWAP=<값>`(또는 `--diag-swap <값>`)을 주면 시험 프로그램은 다음 순서로 돕니다.
1. 장치를 만들기 전에 `APPLE_AGX_D3D12_DIAG`를 그 값으로 두고, `APPLE_AGX_D3D12_DIAG_TAG`를 지웁니다(`nwd3d12_godotinit.cpp` main).
2. `queue`·`g-setup`·`x-sm6-setup` 다음에 **이 단계 하나만** 돕니다.

단계의 모양은 Godot Forward+ 그대로입니다.
- SM 6 선행 패스: D32S8, GREATER_EQUAL + 쓰기, RTV 없음.
- 색 PSO: EQUAL, 쓰기 없음, RTV {RGBA16F, UNKNOWN, UNKNOWN} + 빈 RTV 둘.
- 루트 서명: Godot 레지스터 번호(`b1700000000` 루트 상수, `t100100000` 루트 SRV, 2791에서 거절된 그 모양).

UMD의 기본 대상 규칙(깊이 시험 + RT)에 색 PSO만 걸립니다. 기대 화소는 아래와 같습니다.

| 어댑터 | 값 | `inst0`, `inst1` | `corner` |
|---|---|---|---|
| 우리 드라이버 | `0x145` | 자홍 `1,0,1,1` | 지운 색 |
| 우리 드라이버 | `0x1c5` | 자홍 | **자홍**(삼각형이 뷰포트 전체) |
| WARP(우리 UMD가 아님) | 아무 값 | 빨강, 녹색(바뀌지 않음) | 지운 색 |

2791 UMD라면 이 단계의 색 그리기가 거절되어 FAIL입니다. 2792에서 PASS면 고침이 실기에서 맞은 것입니다. VM WARP에서는 arm64·x64 × `0x145`·`0x1c5` 넷 모두 `passed=5 failed=0`(바뀌지 않은 쪽 기대)입니다. 이것은 단계가 맞게 짜였다는 확인뿐입니다. 변수가 없으면 71단계는 그대로이고, WARP에서 71/71입니다.

### C. DIAG `0x200` — 색 패스 제출을 GPU 기록과 정확히 잇기

| 곳 | 하는 일 |
|---|---|
| `agx_win32_gpuva_batch.c` 427~431, 1124~1133 | 렌더 제출마다, 명령 버퍼에 GPU VA가 정해진 뒤 훅 `AgxWin32RenderSubmitHook(batch, {명령 VA lo, hi, 렌더 너비, 높이, Asahi 그리기 수, 색 버퍼 수 \| 깊이 << 8, 색 버퍼 0 pipe 형식, 깊이 pipe 형식})`를 부름. `AgxWin32CurrentBatch(pipe)`는 지금 그리기가 들어가는 배치 |
| `agx_d3d12_windows.cpp` 596~660 | `AgxD3d12OwnerNoteDraw`: 재생한 D3D12 그리기를 그 배치에 적음. 훅 `owner_render_submit`이 제출 때 `measure-d3d12-pass-submit`을 찍고 그 배치 기록을 지움. 훅은 `APPLE_AGX_D3D12_DIAG`에 `0x200`이 있을 때만 켬(1255~1260) |
| `agx_d3d12_ddi.cpp` 7625~7637 | `ReplayDraw`가 그리기 뒤에 `AgxD3d12OwnerNoteDraw(owner, PS 태그, 정점 × 인스턴스)` |

`measure-d3d12-pass-submit` 칸(`qpc=` 뒤, 0부터): 0 렌더 번호(프로세스에서 몇째 렌더 제출), **1·2 명령 VA**, 3·4 렌더 너비·높이, 5 Asahi 그리기 수, 6 색 버퍼 수 \| 깊이 있음 << 8, 7 색 버퍼 0 pipe 형식, 8 깊이 pipe 형식, 9 적힌 D3D12 그리기 수, **10 첫 PS 태그, 11 마지막 PS 태그**, 12 서로 다른 태그 수, **13 정점 × 인스턴스 합**.

잇는 법: 칸 1·2 = `measure-umd-submit` 칸 2·3 = `measure-gpu-completion` 칸 2·3 → 순번 → 같은 순번의 `measure-gpu-stages`(칸 4 끝, 칸 8 TA 끝)와 `measure-gpu-tvb`. 같은 명령 버퍼가 여러 번 쓰이므로, VA마다 나온 순서대로 짝지어야 합니다(차례 4 B). 이 영수증은 `measure-umd-submit` 바로 앞에 찍힙니다. 두 VA는 코드상 같은 값입니다: 배치가 `AgxWin32GpuvaSubmit`에 `AgxWin32AsahiGpuvaBo(b, g->Command)`를 넘기고(1232), 그 함수는 `base->va->addr`가 `Gpuva.Va`와 같을 때만 BO를 돌려주며(`agx_win32_asahi_bo.c` 691~698), 제출은 `command->Va`를 UMD에 넘깁니다(`agx_win32_gpuva.c` 312). 칸 5(Asahi 그리기)가 0보다 큰데 칸 9(적힌 D3D12 그리기)가 0이면, 기록이 그 배치를 놓친 것입니다(배치 표 16칸이 참 등).

**태그 주의:** 2791 G8a/G8d로 보면 `eb0d061f`는 첫 프레임에만 쓰이고, 뒤 프레임의 Forward+ 색 PS는 `2c296d4b`입니다. 그래서 요청서는 `2c296d4b`를 주 태그로 씁니다.

**타일러가 받은 도형 수는 찍을 수 없습니다.** 지금의 KMD 완료 기록에는 도형 수 칸이 없습니다. `measure-gpu-tvb`(칸 2 넘침 수, 칸 3 최대 페이지)는 TVB 관리자의 누적값입니다. 2791 프레임에서는 모든 렌더가 `0, 17`이었습니다. 그래서 이 영수증은 대신 **드라이버가 그 제출에 넣은 그리기 수와 정점 × 인스턴스 합**을 찍습니다. 이 둘과 "TA 끝 → 끝" 구간, `rt-average`를 함께 보면 아래처럼 읽습니다.
- 색 패스 제출에 그리기와 정점이 들어갔고 TA 끝 뒤 시간이 다른 작은 렌더와 같다 → 도형이 화면에 닿지 않음(정점 위치·클립 쪽)일 가능성이 큽니다.
- 그리기 수가 0이다 → 그리기가 다른 배치로 갔거나 버려짐.

### D. pso-state `0x3108`·`0x3109` 풀이 — 스텐실·깊이 한계 시험

칸 1의 정의는 차례 2입니다: 깊이 \| 쓰기 << 1 \| 스텐실 << 2 \| 깊이 자르기 << 3 \| 앞면 CCW << 4 \| 컬 << 8 \| 채우기 << 12.

| 값 | 깊이 | 깊이 쓰기 | 스텐실 | 깊이 자르기 | 앞면 | 컬 | 채우기 |
|---|---|---|---|---|---|---|---|
| `0x3109` (Forward+ 색, 원래) | 켬 | 끔 | **끔** | 켬 | CW | 1 NONE | 3 SOLID |
| `0x3108` (같은 PSO, DIAG `0x1`) | 끔 | 끔 | **끔** | 켬 | CW | NONE | SOLID |
| `0x310a` (mobile 색, DIAG `0x1` 뒤) | 끔 | 켬(깊이가 꺼져 효과 없음) | **끔** | 켬 | CW | NONE | SOLID |

- **스텐실 시험은 어느 색 PSO에서도 꺼져 있습니다**(비트 2가 0).
- **깊이 한계 시험도 켤 수 없습니다.** `DepthBoundsTestEnable`이 켜진 PSO는 만들 때 거절되고(`agx_d3d12_ddi.cpp` 8206~8212, `DepthBoundsTestSupported` FALSE), `OMSetDepthBounds`가 [0, 1] 밖이면 `kErrListDepthBounds`(41)로 거절됩니다. 2791 추적에는 자리 41 거절이 없습니다.
- 샘플 마스크는 `ffffffff`(칸 3)이고, RT0 쓰기 마스크는 `f`(칸 9)입니다.
- 시저는 D3D12에서 늘 켜져 있고(`rast.scissor = 1`), 2789 `draw-state`의 시저는 RT 전체(0, 0, 1280, 720)입니다. DIAG `0x10`(시저 없음)도 그림을 바꾸지 못했습니다.
- 깊이 자르기는 켜져 있습니다(`rast.depth_clip_near/far`). 다만 `rast.depth_clamp = 1`도 켜져 있어, z가 범위 밖인 정점이 잘리는 방식이 D3D와 다를 수 있습니다. **이것은 확인 전의 가설입니다.** C의 영수증과 `0x1c5`(z 0.5 삼각형) 결과가 가릅니다.

### E. DIAG `0x400` — 색 패스 첫 그리기에 묶인 버퍼 (`DiagBindDump`, `agx_d3d12_ddi.cpp` 7405~7484, 부르는 곳 7487)

DIAG 대상 PSO(뒤 프레임은 `APPLE_AGX_D3D12_DIAG_TAG=2c296d4b`, 첫 프레임은 `eb0d061f`)의 1·2·256·1024번째 그리기에서, VS와 PS에 묶인 상수 버퍼와 버퍼 SRV마다 한 줄씩 찍습니다. 내용은 winsys의 새 `AgxD3d12OwnerBufferRead`(3263~3288, Asahi `buffer_map`이 쓰는 쪽을 기다림)로 읽습니다.

`measure-d3d12-bind-dump` 칸: 0 PS 태그, 1 대상 그리기 번호, 2 단계(0 VS, 1 PS), 3 종류(1 루트·칸 CBV, 2 표 CBV, 3 루트 상수, 4 루트·칸 SRV, 5 표 버퍼 SRV), 4 칸, 5 루트 인자 번호 + 1(0 = 표), **6·7 GPU VA**, **8 바이트**, 9 힙 표시(CPU가 봄 \| 배치 별칭 << 1 \| CPU 매핑 있음 << 2 \| 볼륨 << 3), 10 읽기 hr, **11~14 owner 버퍼의 앞 16바이트**, **15~18 힙 CPU 쪽의 앞 16바이트**(없으면 `ffffffff` 넷).

두 벌을 찍는 까닭이 있습니다. 우리 UMD는 CPU가 보는 힙을 사설 사본으로 두고, 제출이 참조하는 칸만 제출 때 GPU 쪽으로 올립니다(`umd_gpuva_windows.c` `CopyHeld` 1388~1500, 차례 1 표). 그래서 두 벌이 다르면, 그것이 바로 "Godot이 쓴 값이 GPU에 아직 없다"는 단서입니다. 다만 프레임의 첫 제출 전에는 정상이어도 다를 수 있습니다. 그래서 256·1024번째 그리기(뒤 프레임)도 찍습니다.

**Godot이 버퍼를 올리는 방식** (Godot 4.7 `drivers/d3d12/rendering_device_driver_d3d12.cpp`, 차례 1에서 읽은 줄):
- 장면 데이터·인스턴스 데이터 같은 **동적 지속 버퍼**는 UPLOAD 힙에 두고, 만들 때 한 번만 Map한 채 프레임마다 씁니다(903~911, 946~955).
- 그 버퍼는 루트 CBV·SRV로 `주소 + 크기 × 프레임`에 묶습니다(4851~4862). 즉 **프레임마다 바뀌는 링 버퍼이고, 루트 뷰의 오프셋이 큽니다.**
- 균일 집합의 UBO는 표 안의 CBV입니다(3503~3514).
- 버퍼는 D3D12MA가 힙에 배치한 자원입니다.
- 시험 단계 `g-dynamic-persistent`(DXBC)와 `x-sm6-*`(DXIL, 계속 Map한 UPLOAD 인스턴스 버퍼를 루트 SRV로)는 통과했습니다. 그러나 둘 다 **프레임 오프셋이 0인 첫 칸**만 썼습니다. E의 영수증 칸 6·7(VA)과 칸 11~18이 Godot의 실제 오프셋과 내용을 보여 줍니다.

### 이번에 고친 것 / 고치지 않은 것

| 무엇 | 상태 |
|---|---|
| UMD | 바꾼 단계의 루트 묶기 거절 고침(A). DIAG `0x200`·`0x400` 영수증. DIAG가 0이면 동작은 2791과 같음 |
| winsys | `AgxD3d12OwnerBufferRead`, `AgxD3d12OwnerNoteDraw`, 렌더 제출 훅 `AgxWin32RenderSubmitHook`(기본 꺼짐) |
| KMD·ICD | 바뀌지 않음 |
| 색 패스가 비는 원인 | **미확정.** 이번 판의 바꿔치기(`0x145`·`0x1c5`)와 `0x200`·`0x400`이 정점 쪽·픽셀 쪽과 버퍼 내용을 가립니다 |

`P54-driver.diff`는 바탕 2787(커밋 777bb6a) 대비 차례 1~5를 합한 차이입니다.

### 빌드 기록 (차례 5)

`build-p54.sh`(기본 판 2792)를 처음부터 한 번 돌렸습니다(실행 이름 `j274p54-11271439`, 2026-11-27 14:39~14:48). 16단계 모두 rc=0이고 prlctl 재시도는 없었습니다.
- 패키지: DriverVer 30.0.2792.0, `Package versions coherent: 30.0.2792.0`, STAMPINF/INF2CAT/SIGN 0, INFVERIF_RC 1627.
- ICD: `COMPILE_PASS 26 warnings=69`, `EXPORTS_DRV 19/19`.
- 16단계: dxc 12개 모두 0, `DXIL_HEADER_OK=True`.
- UMD 셋(ARM64·x64·x86)에 `measure-d3d12-pass-submit`와 `measure-d3d12-bind-dump` 문자열이 있습니다. 패키지의 assert 검사도 통과했습니다.
- 결과물은 `vm-share/media/nwoas/out/j274-full-20261127-1439-p54`이고, 전체 출력은 `build-logs/p54t5-build-2792-1439.txt`, 배달 목록은 같은 폴더의 `delivery-p54.json`(10개 파일)입니다.

| 파일 | 바이트 | sha256 |
|---|---|---|
| AppleAgxOpenGL64.dll (ARM64 ICD) | 18406400 | `d238a2d80eabacf5d0e896a552de9d80e7d0a8fedfbe3e9ccb4ef783a406af13` |
| AppleAgxRenderAdmission.sys | 654096 | `e68ca3ac8294020c949f2d8dcd93e82e5424e003b9d45981759d672e99fb96fe` |
| AppleAgxRenderAdmissionUmd.dll (ARM64X 전달) | 14848 | `7ef0424aab5832a090975658c4b67ee72cc04f820494ac2d2d3a6aa17d0d03e9` |
| AppleAgxRenderAdmissionUmdArm64.dll | 13548032 | `510f051fd6d0764ee08daec8020d67fa5480c79fa04f561c0d3afc662d19536e` |
| AppleAgxRenderAdmissionUmdX64.dll | 14117888 | `64caf96f294df16b912a022e855a57638dd6fac49a9fda2ab75b3d33be664195` |
| AppleAgxRenderAdmissionUmd32.dll (x86) | 13760512 | `878f08be28aa675f61dd03e63a9568a26ce3ea3ccb21aaf0ef4327186569cf8b` |
| AppleAgxRenderAdmission.arm64xwow.inf | 5824 | `8cfbcd9384990d3522347f644d2ae295691532978865d5ab3faba2cb85916c9c` |
| appleagxrenderadmission.cat | 5101 | `9efd2e34a047768af2bd56fd726842fc4f7ebecfc8c2a2e71e958e3adcff88ce` |
| nwd3d12_godotinit-arm64.exe (결과물 폴더 맨 위, 패키지 밖) | 292864 | `f2f60149bec74e5d3fbea250f9dc4fcad3789820879755907598af5aef1b79e6` |
| nwd3d12_godotinit-x64.exe | 301056 | `ef7a54aed7dfdee2b6266a37217ad2fdf14dc454ddb0abf431df3c98332eb264` |
| nwgl_probe.exe (P53) | 292352 | `4f4e8aed9e8d15fed675ac4e75526cc80d90aaaee673a1ce69992355462f93b8` |
| nwd3d11_copy-arm64.exe (P49) | 165376 | `40caf7e126c9f94f6f626faf763484cd93599c193be9ea3499dd5c7a90b15b95` |
| nwd3d11_copy-x64.exe (P49) | 179712 | `ba4251ed6d04796819ffed8dd21e83689dfa3cffa84a50d4f538185cca8e1121` |

시험 프로그램은 결과물 폴더의 exe 둘을 VM 로그인 사용자 세션의 WARP로 돌렸습니다(전문 `build-logs/p54t5-probe-vm-warp.txt`).

| 실행 | arm64 | x64 |
|---|---|---|
| 변수 없음 | `passed=71 failed=0 removed=0x00000000 result=PASS` | 같음 |
| `--diag-swap 0x145` | `x-sm6-diag-swap` PASS, `passed=5 failed=0` | 같음 |
| `--diag-swap 0x1c5` | 같음 | 같음 |

`--diag-swap`의 WARP 결과는 바꾸지 않은 쪽 기대(`expected_swap=0x0`, 빨강·녹색)입니다.

**VM에는 우리 드라이버가 없습니다.** 그래서 이것은 시험 프로그램이 맞게 짜였다는 확인뿐입니다. 2792 UMD의 새 코드는 한 번도 돌지 않았습니다: 바꿔치기 고침, 제출 훅, 버퍼 읽기. 개발 중 VM 폴더 `C:\agx\p54t5-godotinit-dev`는 출력을 `build-logs/p54t5-probe-vm-dev-runs.txt`로 옮긴 뒤 지웠습니다.

### 아직 모르는 것 (`P54-HW-REQUEST.md`)

- 실기에서 `x-sm6-diag-swap`(`0x145`·`0x1c5`)이 PASS인지. A의 원인 풀이가 맞는지를 이것이 가립니다.
- Godot 색 패스에서 바꿔치기 결과(`0x145`·`0x1c5`)로 가르는 정점 쪽·픽셀 쪽.
- `measure-d3d12-pass-submit`로 이은 색 패스 제출의 그리기 수·정점 수와 GPU 구간.
- `measure-d3d12-bind-dump`의 GPU 쪽·CPU 쪽 내용이 같은지(업로드 쪽인지).

## P54 차례 6 (판 2793) — 정점 쪽을 둘로 가르는 시험 단계 아홉 개와, 색 패스 그리기가 정점 단계에 넘기는 값의 영수증

결론: **원인은 아직 찾지 못했습니다. 그래서 동작을 바꾸는 고침은 넣지 않았습니다.** 2792 실기로 원인이 정점 쪽으로 좁혀졌습니다(`P54-HW-RESULTS.md` 6차: PS를 자홍 단색으로 바꾸고 깊이·컬링을 꺼도 RT0가 비었음). 이번 판은 정점 쪽을 둘로 가릅니다.
- **(가) 정점·인덱스 가져오기:** 큰 버퍼 중간의 VB·IB, 배치 자원, StartIndex·BaseVertex·StartInstance.
- **(나) VS 계산:** 루트 SRV의 큰 오프셋, 루트 상수로 받은 인스턴스 색인, 표 CBV·루트 CBV의 큰 오프셋과 실제로 쓰이는 행렬.

시험 단계로 넣은 것은 위 둘입니다. Godot의 색 패스 그리기에서는 **DIAG `0x800`** 영수증이 다음을 GPU 쪽에서 읽어 찍습니다.
- 그리기 인자.
- 첫 인덱스 3개와 그 정점 위치.
- 인스턴스 기록과 장면 행렬.
- 그것으로 UMD 안에서 계산한 첫 정점의 클립 좌표.

VM WARP에서 시험 프로그램은 arm64·x64 모두 81/81입니다(71 + `y-setup` + `y-*` 아홉). 모든 것은 [빌드만, 실기 전]입니다.

### A. 시험 단계 `y-*` (`godot_stages_dxil.inc` `BigStages` 352~, 부르는 곳 712)

Godot은 D3D12MA로 여러 메시의 VB·IB를 큰 버퍼·힙 안에 두고 오프셋으로 그립니다. 2789 `draw-state`의 VB0 오프셋은 `0x470000`, IB 오프셋은 `0x490000`이었습니다. 지금까지의 단계는 오프셋 0 근처만 썼습니다.

공통 조건:
- SM 6 VS(`vs_main`, `PUSH8`)와 PS(`ps_one`), Godot 레지스터 번호, 루트 상수 8 dword를 씁니다.
- 정점 요소는 형식 6·0x0b·0x10, 보폭 12·8·8을 칸 0·1·2에 둡니다. 단, 화소 값은 칸 0(위치)에만 기대고, 형식 0x0b·0x10은 가져오기만 할 뿐 화소에 영향이 없습니다.
- 판정: 인스턴스 0이 (16, 32)에서 빨강, 인스턴스 1이 (48, 32)에서 녹색, 구석은 지운 색.
- 행렬을 옮기는 두 단계(x + 1)는 (16, 32)가 지운 색, (48, 32)가 빨강입니다.

| 단계 | 갈래 | 하는 일 | 실기에서 FAIL이면 |
|---|---|---|---|
| `y-vb-ib-offset` | (가) | 8 MB DEFAULT 버퍼의 0x470000에 VB0, +0x8000에 VB1, +0xc000에 VB2, 0x490000에 IB16 | 큰 뷰 오프셋 |
| `y-placed-vb-ib` | (가) | 8 MB 버퍼 힙의 0x470000·0x490000에 놓은 배치 버퍼 둘(D3D12MA 방식), 뷰 오프셋 0 | 힙 깊숙한 배치 자원 |
| `y-start-index` | (가) | IB 앞에 범위 밖 인덱스 6개, StartIndexLocation 6 | StartIndex |
| `y-base-vertex` | (가) | 정점 0~3을 화면 밖에 두고 4~7에 사각형, BaseVertexLocation 4 | BaseVertex |
| `y-start-instance` | (가) | StartInstanceLocation 1 (D3D12에서 SV_InstanceID는 그래도 0부터) | SV_InstanceID에 시작 인스턴스가 섞임 |
| `y-inst-root-offset` | (나) | 인스턴스 버퍼를 계속 Map한 4 MB UPLOAD 링에 두고, 루트 SRV를 +3 MB에, 인스턴스 색인 5(루트 상수) | 큰 루트 SRV 오프셋 |
| `y-inst-index` | (나) | 인스턴스 색인 0x119(2792 bind-dump에서 Godot이 쓴 값), 루트 SRV 오프셋 0 | 큰 인스턴스 색인 |
| `y-scene-table-offset` | (나) | 장면 CBV(표)를 버퍼의 1.5 MB에, x를 +1 옮기는 행렬 | 표 CBV 오프셋, 행렬이 VS에 닿는지 |
| `y-scene-root-cbv` | (나) | 장면 CBV를 루트 CBV로, 버퍼의 2 MB에, 같은 행렬(루트 서명에 루트 CBV를 더한 변형) | 큰 루트 CBV 오프셋 |

WARP 값(`build-logs/p54t6-probe-vm-warp.txt`):
- 옮기지 않은 단계: `inst0=1,0,0,1 inst1=0,1,0,1`.
- 옮긴 두 단계: `inst0=0.200,0.298,0.451,1 inst1=1,0,0,1`.

### B. DIAG `0x800` — 대상 PSO 그리기가 정점 단계에 넘기는 것 (`DiagDrawFetch`, `agx_d3d12_ddi.cpp` 7489~7650, 부르는 곳 7674)

대상 PSO(DIAG 대상 규칙, Forward+는 `APPLE_AGX_D3D12_DIAG_TAG=2c296d4b`)의 1·2·256·1024번째 그리기마다 다섯 줄을 찍습니다. 칸은 `qpc=` 뒤 0부터입니다.

| 줄 | 칸 |
|---|---|
| `measure-d3d12-draw-args` | 0 PS 태그, 1 대상 그리기 번호, 2 IndexCount(VertexCount), 3 InstanceCount, 4 StartIndex(StartVertex), 5 BaseVertex, 6 StartInstance, 7 인덱스 크기(0 = 인덱스 없음), 8·9 IB VA, 10 IB 뷰에서 그 힙 끝까지의 바이트, 그다음 VB0·VB1·VB2마다 VA lo·hi, 보폭, 힙 끝까지의 바이트(11~22) |
| `measure-d3d12-draw-fetch` | 0 태그, 1 번호, 2 hr, 3~5 첫 인덱스 셋(StartIndex부터), 그다음 정점마다 {입력 레지스터 0 요소의 형식, 그 정점의 앞 12바이트 세 단어}(6~17). 정점 = 인덱스 + BaseVertex |
| `measure-d3d12-draw-instance` | 0 태그, 1 번호, 2 hr, 3 루트 상수의 CB 칸, 4 push[0](Godot의 인스턴스 색인), 5 루트 SRV 칸, 6·7 그 VA, 8~27 인스턴스 기록(push[0] × 176)의 앞 80바이트: 0·16·32 모델 행 셋, 48 AABB 위치, 64 AABB 크기 |
| `measure-d3d12-draw-cbv` (둘) | 0 태그, 1 번호, 2 CB 칸, 3 바이트 오프셋, 4 hr, 5~20 16단어. 오프셋 0 = 레지스터 0~3(투영, 열), 오프셋 176 = 레지스터 11~14(뷰 행 셋 + 하나) |
| `measure-d3d12-draw-clip` | 0 태그, 1 번호, 그다음 float 비트로 local xyz(위치 × AABB 크기 + AABB 위치), world xyz(모델 행 · (local, 1)), view xyz(레지스터 11~13 · (world, 1)), clip xyzw(투영 열 × (view, 1), y 부호 뒤집음) |

**셈은 2c296d4b VS를 따릅니다.** 근거는 `p54t4-shaders/pso-4408-20-2c296d4b-vs.ll`의 다음 줄입니다.

| 셈 | `.ll` 줄 |
|---|---|
| local | 156~176 |
| 모델 행 | 289~301 |
| 모델 × 뷰 | 598~648 |
| 뷰 위치 | 727~740 |
| 투영과 y 뒤집기 | 765~801 |

- 인스턴스 표시 비트 4가 꺼진 보통 길만 따랐습니다(307~311). 그래서 이 셈은 w ≤ 0, NaN, 크기의 자릿수를 보는 데 쓰고, 정확한 화소에는 쓰지 않습니다. 원 단어가 함께 찍혀 다시 셀 수 있습니다.
- 장면 CBV 칸은 `APPLE_AGX_D3D12_DIAG_SCENE_SLOT`(기본 2)입니다. 2c296d4b VS의 상수 버퍼를 (공간, 레지스터) 순서로 놓으면 셋째가 `scene_data_block`(cb100000000)입니다. **mobile의 VS는 받아 두지 않아서 칸도 셈도 맞는지 모릅니다.**
- 읽는 법: 정점 위치(fetch 칸 7~9 등)가 0·NaN·터무니없는 값이면 가져오기 쪽, 정상이면 VS 쪽입니다. VS 쪽이면 clip의 w ≤ 0, NaN, |x|·|y| ≫ w가 그다음 단서입니다.

### C. GPU 쪽 읽기를 GPU 복사로 (`AgxD3d12OwnerBufferRead`, `agx_d3d12_windows.cpp` 3260~3305)

2792는 대상 버퍼의 자기 매핑을 `buffer_map`으로 읽었습니다. 그래서 CPU가 보는 힙에서는, GPU가 실제로 가져가는 값이 아니라 CPU 쪽 사본을 읽었을 수 있습니다. 2792 bind-dump에서 종류 3·4의 "GPU 쪽"과 "CPU 쪽"이 늘 같았던 것은 그 때문일 수 있습니다.

2793부터는 다음 순서로 읽습니다.
1. 대상의 4바이트 맞춘 구간을 GPU 복사(`AgxD3d12OwnerCopy`)로 새 CPU 가시 버퍼에 옮깁니다.
2. 그 버퍼를 `buffer_map`으로 읽습니다(Asahi가 복사 배치를 내보내고 기다림).

DIAG `0x400`의 칸 11~14도 이 값이 됩니다. **다만 UMD는 제출이 참조하는 칸을 제출 때 올리므로(`CopyHeld`), 이 복사도 원본 칸을 참조해 같은 업로드를 거칩니다.** 그래서 "CPU가 쓴 칸이 그리기 제출에서 빠졌는가"는 이 읽기로 가려지지 않습니다. 그것은 A의 `y-inst-root-offset`·`y-inst-index`가 실기에서 가립니다.

### D. G10c `8007000e` (진단 실패) — 한 줄 원인 (가설)

**가설:** DIAG `0x1c5`는 대상 PSO(`2c296d4b`)의 VS를 "정점 3개마다 뷰포트 전체를 덮는 삼각형"으로 바꿉니다. 그래서 색 패스 그리기 371개의 정점 × 인스턴스 합 3,276,150(2792 pass-submit)이 **화면 전체 삼각형 약 109만 개**가 됩니다. 이것이 TVB·파라미터 버퍼와 그 뒤 RT0 읽기(`texture_map`의 스테이징)의 메모리를 넘겨 `E_OUTOFMEMORY`(`8007000e`)·`reject-cpu-pool-map`·장치 제거로 이어졌다고 봅니다. 확인하지 않았고, 진단용 스위치이므로 고치지 않았습니다. 시험 프로그램의 `x-sm6-diag-swap 0x1c5`(인덱스 6개)는 실기에서 통과했습니다.

### 이번에 고친 것 / 고치지 않은 것

| 무엇 | 상태 |
|---|---|
| UMD | DIAG `0x800` 영수증(B). DIAG가 0이면 동작은 2792와 같음 |
| winsys | `AgxD3d12OwnerBufferRead`를 GPU 복사로(C, DIAG에서만 부름) |
| KMD·ICD | 바뀌지 않음 |
| 색 패스가 비는 원인 | **미확정.** 코드에서 확인한 것: IB 오프셋은 StartIndex로 접힘(`AgxD3d12OwnerDraw` `range.start += IndexOffset / IndexSize`), VB 오프셋은 `buffer_offset`, 뷰의 SizeInBytes는 기록하지 않고 힙 끝까지 씀(더 너그러움, 원인 아님), 루트 SRV는 크기 없이 힙 끝까지의 R32_UINT 버퍼 뷰, CBV는 64 KiB까지. 이 가운데 그림을 비게 할 자리는 찾지 못함. A·B가 실기에서 가립니다 |

`P54-driver.diff`는 바탕 2787(커밋 777bb6a) 대비 차례 1~6을 합한 차이입니다.

### 빌드 기록 (차례 6)

`build-p54.sh`(기본 판 2793)를 두 번 처음부터 돌렸습니다. 둘 다 16단계 모두 rc=0입니다.

| 실행 이름 | 결과물 | 쓸지 |
|---|---|---|
| `j274p54-11271514` | `out/j274-full-20261127-1514-p54`, 기록 `build-logs/p54t6-build-2793-1514.txt` | **쓰지 마십시오.** 클립 셈(뷰 행렬을 레지스터 11~13으로), GPU 복사 읽기, `y-placed-vb-ib` 단계가 들어가기 전의 소스입니다 |
| **`j274p54-11271524`** (15:24~15:33) | **`out/j274-full-20261127-1524-p54`**, 기록 `build-logs/p54t6-build-2793-1524.txt`, 배달 목록 `delivery-p54.json`(10개 파일) | 이것을 씁니다. 1단계에서 prlctl 작업 오류로 한 번 다시 돎 |

`-1524` 빌드의 확인 사항:
- 패키지: DriverVer 30.0.2793.0, `Package versions coherent: 30.0.2793.0`, STAMPINF/INF2CAT/SIGN 0, INFVERIF_RC 1627.
- ICD: `COMPILE_PASS 26 warnings=69`, `EXPORTS_DRV 19/19`.
- 16단계: dxc 12개 모두 0, `DXIL_HEADER_OK=True`.
- UMD 셋(ARM64·x64·x86)에 `measure-d3d12-draw-clip` 문자열이 있고, 패키지의 assert 검사도 통과했습니다.

| 파일 | 바이트 | sha256 |
|---|---|---|
| AppleAgxOpenGL64.dll (ARM64 ICD) | 18406400 | `71577221501972ea32b9f199df591da5e66dea066838f04591363a89ab66962c` |
| AppleAgxRenderAdmission.sys | 654096 | `36df4c85617ecea31fc5089201eec00d6f6e41925704b74a630aa62d24fc7523` |
| AppleAgxRenderAdmissionUmd.dll (ARM64X 전달) | 14848 | `a8bcef53efd05dda2c53dbb451b97c638c99cc2310f2e63eaf437fbec5ebe33f` |
| AppleAgxRenderAdmissionUmdArm64.dll | 13551104 | `b29619cb58d36e4162aa75f17eb8e3caa657ffbea63dd282bad358ee1e7b5f6c` |
| AppleAgxRenderAdmissionUmdX64.dll | 14120960 | `be0f9bf6b8c5916b21fc84129dff7075d6609cb5a197737b269aa30df9fce39b` |
| AppleAgxRenderAdmissionUmd32.dll (x86) | 13763584 | `f0f23cd254ebb1e108fa388d1c4c87233413d89da1f319f28d9ba3470d81cf09` |
| AppleAgxRenderAdmission.arm64xwow.inf | 5824 | `e825777edc13bb11824eef52312d2f51aa35e5c469f825a57c0e8af00342ee77` |
| appleagxrenderadmission.cat | 5101 | `7d412048c4702b0792efa281792bab61a3544e1d63cc0296468b463c877ce3ad` |
| nwd3d12_godotinit-arm64.exe (결과물 폴더 맨 위, 패키지 밖) | 300032 | `e1cdf9690aea7c6941c9b5543dccda1f0a3e80a7a0aa86452ebfa2440dcca207` |
| nwd3d12_godotinit-x64.exe | 307712 | `f127e9bb9c1b3fed76519e104ff349f74ce59122d4ff4c94bbc4447dc2a24f0b` |
| nwgl_probe.exe (P53) | 292352 | `f13d6e4a5dc8214f2b20165a39e5b96dae36666d94d5df0ce88bb6d9eae2c37e` |
| nwd3d11_copy-arm64.exe (P49) | 165376 | `ad6ff2bbca73f1904aade59790dc624ef50e970c1c786ffd4852eacc668f9357` |
| nwd3d11_copy-x64.exe (P49) | 179712 | `4b628e6331875112c7c6e2e4d867b289a865f10bcf74307565b1957b5aa097ac` |

시험 프로그램은 결과물 폴더의 exe 둘을 VM 로그인 사용자 세션의 WARP로 돌렸습니다(`--warp --timeout 240`, 전문 `build-logs/p54t6-probe-vm-warp.txt`). arm64·x64 모두 `passed=81 failed=0 removed=0x00000000 result=PASS`입니다.

**VM에는 우리 드라이버가 없습니다.** 그래서 이것은 시험 프로그램이 맞게 짜였다는 확인뿐이고, 2793 UMD의 새 코드(DIAG `0x800`, GPU 복사 읽기)는 한 번도 돌지 않았습니다. 빌드가 됐다는 것이 Godot이 그린다는 뜻도 아닙니다. 개발 중 VM 폴더 `C:\agx\p54t6-godotinit-dev`·`C:\agx\p54t6b-godotinit-dev`는 출력을 `build-logs/p54t6-probe-vm-dev-runs.txt`·`p54t6b-probe-vm-dev-runs.txt`로 옮긴 뒤 지웠습니다.

### 아직 모르는 것 (`P54-HW-REQUEST.md`)

- 실기에서 `y-*` 아홉 가운데 FAIL인 단계가 있는지. 있으면 그것이 가져오기 쪽인지 VS 쪽인지를 바로 말해 주고, 다음 차례의 고칠 자리가 됩니다.
- Godot 색 패스 첫 정점의 위치(`draw-fetch`)와 클립 좌표(`draw-clip`).
- 모두 정상이면 남는 것은 래스터·클립 쪽입니다(깊이 자르기와 `depth_clamp`, 차례 5 D의 가설).

## P54 차례 7 (판 2794) — 변환 결과를 실기에서 떨구는 스위치, 원래 Godot VS에 대한 NIR 진단 둘, 깊이 선행 패스의 깊이 영수증

결론: **원인은 아직 찾지 못했고, 동작을 바꾸는 고침은 없습니다.** 2793 실기(`P54-HW-RESULTS.md` 7차)로 다음이 확정됐습니다.
- Godot 색 패스의 입력(그리기 인자, IB·VB, 정점 위치, 인스턴스 행렬, 장면 행렬)은 GPU 쪽에서도 정상입니다.
- UMD가 CPU로 셈한 첫 정점의 클립 좌표도 화면 안입니다.
- 그래서 남은 것은 **우리 변환 경로가 만든 VS가 GPU에서 내는 결과, 또는 그 뒤 래스터**입니다.

이번 판은 그것을 실기 한 번에 보도록 세 가지를 한 판에 넣었습니다.
1. **번역 결과 덤프**: SPIR-V, 앞단 NIR, Asahi가 전처리한 NIR, 셰이더 정보·UVS 배치·기계어.
2. **원래 Godot VS에 대한 NIR 진단 둘**: DIAG `0x1000`(위치만 덮어씀), `0x2000`(위치 외 출력 0).
3. **깊이 선행 패스 뒤 깊이 버퍼 영수증**: DIAG `0x4000`.

그리고 Godot VS 입출력 배치를 따르는 시험 단계 `x-sm6-godot-io`를 넣었습니다. VM WARP는 arm64·x64 모두 82/82입니다. 모든 것은 [빌드만, 실기 전]입니다.

### A. 번역 결과 덤프 `APPLE_AGX_D3D12_DUMP_TAG`

대상 PSO는 PS 태그로 고릅니다. 16진 최대 8개를 쉼표나 빈칸으로 나열하거나, `all`을 줍니다(`agx_d3d12_ddi.cpp` `D3d12DumpTag` 5494~5520). UMD는 `CompileGraphics`에서 그 PSO의 `AgxD3d12OwnerCreateGraphics` 앞뒤로 owner에 진단 범위를 둡니다(`AgxD3d12OwnerSetDiagScope`, 5702~5704). owner는 그 범위 안에서 번역하는 VS·PS마다 아래 파일을 씁니다.

파일 위치는 `APPLE_AGX_D3D12_SHADER_DUMP_DIR`(없으면 `%TEMP%\agx-d3d12-shaders`)이고, 이름 앞부분은 `t<PS 태그>-p<pid>-n<순번>-s<Mesa 단계: 0 VS, 4 FS>`입니다.

| 파일 | 내용 | 만드는 곳 |
|---|---|---|
| `.spv` | dxil-spirv가 낸 SPIR-V | `agx_dxil_to_nir.c` 1045~1046의 훅 `agx_dxil_spirv_hook` → `agx_d3d12_windows.cpp` `diag_spirv_hook` |
| `-frontend.nir` | Asahi에 넘기는 번역 NIR. NIR 진단 전, Asahi 낮추기 전 | `diag_before_create` 4231, `dxbc_nir_print_file`(`dxbc_to_nir.c` 4305) |
| `-agx.nir`, `-agx-early.nir` | Asahi 전처리(`agx_preprocess_nir`)를 거친 NIR. CSO의 `serialized_nir`·`early_serialized_nir`를 되살려 출력 | `agx_win32_gpuva_batch.c` `AgxWin32DumpShaderCso` 468 |
| `-info.txt` | 아래 목록 | 같음 |
| `-v<n>.bin` | 변형마다 기계어(`binary_size` 바이트) | 같음 |

`-info.txt`에 적는 것(변형마다):
- `agx_shader_info`: binary/main 크기, push 수, GPR, 출력 마스크, `writes_layer_viewport`, `nonzero_viewport`.
- **UVS 배치**: 쓰는 varying 슬롯, 위치·varying·점 크기·레이어/뷰포트·클립 거리 그룹의 오프셋, 슬롯별 성분 수.
- push 범위와 읽는 정점 속성 성분.
- CSO 쪽 정보: flat·linear 입력 마스크, 컬 거리 크기.

그 밖의 처리:
- 600 KB를 넘는 파일은 `.000`, `.001`, …(각 600 KB)로 나누고 전체 파일은 지웁니다(`diag_split`). 색 패스 PS의 NIR 글은 수 MB라 여러 조각이 됩니다.
- 영수증 `measure-d3d12-translate-dump` {PS 태그, 단계, 순번, 쓴 파일 수, 앞단 NIR 바이트, SPIR-V 바이트, 적용한 NIR 진단(2 위치, 4 출력 0)}(`diag_after_create` 4250).
- AGX 디스어셈블리는 넣지 못했습니다. UMD에 디스어셈블러(`agx_disassemble`)가 없습니다(맵 파일에는 IR 출력 `agx_print_shader`뿐이고, 그것은 컴파일 중에만 씀). 대신 기계어 `.bin`을 남깁니다.
- `nir_print_shader`는 패키지 UMD에 들어 있습니다(2793 `symbols/*.map`: `libnir:nir_print.c.obj`, ARM64·x64). `dump_shader_nir`의 "UMD에 nir_print가 없다"는 옛 주석(EXP1997/1999)은 지금 빌드와 맞지 않습니다.

### B. NIR 진단 DIAG `0x1000`·`0x2000` (원래 Godot VS, 그리기는 그대로)

대상 PSO(DIAG 대상 규칙 또는 `APPLE_AGX_D3D12_DIAG_TAG`)의 **원래 DXIL VS**를 번역한 NIR에, 마지막 출력 저장 뒤로 저장 하나를 더합니다(`dxbc_to_nir.c` 4240~4300). `dxbc_nir_finalize`가 끝난 NIR에서 출력은 아직 변수이고, 끝에서 한 번 저장됩니다(`nir_lower_io_vars_to_temporaries`, `dxbc_to_nir.c` 3820~3828). 그 뒤 io 낮추기는 Asahi 전처리에서만 합니다(DXIL 경로의 tess 예외 `agx_dxil_to_nir.c` 1178 제외). 그래서 덧붙인 저장이 마지막 값이 됩니다.

| 비트 | 하는 일 | 쓰는 법 |
|---|---|---|
| `0x1000` | 위치 출력만 정점 ID로 덮어씀: (id == 1 ? 3 : −1, id == 2 ? 3 : −1, 0.5, 1). **정점 1과 2를 함께 가진 삼각형만** 뷰포트를 덮고, 나머지는 면적 0. 2792 G10c(`0x1c5`, 삼각형마다 화면 전체 → `8007000e`)처럼 화면 전체 삼각형이 수십만 개 생기지 않게 함. 다른 출력·계산은 그대로 | `0x1145`(+ `0x40` 자홍 PS, `0x1` 깊이 끔, `0x4` 컬링 끔, `0x100` RT0 평균) |
| `0x2000` | 위치 외의 모든 VS 출력에 0을 씀(벡터·스칼라·그 배열). 위치는 원래 셈 | `0x2145` |
| 둘 다 | | `0x3145` |

- NIR 진단을 받은 PSO는 `pso-state` 마지막 칸에 `0x20000000`이 더해집니다.
- min/max 샘플러 변형(`MinmaxVariant`)을 다시 만들 때는 진단 범위가 없어 적용되지 않습니다. Godot의 색 패스는 그런 샘플러를 쓰지 않는 것으로 봅니다(확인 전).

읽는 법(자홍 PS와 함께):

| `0x1145` | `0x2145` | 뜻 |
|---|---|---|
| 자홍 나옴 | — | VS는 돌고 래스터·출력 병합은 됨 → **원래 VS의 위치 값**이 틀림(덤프의 `-agx.nir`·`-info.txt`로 따라감) |
| 안 나옴 | 나옴 | 위치 외 출력(레이어·뷰포트 색인·클립 거리·점 크기, 또는 varying 배치) 쪽 |
| 안 나옴 | 안 나옴 | VS 실행 자체나 링크, 또는 래스터 쪽 |

시험 프로그램 `x-sm6-diag-swap`이 같은 비트의 실기 기대값을 가집니다. `NWGI_DIAG_SWAP=0x1045`이면 전부 자홍, `0x2045`이면 두 인스턴스만 자홍(`godot_stages_dxil.inc` `DiagSwapStage`). Godot 실행 전에 이것부터 돌려, 바꾼 진단 자체가 실기에서 맞는지 먼저 봅니다.

### C. DIAG `0x4000` — 깊이 전용 패스 뒤의 깊이 버퍼 (`DiagDepthAverage`, `agx_d3d12_ddi.cpp` 7706~7776)

RT가 없고 DSV가 있으며 깊이 쓰기가 켜진 그리기가 대상입니다. Godot의 깊이 선행 패스 `313e3dde`·`38203963`과 그림자·아틀라스 패스가 여기에 듭니다. 그 패스가 끝난 뒤(다른 DSV나 깊이 전용이 아닌 그리기 직전) 깊이 텍스처를 읽습니다(winsys `AgxD3d12OwnerDepthAverage` 3306, 형식의 `unpack_z_float`). 깊이 텍스처마다 1·2·64·256번째 패스를 읽고, 최대 64줄입니다.

`measure-d3d12-depth-average` {마지막 PS 태그, DSV 형식, 그 텍스처의 패스 번호, hr, pipe 형식, 너비, 높이, **평균 깊이 ×10⁶**, **(0,0)과 다른 화소 수**, (0,0) 깊이 ×10⁶, 최소, 최대 ×10⁶, 정확히 0인 화소 수, 정확히 1인 화소 수}.

Godot은 역방향 깊이라 지우기 값이 0입니다. 선행 패스가 아무것도 못 썼으면 "다른 화소 0, 0인 화소 = 전부"입니다.

### D. 시험 단계 `x-sm6-godot-io`

Godot 색 VS(`2c296d4b`)의 입출력 배치를 따른 단계입니다.
- 입력: `TEXCOORD0`·`TEXCOORD1`·`TEXCOORD4`(셋째 요소의 의미 색인이 4, 레지스터는 2).
- 출력: `TEXCOORD0~2`(linear), `TEXCOORD3`(nointerpolation uint), 그다음 **마지막 행(4)에 `SV_Position`**.
- 위치: 3 행 인스턴스 행렬과 장면 행렬로 셈.
- 판정: 인스턴스 0 빨강, 1 녹색(`godot_sm6.hlsl` 끝, `godot_stages_dxil.inc` 6번 블록 7번째).

WARP에서 PASS입니다. 톤매핑 VS(`0f61f582`, 보임)도 `SV_Position`이 둘째 행이므로, "위치가 첫 행이 아니면 틀린다"는 가설은 이미 약합니다.

### E. 후보별 확인 정도 (지휘 세션 목록)

| 후보 | 이번에 본 것 | 판정 |
|---|---|---|
| VS 출력이 많을 때 varying 슬롯 배정·링크 | 출력은 SPIR-V Location을 가진 변수로 Asahi에 감(A의 설명). 슬롯 배정은 Asahi(`agx_nir_lower_uvs`, `agx_uvs.h`). **코드는 끝까지 읽지 않음.** `-info.txt`의 UVS 배치와 `x-sm6-godot-io` 실기가 가림 | 미확정 |
| 64비트·정수 나눗셈·비트 연산 낮추기 | 2c296d4b VS에 `udiv`/`sdiv`/`urem`·64비트 연산 없음, `Ubfe` 둘은 상수 인자(`.ll` 381·383). 38203963 VS도 나눗셈·64비트 없음 | 이 VS에는 해당 없음 |
| `ByteAddressBuffer` Load4의 정렬 | VS의 읽기는 모두 `rawBufferLoad` mask 15, alignment 4, 오프셋 = 인스턴스 × 176 + 0/16/32/48/64/80/96(`.ll` 156~162, 289~307, 579). 원시 SRV는 R32_UINT 버퍼 뷰(`remap_srv`, `agx_dxil_to_nir.c` 240~248). 같은 꼴(Load4, 48바이트 보폭, 큰 색인 0x119, +3 MB 루트 SRV)은 `y-inst-*`가 실기에서 통과 | 원인 아님(실기 근거) |
| 행렬의 행/열 우선, `mul` 순서 | DXIL은 이미 스칼라 연산이라 변환기가 순서를 고를 일이 없음. CPU 셈(차례 6 B, `.ll` 그대로)의 클립 좌표가 화면 안 | 원인 아님 |
| `dx.op.loadInput` 성분 색인, 형식 0x0b | VS는 1행(TEXCOORD1)의 xyzw를 읽음(`.ll` 140~143). 2793 `draw-args`에서 VB1은 VB0와 **다른 뷰**(같은 버퍼 안, VB0 + 0x30, 보폭 8)이고 위치와 칸을 나누지 않음. 위치는 0행 xyz만 씀(서명의 의존 표 `output 0 depends on inputs: {0, 1, 2, 12}`) | 위치에는 영향 없음 |
| VS의 루트 상수 오프셋 | VS는 push 0행 .x만 읽음(`.ll` 145~148). 2792 bind-dump의 루트 상수 첫 dword(0, 1, 0xff, 0x119)와 2793 `draw-instance`가 그 값으로 맞는 인스턴스 기록을 읽음 | 원인 아님 |
| depth clip + depth clamp 동시 켜짐 | `rast.depth_clip_near/far = DepthClipEnable`, `rast.depth_clamp = 1`(`agx_d3d12_windows.cpp` `AgxD3d12OwnerCreateGraphics`). 2793 클립 z/w ≈ 0.001로 [0, 1] 안. Asahi의 클립 처리 코드는 읽지 않음 | 미확정(C·B가 가림) |

### F. Godot 요구 표 (차례 2 표에 더함)

| Godot가 쓰는 것 | 2793 실기까지 | 2794 |
|---|---|---|
| 큰 버퍼·힙 안의 VB·IB, 0이 아닌 StartIndex·BaseVertex·StartInstance | `y-*` 실기 통과 | 같음 |
| 루트 SRV 큰 오프셋, 인스턴스 색인 0x119, 표·루트 CBV 큰 오프셋 | `y-*` 실기 통과 | 같음 |
| 색 패스 입력(그리기 인자, 정점 위치, 인스턴스·장면 행렬) | GPU 쪽에서 정상(7차) | — |
| 색 패스 VS의 출력 → 화면 | **빈 그림** | 덤프(A), NIR 진단(B) |
| 깊이 선행 패스의 깊이 쓰기 | 본 적 없음 | DIAG `0x4000`(C) |
| VS 입출력 배치(TEXCOORD4 입력, 위치가 마지막 행, flat uint 출력) | 시험 없음 | `x-sm6-godot-io` |

### 이번에 고친 것 / 고치지 않은 것

| 무엇 | 상태 |
|---|---|
| UMD | `APPLE_AGX_D3D12_DUMP_TAG`, DIAG `0x1000`·`0x2000`·`0x4000`. DIAG와 덤프 변수가 없으면 동작은 2793과 같음 |
| winsys·DXIL·DXBC 변환기 | 덤프 훅·NIR 진단 함수·깊이 평균. 기본으로는 타지 않음 |
| KMD·ICD | 바뀌지 않음 |
| 색 패스가 비는 원인 | **미확정.** 2794 실기의 덤프와 NIR 진단이 가립니다 |

`P54-driver.diff`는 바탕 2787(커밋 777bb6a) 대비 차례 1~7을 합한 차이입니다.

### 빌드 기록 (차례 7)

`build-p54.sh`(기본 판 2794)를 처음부터 한 번 돌렸습니다(실행 이름 `j274p54-11271557`, 2026-11-27 15:57~16:08). 16단계 모두 rc=0이고, prlctl 작업 오류로 한 번 다시 돈 단계가 있습니다.
- 패키지: DriverVer 30.0.2794.0, `Package versions coherent: 30.0.2794.0`, STAMPINF/INF2CAT/SIGN 0, INFVERIF_RC 1627.
- ICD: `COMPILE_PASS 26 warnings=69`, `EXPORTS_DRV 19/19`. ICD 크기가 2048바이트 커졌는데, 같은 winsys(`agx_win32_gpuva_batch.c`)·DXBC 변환기 객체를 함께 링크하기 때문입니다.
- 16단계: dxc 14개 모두 0, `DXIL_HEADER_OK=True`.
- 패키지 assert 검사 `assert_paths 0`.
- UMD 셋에 `measure-d3d12-translate-dump`·`measure-d3d12-depth-average` 문자열이 있습니다. ARM64·x64 맵에 `AgxWin32DumpShaderCso`·`dxbc_nir_diag_vs_position`·`agx_dxil_spirv_hook`이 링크돼 있습니다.
- 결과물 `vm-share/media/nwoas/out/j274-full-20261127-1557-p54`, 전체 출력 `build-logs/p54t7-build-2794-1557.txt`, 배달 목록 `delivery-p54.json`(10개 파일).

| 파일 | 바이트 | sha256 |
|---|---|---|
| AppleAgxOpenGL64.dll (ARM64 ICD) | 18408448 | `4da838a666ba06537dc03195a80c7222336df11a9eb6d8a0156a89f27333cf69` |
| AppleAgxRenderAdmission.sys | 654096 | `236fe8d8ed4b6099c3428e41f63da503b12dd5c42d4a88f3b1d93801f4a69f77` |
| AppleAgxRenderAdmissionUmd.dll (ARM64X 전달) | 14848 | `51e0287f05169aaddd3826b2a1ccf53bfbffe8dcac5f4e84b9ef7631f86bbbae` |
| AppleAgxRenderAdmissionUmdArm64.dll | 13560320 | `5aa7990219b4ced37d472f07481df88a99bd43b86df625759b1d3432f65d083a` |
| AppleAgxRenderAdmissionUmdX64.dll | 14130688 | `cc892deab837805b94129b48860af4cb5d57c5d7a3b3f8d7fd4552728b60d148` |
| AppleAgxRenderAdmissionUmd32.dll (x86) | 13772288 | `3c77e0b5fbe859c9ceeebb266c3ab2d197d68edd18f2b583175fadce58187976` |
| AppleAgxRenderAdmission.arm64xwow.inf | 5824 | `745d0164f662fe1b4b24a6b724725e76d18f446f14256a37101da691ba44b9bb` |
| appleagxrenderadmission.cat | 5101 | `42f5bf4c1e4d981f79e3c9929de2237b5003fac708bf7f9a22a1cd01d561c7ed` |
| nwd3d12_godotinit-arm64.exe (결과물 폴더 맨 위, 패키지 밖) | 311808 | `c9cf04fc80c742f1ac8102ec2dddf61001561ca3f7518c5a7bcf5225e468ffc6` |
| nwd3d12_godotinit-x64.exe | 319488 | `7db5d1eeb511924da0d9dea7de4e2ed6abbc4f5cce43a7b75e2ee3faf8f9d944` |
| nwgl_probe.exe (P53) | 292352 | `ab3034f224d7ead7675d7bb796ac09625a7a38308725638873eb3d1e1eb931b2` |
| nwd3d11_copy-arm64.exe (P49) | 165376 | `27ca6e692b042535fb8f4641fef18fc1ab2f05a21555a7614a56b346209431c2` |
| nwd3d11_copy-x64.exe (P49) | 179712 | `7662f05877e8f0433c9d9c7b113657cd420984725079fb2ca4870a52771c7495` |

시험 프로그램은 결과물 폴더의 exe 둘을 VM 로그인 사용자 세션의 WARP로 돌렸습니다(전문 `build-logs/p54t7-probe-vm-warp.txt`).

| 실행 | arm64 | x64 |
|---|---|---|
| 변수 없음 | `passed=82 failed=0 removed=0x00000000 result=PASS` | 같음 |
| `--diag-swap 0x1045` | `passed=5 failed=0` | 같음 |
| `--diag-swap 0x3045` | `passed=5 failed=0` | 같음 |

`--diag-swap`은 WARP에서 바꾸지 않은 쪽 기대입니다.

**확인하지 못한 것이 많습니다.** VM에는 우리 드라이버가 없습니다. 그래서 2794 UMD의 새 코드는 한 번도 돌지 않았습니다.
- 덤프 파일 쓰기와 나누기.
- `nir_deserialize`로 되살린 Asahi NIR 출력.
- NIR 진단 두 패스가 Asahi 컴파일을 통과하는지.
- 깊이 읽기.

빌드가 됐다는 것은 이것들이 동작한다는 뜻이 아니고, Godot이 그린다는 뜻은 더욱 아닙니다. 개발 중 VM 폴더 `C:\agx\p54t7-godotinit-dev`는 출력을 `build-logs/p54t7-probe-vm-dev-runs.txt`로 옮긴 뒤 지웠습니다.

### 아직 모르는 것 (`P54-HW-REQUEST.md`)

- G12: NIR 진단이 시험 프로그램에서 기대대로 그리는지. 이것이 G14 결과를 믿을 근거입니다.
- G13: 선행 패스가 깊이를 썼는지, 그리고 덤프(특히 VS의 `-info.txt` UVS 배치와 `-agx.nir`)를 G12의 잘 그려지는 VS 덤프와 대조한 차이.
- G14: 위치만 바꾸면 그려지는지, 위치 외 출력을 0으로 하면 그려지는지.

## P54 차례 8 (판 2795) — Godot 4.7.2가 그리기를 내는 순서, 우리 UMD와의 대조, 그 순서를 흉내 낸 시험 단계 셋, Asahi에 넘긴 값의 영수증

결론: **원인은 아직 찾지 못했고, 동작을 바꾸는 고침은 없습니다.** 2794 실기(`P54-HW-RESULTS.md` 8차)로 셰이더 쪽은 배제됐습니다. NIR로 위치를 바꾼 원래 VS도 Godot에서는 그리지 못했고, 깊이 전용 패스도 모두 비었습니다. 그래서 이번에는 Godot 4.7.2의 D3D12 드라이버 원문을 받아 실제 호출 순서를 표로 정리하고, 우리 UMD가 그 순서에서 상태를 잃는 곳이 있는지 코드로 대조했습니다. 결함으로 확인된 곳은 없습니다.

대신 아래 둘을 넣었습니다.
- **시험 단계 셋(`z-*`)**: Godot의 순서를 흉내 냅니다.
- **영수증 `measure-d3d12-asahi-draw`(DIAG `0x8000`)**: 그 그리기가 Asahi에 실제로 넘긴 값을 찍습니다.

VM WARP는 arm64·x64 모두 86/86입니다. 모든 것은 [빌드만, 실기 전]입니다.

### A. Godot 4.7.2의 호출 순서

원문: `godotengine/godot` 태그 `4.7.2-stable`의 `drivers/d3d12/rendering_device_driver_d3d12.cpp`(6,417줄). VM에서 `curl`로 받았고, 사본은 `vm-share/media/nwoas/p54t4-shaders/godot-4.7.2-rendering_device_driver_d3d12.cpp`입니다.

| 단계 | Godot이 부르는 것 | 줄 |
|---|---|---|
| 명령 목록 시작 | `Reset`. 끝(`command_buffer_end`)에서 `pending_dyn_params = true`, PSO·루트 서명 기억을 지움, `descriptor_heaps_set = false` | 2626~2656 |
| 보조 명령 버퍼 | `D3D12_COMMAND_LIST_TYPE_BUNDLE`, `ExecuteBundle`. `API_TRAIT_SECONDARY_VIEWPORT_SCISSOR`는 false | 2565~2568, 2658~2664, 5864 |
| 렌더 패스 시작 | (향상된 배리어가 없거나 화면이면) `ResourceBarrier` 전이 → 시작 접근 DONT_CARE인 첨부물은 `DiscardResource` → `command_next_render_subpass`의 `OMSetRenderTargets`(빈 칸은 null RTV) → CLEAR인 첨부물은 `ClearRenderTargetView`·`ClearDepthStencilView`(사각형은 영역이 전체면 없음) | 4277~4395, 4635~4705, 4737~4788 |
| `BeginRenderPass`(ID3D12GraphicsCommandList4) | **쓰지 않음**(원문에 없음) | — |
| 뷰포트·시저 | 그리기 목록 시작 때 `RSSetViewports`·`RSSetScissorRects`(MinDepth 0, MaxDepth 1) | 4707~4735 |
| 파이프라인 바인드 | PSO가 바뀔 때만 `SetPipelineState`. 루트 서명 CRC가 바뀔 때만 `SetGraphicsRootSignature`. **토폴로지·블렌드 인자·스텐실 참조는 목록의 첫 바인드이거나 값이 바뀔 때만** `IASetPrimitiveTopology`·`OMSetBlendFactor`·`OMSetStencilRef` | 4790~4835 |
| 묶음 집합 | 동적 버퍼는 `SetGraphicsRootConstantBufferView/ShaderResourceView(주소 + 크기 × 프레임)`. 표는 `SetGraphicsRootDescriptorTable` | 4837~4877 |
| 정점 버퍼 | 바인드 때 뷰만 기억. 그리기 직전 `_bind_vertex_buffers`가 바뀐 경우에만 `IASetVertexBuffers`(PSO의 보폭으로) | 4943~4975, 4994~5004 |
| 인덱스 버퍼 | `IASetIndexBuffer`(크기 = 버퍼 끝까지) | 4977~4992 |
| 그리기 | `DrawIndexedInstanced` / `DrawInstanced` / `ExecuteIndirect` | 4879~4941 |
| 렌더 패스 끝 | 해소(resolve), 끝 접근 DONT_CARE인 첨부물은 `DiscardResource` | 4482~4633 |

### B. 가설 1~4와 우리 UMD의 대조 (`agx_d3d12_ddi.cpp`)

| 가설 | 확인한 것 | 판정 |
|---|---|---|
| 1. 한 번만 놓고 물려 쓰는 상태가 사라짐 | 토폴로지·뷰포트·시저·VB·IB·블렌드 인자·스텐실 참조는 목록 기록(`list->…`)에 남습니다. 지우는 곳은 목록 재설정 하나뿐입니다(4460~4487). `SetPipelineState`는 `list->pso`만 바꿉니다. `SetGraphicsRootSignature`는 다른 서명일 때 루트 인자만 지웁니다(D3D12 규칙, 5328~5340). `OMSetRenderTargets`는 RTV·DSV만 바꾸고 그 자리에서 기술자를 복사합니다(5256~5280). 2789~2793 그리기 영수증도 Godot 그리기의 토폴로지 4(삼각형 목록), 인덱스 크기 2, RTV·뷰포트·시저가 맞게 기록됐음을 보입니다 | 결함 못 찾음 |
| 1'. 번들 | Godot은 보조 명령 버퍼를 번들로 만듭니다. 번들 안의 상태 상속은 이번에 읽지 않았습니다. Godot의 그리기 목록이 실제로 번들로 가는지도 확인하지 않았습니다(렌더 그래프의 선택) | 미확인 |
| 2. 렌더 패스 API·지우기 흡수 | Godot은 `BeginRenderPass`를 쓰지 않습니다. `DiscardResource`는 우리 UMD에서 아무것도 하지 않습니다(4861~4863). 지우기는 기록된 순서대로 다음 그리기에 붙어(`AgxD3d12OwnerDrawWithClears`), 그 그리기보다 먼저 실행됩니다. 그린 뒤에 지우는 순서는 코드에서 보이지 않습니다. 2794 rt-average도 RT0가 Godot의 지우기 색인 것을 보입니다(지우기는 됐고, 그리기만 안 남음) | 결함 못 찾음 |
| 3. 한 패스의 그리기 수·배치 나뉨 | 2792 pass-submit: 색 패스 제출 하나에 Asahi 그리기 371 = D3D12 그리기 371. 배치는 나뉘지 않았습니다. owner는 같은 프레임버퍼면 `set_framebuffer_state`를 다시 부르지 않습니다(`agx_d3d12_windows.cpp` 5466~5478). 지우기와 제출(`submit_owner`)은 캐시를 무효화합니다(2397, 5965) | 결함 못 찾음 |
| 4. 16비트 IB·restart | pso-state 칸 4의 strip cut이 0 → restart 꺼짐. owner는 `IBStripCutValue`가 0xFFFF·0xFFFFFFFF일 때만 restart를 켭니다(`ReplayDraw`) | 해당 없음 |

**코드 읽기로 남은 가설(확인 전):** Asahi가 이 그리기를 "VS를 컴퓨트로 + 통과 GS" 경로로 돌리는지입니다. 2794 덤프에서 Godot VS와 시험 프로그램 VS 모두 변형 0이 컴퓨트(stage 5)입니다. 그 경로를 고르는 조건(쿼리·스트림 출력·restart 등)이 Godot에서만 켜지는지는 보지 못했습니다. C의 영수증이 그 조건 일부(restart, 스트림 출력, 간접 여부)를 보여 줍니다.

### C. DIAG `0x8000` — Asahi에 넘긴 값 (`measure-d3d12-asahi-draw`)

UMD가 대상 PSO(DIAG 대상 규칙, Forward+는 `APPLE_AGX_D3D12_DIAG_TAG=2c296d4b`)의 1·2·256·1024번째 그리기 앞뒤로 owner의 진단 범위 플래그 8을 켭니다(`ReplayDraw`). owner는 `draw_vbo` 직전에 한 줄을 찍습니다(`AgxD3d12OwnerDraw`).

| 칸 | 뜻 |
|---|---|
| 0 | PS 태그 |
| 1 | 그때까지의 hr |
| 2 | mesa_prim 모드(4 = 삼각형 목록) |
| 3 | 인덱스 크기 |
| 4·5 | restart 켜짐, 값 |
| 6·7 | 인스턴스 수, 시작 인스턴스 |
| 8~10 | range start, count, index bias |
| 11 | 간접 |
| 12~17 | 뷰포트 scale xyz, translate xyz(float 비트) |
| 18·19 | 시저 min, max(x \| y << 16) |
| 20 | 샘플 마스크 |
| 21 | 프레임버퍼 너비 \| 높이 << 16 |
| 22 | 층 \| 표본 << 8 \| 색 버퍼 수 << 16 \| 깊이 << 24 |
| 23·24 | 색 버퍼 0, 깊이의 pipe 형식 |
| 25 | 색 버퍼 0의 level \| first layer << 8 \| last layer << 16 |
| 26·27 | 정점 요소 수, VB 수 |
| 28 | 스트림 출력(rasterizer_discard를 켤 수 있는 유일한 경우) |

### D. 시험 단계 `z-*` (`godot_stages_dxil.inc` 끝 `GodotOrderStages`)

| 단계 | 하는 일 | 판정 |
|---|---|---|
| `z-setup` | 인스턴스(UPLOAD, 계속 Map)·색표(512)·장면 버퍼, 둘째 기술자 힙, 컴퓨트 PSO(루트 UAV), PSO 넷 | PASS |
| `z-state-once` | 기술자 힙·루트 서명·표·토폴로지·뷰포트·시저·VB·IB를 한 번만 놓고, 패스 셋(`OMSetRenderTargets` → `ClearRenderTargetView` → PSO 바꿈 → 그리기 넷)을 서로 다른 RT 셋에 | 세 RT의 칸 셋 색 |
| `z-400-draws` | 160×160에 한 패스, `DrawIndexedInstanced` 400개, PSO 둘을 번갈아, 그리기마다 루트 상수만 바꿈(20×20 격자) | 칸 0·199·399 색, 칸 사이는 지운 색 |
| `z-godot-frame` | 깊이 선행 패스(RTV 0, D32S8 지우기 0, GREATER_EQUAL + 쓰기, 그리기 100) → 컴퓨트 dispatch + UAV 배리어 → 둘째 기술자 힙으로 바꾸고 표 다시 → 색 패스(RTV {RGBA16F, null, null} + 깊이, EQUAL, 그리기 100) → 전체 화면 샘플 패스로 RGBA8에(톤매핑) | 칸 0·55·99 색 |

RTV·DSV 기술자 힙을 64에서 1024로 늘렸습니다(`godot_stages.inc`). 단계마다 새 RTV를 쓰므로 86단계에서 64를 넘기 때문입니다.

### 이번에 고친 것 / 고치지 않은 것

| 무엇 | 상태 |
|---|---|
| UMD·winsys | DIAG `0x8000` 영수증. DIAG가 0이면 동작은 2794와 같음 |
| KMD·ICD | 바뀌지 않음 |
| 색 패스가 비는 원인 | **미확정.** `z-*`가 실기에서 FAIL하면 그 단계의 모양이 원인 자리입니다. 모두 PASS면 `asahi-draw`의 값을 시험 프로그램의 같은 줄과 대조합니다 |

`P54-driver.diff`는 바탕 2787(커밋 777bb6a) 대비 차례 1~8을 합한 차이입니다.

### 빌드 기록 (차례 8)

`build-p54.sh`(기본 판 2795)를 처음부터 한 번 돌렸습니다(실행 이름 `j274p54-11272015`, 2026-11-27 20:15~20:27). 16단계 모두 rc=0이고 prlctl 재시도는 없었습니다.
- 패키지: DriverVer 30.0.2795.0, `Package versions coherent: 30.0.2795.0`, STAMPINF/INF2CAT/SIGN 0, INFVERIF_RC 1627.
- ICD: `COMPILE_PASS 26 warnings=69`, `EXPORTS_DRV 19/19`.
- 16단계: dxc 14개 모두 0. assert 검사 `assert_paths 0`.
- UMD 셋에 `measure-d3d12-asahi-draw` 문자열이 있습니다.
- 결과물 `vm-share/media/nwoas/out/j274-full-20261127-2015-p54`, 전체 출력 `build-logs/p54t8-build-2795-2015.txt`, 배달 목록 `delivery-p54.json`(10개 파일).

| 파일 | 바이트 | sha256 |
|---|---|---|
| AppleAgxOpenGL64.dll (ARM64 ICD) | 18408448 | `efa63e31a5ce58c03a94649c1eeab3525654a5150049fbe058f7b2cefa11211a` |
| AppleAgxRenderAdmission.sys | 654096 | `aa0725092de2eb8b93aea5d81ec921694e7271b9654fd9b5f0513dd755fd2760` |
| AppleAgxRenderAdmissionUmd.dll (ARM64X 전달) | 14848 | `c7a3235f39d973abf81c4696ca4f3b8f3189b8d5c534a930278a2bbf7bd41227` |
| AppleAgxRenderAdmissionUmdArm64.dll | 13561344 | `d07c3b0286fdab87b4921fd0bbf17b969f254bce165626b44b763c5b30198018` |
| AppleAgxRenderAdmissionUmdX64.dll | 14131200 | `a96c46c49325751ff3041c5f2460c6e60c6164b91a36db9d41c4943e5a21544f` |
| AppleAgxRenderAdmissionUmd32.dll (x86) | 13772800 | `4d1b6205ea2fea789b046c54f2797ee7ad361a473ed37880fa979188024423e7` |
| AppleAgxRenderAdmission.arm64xwow.inf | 5824 | `b7db5b97f1705942b04e1908304c97c27eb16cd0fe415567216b0bb806c48594` |
| appleagxrenderadmission.cat | 5101 | `76922d533d4d906e5253a6561fbd97fefef3dd723abaa6ad36e70e1c2032a48f` |
| nwd3d12_godotinit-arm64.exe (결과물 폴더 맨 위, 패키지 밖) | 323072 | `84f8a6414d579d24c073229ee1669e64bde1af96e70ee9d975a92f1f70465af9` |
| nwd3d12_godotinit-x64.exe | 328192 | `adb2d09ac2497ec7abc9dc97dfa15d2099dcbf4bf9d266b89f467ad96128c488` |
| nwgl_probe.exe (P53) | 292352 | `4efd2c226803d7a4af9641a3d699220080e441f835a1c763952e379f0a0486b1` |
| nwd3d11_copy-arm64.exe (P49) | 165376 | `b2ff71f048719efb7e53e19e68826bc4034b196959f77214a7c37b66233ec9c7` |
| nwd3d11_copy-x64.exe (P49) | 179712 | `18f4176f4ad050cc9de4888c0e7f0f2152aa8d308f2f6e47792a5efa32f38fe2` |

시험 프로그램은 결과물 폴더의 exe 둘을 VM 로그인 사용자 세션의 WARP로 돌렸습니다(전문 `build-logs/p54t8-probe-vm-warp.txt`). arm64·x64 모두 `passed=86 failed=0 removed=0x00000000 result=PASS`이고, `z-*` 네 줄이 모두 PASS입니다.

**VM에는 우리 드라이버가 없습니다.** 그래서 이것은 시험 프로그램이 맞게 짜였다는 확인뿐이고, 2795 UMD의 새 영수증은 한 번도 돌지 않았습니다. 빌드가 됐다는 것이 Godot이 그린다는 뜻은 아닙니다. 개발 중 VM 폴더 `C:\agx\p54t8-godotinit-dev`(출력은 `build-logs/p54t8-probe-vm-dev-runs.txt`로 옮김)와 Godot 원문을 받은 `C:\agx\p54t8-godot-src`(사본은 `p54t4-shaders/`)는 지웠습니다.

### 아직 모르는 것 (`P54-HW-REQUEST.md`)

- 실기에서 `z-*`(상태 한 번, 그리기 400, 선행 패스 → 컴퓨트·힙 바꿈 → EQUAL 색 패스 → 톤매핑) 가운데 FAIL인 단계.
- Godot 그리기와 시험 프로그램 그리기의 `measure-d3d12-asahi-draw` 차이.
- 번들(`ExecuteBundle`) 안의 상태 상속과, Godot의 그리기 목록이 번들로 가는지(이번에 읽지 않음).
- Asahi가 "VS를 컴퓨트로 + 통과 GS" 경로를 고르는 조건이 Godot 그리기에서만 켜지는지(이번에 읽지 않음).

## P54 차례 9 (판 2796) — Godot 3D VS가 그리기를 지우는 원인 후보를 코드에서 찾아 고침(텍스처 색인 자르기), VS 반 가르기 진단

결론: **원인 후보 하나를 코드와 덤프로 찾아 고쳤습니다. 실기 확인 전입니다.**

Asahi는 bindless 텍스처 색인을 `info.num_textures - 1`로 자릅니다. 버퍼 SRV의 텍셀 읽기는 늘 bindless입니다. 그런데 우리 DXIL 경로에서는 `num_textures`가 "남은 텍스처 변수 수"(2)인데 텍스처 칸 번호는 조밀한 슬롯 번호(8, 10)입니다. 그래서 Godot 3D VS의 인스턴스·변환 버퍼 읽기가 **칸 1의 다른 버퍼**를 읽었습니다.

고침은 이미지에서 이미 쓰던 방법과 같습니다. 빈 칸마다 자리 채움 텍스처 변수를 두어 `num_textures`가 칸 범위를 덮게 했습니다(`agx_dxil_to_nir.c`, 끄기는 `APPLE_AGX_DXIL_TEXTURE_GAPS=0`).

함께 VS를 반씩 가르는 NIR 진단 셋(DIAG `0x10000`·`0x20000`·`0x40000`)과, VS SRV 개수·정점 속성 시험 단계 여섯을 넣었습니다. VM WARP는 arm64·x64 모두 92/92입니다. 모든 것은 [빌드만, 실기 전]입니다. **고침이 Godot 3D 그림을 되살리는지는 실기에서만 알 수 있습니다.**

### A. 덤프 대조 (읽기만: `nwoas_scripts/apps-s282/runs/S2/dump/`, `runs/G13-dump/g12/`)

대상 셋: 3D 색 VS(`t2fbf2567-…-n14-s0`, 안 그려짐), 2D 캔버스 VS(`tb5bda082-…-n11-s0`, 그려짐), 시험 프로그램 Godot 모양 VS(`tfe4daa47-p6156-n3-s0`, 그려짐).

| 항목 | 3D VS | 캔버스 VS | 시험 VS |
|---|---|---|---|
| `bindful_textures`(= textures_used의 마지막 비트) | **11** | 0 | 2 |
| `-agx.nir` 머리 `num_textures` | **2** | 0 | 2 |
| `textures_used` | **`0x500`(칸 8, 10)** | 0 | `0x3`(칸 0, 1) |
| 앞단 NIR의 txf 텍스처 번호 | **8**(인스턴스), 10(변환) | — | 0, 1 |
| Asahi 낮춘 NIR의 `load_texture_handle_agx` 인자 | **(0x1)** 하나와 계산값 하나 | 없음 | (0x0), (0x1) |
| txf 수 / `load_texture_handle` 수 | 44 / 45 | 0 / 0 | 17 / 20 |
| images | 0 | 0 | 0 |
| sampler_states(hw 변형) | 1 | 0 | 1 |
| push 범위 table 번호 | 0, 1, 3 | 0, 1, 3 | 0, 1, 3 |
| 프리앰블 | 있음 | 있음 | 있음 |
| 변형 | 2(0 = stage 5 소프트웨어 VS, 1 = hw VS) | 같음 | 같음 |
| 읽는 정점 속성 성분 | 0.0~0.3, **1.0~1.3**, 2.0~2.1 | 없음 | 0.0~0.2, 2.0~2.1 |
| sysval | instance_id | vertex_id | vertex_id, instance_id |

NIR에서 죽은 코드가 지워진 뒤에도 남는 3D VS만의 것은 두 가지입니다.
1. **칸 8·10의 버퍼 텍스처 읽기(빈 칸 9개 위)**.
2. **속성 1(R16G16B16A16_UNORM)과 0.3(R32G32B32_FLOAT의 w)**.

`0x1145`(위치 덮어씀)에서도 남는 것은 1입니다. 법선 등 다른 출력이 인스턴스 기록을 읽기 때문입니다.

### B. 원인 자리 (코드 읽기)

- `mesa/src/gallium/drivers/asahi/agx_nir_lower_bindings.c` `lower()`:
  - `force_bindless = agx_nir_needs_texture_crawl(instr)`. 버퍼 텍스처의 txf는 디스크립터를 읽어 주소를 셈합니다.
  - `index = nir_umin(index, num_textures - 1)` 다음 `nir_load_texture_handle_agx(index)`.
- `nir_gather_info.c` `nir_shader_gather_info`(1054~): `num_textures`를 텍스처 **변수의 수**로 다시 셉니다.
- 우리 DXIL 경로는 SRV를 선언 순서대로 조밀한 칸에 놓습니다(`agx_dxil_to_nir.c` `freeze`). Godot의 NIR→DXIL은 쓰지 않는 SRV도 선언하므로 칸 번호는 11까지 갑니다. 그러나 dxil-spirv·spirv_to_nir는 쓰인 자원의 변수만 남깁니다 → `num_textures` 2.
- 결과: 칸 8·10의 읽기가 칸 1의 디스크립터를 씁니다. 2795 덤프의 `load_texture_handle_agx (%20 (0x1))`가 이것입니다.
- 이미지는 같은 자르기를 EXP1859 C41B에서 자리 채움 변수로 이미 막았습니다(`agx_dxil_to_nir.c` 556~). 텍스처에는 그 처리가 없었습니다.
- DXBC 경로는 마무리 뒤 `num_textures = 선언된 가장 높은 칸 + 1`로 다시 놓습니다(`dxbc_to_nir.c` 3748~3751). 그래서 해당하지 않습니다.
- 시험 프로그램이 이것을 놓친 까닭: dxc는 쓰지 않는 자원 선언을 DXIL에서 뺍니다. 그래서 칸에 빈자리가 생기지 않았습니다(`x-sm6-vs-srv*`도 선언한 SRV를 모두 읽음). **빈자리 있는 DXIL을 dxc로 만드는 단계는 이번에 만들지 못했습니다.**

**고침**(`agx_dxil_to_nir.c`, `dxbc_nir_finalize` 호출 바로 뒤): `textures_used`의 마지막 비트 아래에서, 어떤 텍스처·샘플러 변수도 덮지 않는 칸마다 `t_unused`(BUF 텍스처 형) 변수를 만들고 정보를 다시 모읍니다. 이로써 `num_textures` = 칸 범위(Godot 3D VS는 11)가 되어 자르기가 원래 칸을 남깁니다. 이 경로는 우리 변환기에서만 바뀌고, Asahi 코드는 그대로입니다.

### C. 그 밖의 코드 읽기 (지휘 세션 3번)

| 항목 | 확인한 것 |
|---|---|
| (a) `agx_draw_vbo` 조기 반환 | 렌더 조건 검사(우리 owner는 `render_condition`을 놓지 않음, `SetPredication`은 상태 기록뿐), multi-draw·간접·XFB·패치·통과 GS로 돌리는 갈래, GS + restart. 조용히 그리기를 버리는 곳은 렌더 조건뿐이고 우리에게는 해당 없음 |
| (a) `agx_update_vs` | `false`는 "다시 고칠 것 없음"이지 실패가 아님 |
| (a) 텍스처 업로드(`agx_upload_textures`) | 실패 반환 없음. 묶인 수를 넘는 칸은 null 디스크립터 |
| (a) 영수증 | Asahi 소스에 영수증을 넣지는 않았습니다(이번 원인 자리는 우리 변환기에서 고침) |
| (b) VS 텍스처 상태 표 | `agx_upload_textures`가 `nr_bindful_textures`(11)개 디스크립터를 올림. 표 자체는 맞고, 셰이더가 읽는 색인이 B처럼 잘려 있었음 |
| (c) 변형 `stage 5` | `agx_create_shader_state`가 다음 단계를 모르는 VS(`next_stage == NONE`)에 소프트웨어 VS(`hw = false`, 컴퓨트로 도는 VS)와 hw VS를 둘 다 미리 컴파일(1928~1936). 소프트웨어 VS는 GS·tess·통과 GS 때만 씀(`agx_update_vs` 2146). 통과 GS 조건(인접 도형, 첫 정점 팬, 간접 + 도형 쿼리, 에지 플래그, XFB)은 Godot 그리기에 해당 없음 |
| (d) VS 실행 중 GPU 폴트 | `measure-gpu-completion` 칸 6(상태)이 0이 아니게 됩니다. 2794·2795 기록은 모두 0 → 폴트 없음 |
| (d) `gpu-tvb … 00000006` | `measure-gpu-tvb` {순번 lo, hi, TVB 넘침 수, TVB 최대 페이지}(`umd_gpuva_windows.c` 3064~3068): 넘침 0, 최대 6페이지 |

B의 잘못 읽기는 다른 SRV를 읽을 뿐 폴트가 아니므로, 상태 0과 맞습니다.

### D. VS 반 가르기 NIR 진단 (DIAG `0x10000`·`0x20000`·`0x40000`, `dxbc_to_nir.c` 끝, owner `diag_before_create`)

| 비트 | 대상 VS에서 하는 일 |
|---|---|
| `0x10000` | 모든 텍스처 명령(샘플·txf·버퍼 텍스처)과 이미지 읽기 결과를 0으로, 명령 제거 → 죽은 코드·변수 제거 → 정보 다시 모음(`textures_used` 비움) |
| `0x20000` | `load_ubo`·`load_ssbo`·`load_global`·`load_push_constant` 결과를 0으로 |
| `0x40000` | 정점 입력 읽기를 0으로, 입력 변수 제거(Asahi VS 프롤로그가 속성을 가져오지 않게 됨) |

대상은 DIAG 대상 규칙(태그가 없으면 깊이 시험 + RT가 있는 PSO 전부)입니다. 자홍 PS·깊이·컬링 끔(`0x45`)과 함께 씁니다.

| 실행 | 하는 일 | 자홍이 나오면 |
|---|---|---|
| (가) `0x11145` | 위치 덮어씀 + 텍스처 0 | 텍스처(버퍼 SRV) 읽기 쪽 |
| (나) `0x21145` | 위치 덮어씀 + 버퍼 0 | UBO·루트 상수 쪽 |
| (다) `0x41145` | 위치 덮어씀 + 입력 0 | 정점 속성 쪽 |
| (라) `0x10145`·`0x20145`·`0x40145` | 위치는 원래 셈 | (그 VS의 위치가 읽던 값이 0이 되므로 도형이 한 점으로 모여 그려지지 않는 것이 정상 — 장치 제거·거절이 없는지만 봄) |

시험 프로그램 `x-sm6-diag-swap`에 기대값을 넣었습니다.
- `0x1000`이 함께 있으면 전부 자홍.
- `0x10000`·`0x20000`·`0x40000`만 있으면 지운 색.

WARP는 우리 UMD가 아니므로 이 진단 자체는 VM에서 한 번도 돌지 않았습니다. WARP에서는 바꾸지 않은 쪽 기대로 PASS입니다.

### E. 시험 단계 여섯

| 단계 | 하는 일 |
|---|---|
| `x-sm6-vs-srv3`·`-8`·`-9`·`-11`·`-16` | VS가 원시 버퍼 SRV 3·8·9·11·16개(t300000~, 표 하나)를 선언하고 **모두** 한 번씩 읽음(합은 `uc_packed_0`(0)로 가려 결과에 영향 없음). 칸은 SRV 수 + 2(인스턴스·색표). VS SRV 개수 한도를 가림. B의 빈자리 조건은 재현하지 않음 |
| `x-sm6-attr-unorm16` | VS가 위치의 w(R32G32B32_FLOAT, 기본 1)와 TEXCOORD1 R16G16B16A16_UNORM(정점마다 0xffff, 0, 0x8000, 0xffff)을 읽어 위치·색에 씀. 이전 시험 VS는 속성 1을 한 번도 가져오지 않았음(덤프) |

WARP에서 여섯 모두 PASS입니다.

### 이번에 고친 것 / 고치지 않은 것

| 무엇 | 상태 |
|---|---|
| DXIL 변환기 | **텍스처 칸 빈자리 채움(B).** 동작이 바뀌는 고침. `APPLE_AGX_DXIL_TEXTURE_GAPS=0`으로 끔 |
| UMD·winsys | DIAG `0x10000`·`0x20000`·`0x40000`. DIAG가 0이면 B 외의 동작은 2795와 같음 |
| KMD·ICD | 바뀌지 않음(ICD는 같은 winsys·변환기 객체를 링크) |
| Godot 3D가 그려지는지 | **실기 확인 전** |

`P54-driver.diff`는 바탕 2787(커밋 777bb6a) 대비 차례 1~9를 합한 차이입니다.

### 빌드 기록 (차례 9)

`build-p54.sh`(기본 판 2796)를 두 번 처음부터 돌렸습니다. 둘 다 16단계 모두 rc=0입니다.

| 실행 이름 | 결과물 | 쓸지 |
|---|---|---|
| `j274p54-11272108` | `out/j274-full-20261127-2108-p54`, 기록 `build-logs/p54t9-build-2796-2108.txt` | **쓰지 마십시오.** 텍스처 빈자리 채움(B) 전의 소스입니다 |
| **`j274p54-11272120`** (21:20~21:44) | **`out/j274-full-20261127-2120-p54`**, 기록 `build-logs/p54t9-build-2796-2120.txt`, 배달 목록 `delivery-p54.json`(10개 파일) | 이것을 씁니다. prlctl 재시도 없음 |

`-2120` 빌드의 확인 사항:
- 패키지: DriverVer 30.0.2796.0, `Package versions coherent: 30.0.2796.0`, STAMPINF/INF2CAT/SIGN 0, INFVERIF_RC 1627.
- ICD: `COMPILE_PASS 26 warnings=69`, `EXPORTS_DRV 19/19`.
- 16단계: dxc 20개 모두 0. assert 검사 `assert_paths 0`.
- UMD 셋에 `APPLE_AGX_DXIL_TEXTURE_GAPS`·`t_unused` 문자열이 있습니다.

| 파일 | 바이트 | sha256 |
|---|---|---|
| AppleAgxOpenGL64.dll (ARM64 ICD) | 18408448 | `9fa49c6e53b9902591e7128ca4f29e0117845d84e8f6d40d78cb63c3bf51cf45` |
| AppleAgxRenderAdmission.sys | 654096 | `a0dc0c068d87cb8207dd633a637151f8f2e8813adb7ae84b50bd54d28b45a0b1` |
| AppleAgxRenderAdmissionUmd.dll (ARM64X 전달) | 14848 | `48c5529eabd3a1b54c6c53e69985df2c2a2aeb1904033625c6fff8513d4f05aa` |
| AppleAgxRenderAdmissionUmdArm64.dll | 13562880 | `e8d9908a142cb9e09d9e3e42a712bfde2d6b9541e874c719a179dde39d27b67b` |
| AppleAgxRenderAdmissionUmdX64.dll | 14132736 | `1c2f2fe0c4aa31409d5271737a2c9087c7ffaceebb7d1057ac737769c276e904` |
| AppleAgxRenderAdmissionUmd32.dll (x86) | 13774848 | `014129c5242454b74eb3e75edaeb7488f2bd51bf3587440e38aad3115ad88b6d` |
| AppleAgxRenderAdmission.arm64xwow.inf | 5824 | `104a39013e5d94e3b2feda9d82df2712bd49ac0ca53f64ceeef3b3de59e14163` |
| appleagxrenderadmission.cat | 5101 | `a2f7c8bf4bcbc0fc707f292fbc8a4ea2ada22c49d69c3af6969e7273eed5a66c` |
| nwd3d12_godotinit-arm64.exe (결과물 폴더 맨 위, 패키지 밖) | 371712 | `d9fdee3f36bd69764239def768df841c44a66c0d020d3ce5a3ba834ec4d81d32` |
| nwd3d12_godotinit-x64.exe | 376832 | `c5b3b6b4b0a90dd916c399750bdcfe69720e722f8ef7d25693bf0c03e8f0da72` |
| nwgl_probe.exe (P53) | 292352 | `3e2bfde26e297629b3ab74256fee7a19a5d9838cb4a8d6acf2049daf73955ec4` |
| nwd3d11_copy-arm64.exe (P49) | 165376 | `b09ebab37bdef85045c2e2626598cb1626444fb8b23d9a0e3cc25393562ca99e` |
| nwd3d11_copy-x64.exe (P49) | 179712 | `90a2607ae69938542438867fab1f956209949e7fa559a90fb9ef83a56d208965` |

시험 프로그램은 결과물 폴더의 exe 둘을 VM 로그인 사용자 세션의 WARP로 돌렸습니다(전문 `build-logs/p54t9-probe-vm-warp.txt`).

| 실행 | arm64 | x64 |
|---|---|---|
| 변수 없음 | `passed=92 failed=0 removed=0x00000000 result=PASS` | 같음 |
| `--diag-swap 0x11045` | `passed=5 failed=0` | 같음 |
| `--diag-swap 0x10045` | `passed=5 failed=0` | 같음 |

**VM에는 우리 드라이버가 없습니다.** 그래서 이것은 시험 프로그램이 맞게 짜였다는 확인뿐입니다. 2796의 새 코드는 한 번도 돌지 않았습니다(텍스처 빈자리 채움, NIR 반 가르기 진단). 빌드가 됐다는 것이 Godot이 그린다는 뜻은 아닙니다. 개발 중 VM 폴더 `C:\agx\p54t9-godotinit-dev`는 출력을 `build-logs/p54t9-probe-vm-dev-runs.txt`로 옮긴 뒤 지웠습니다.

### 아직 모르는 것 (`P54-HW-REQUEST.md`)

- 상자 하나 장면(S1)과 G2·G3에서 3D가 보이는지.
- 끄기 스위치(S2)로 그 차이가 이 고침 때문인지.
- GravityMark 등 다른 DXIL 앱이 이 고침 뒤에도 같은지.
- 여전히 비면, S3의 반 가르기 결과.

## P54 차례 10 (판 2797) — 부분 사각형 지우기 구현(그림자 켠 조명의 장치 제거 원인), mobile 3D는 색 패스가 그린다는 것 확인·다음 자리 좁힘, 속도 비용 표

결론:
- **장면 23(스포트 + 그림자)의 장치 제거 원인은 "부분 사각형 지우기 거절"로 확정**됐습니다(지휘 세션 실기 영수증). 이번 판에서 `ClearDepthStencilView`·`ClearRenderTargetView`의 부분 사각형을 구현했습니다. **실기 확인 전**입니다.
- **mobile 3D 빈 화면은 색 패스의 문제가 아닙니다.** 2796 덤프·영수증에서 mobile 색 패스는 R10G10B10A2 색 버퍼에 상자를 그립니다. 사라지는 자리는 그 뒤(톤매핑 패스가 읽는 곳부터 화면까지)로 좁혀졌습니다. 원인은 아직 모릅니다. 실기에서 갈라 볼 실행을 요청서 맨 앞에 두었습니다.
- 샘플러·UBO·SSBO·이미지에는 텍스처와 같은 "개수로 색인 자르기"가 Asahi에 없습니다(이미지는 이미 막혀 있음).

### A. 부분 사각형 지우기 (`agx_d3d12_windows.cpp` `clear_view_layers` 2354~2428)

| 무엇 | 2796 | 2797 |
|---|---|---|
| 사각형이 판 전체를 덮음(또는 사각형 없음) | 한 층씩 `pipe->clear` | 같음 |
| 일부만 덮는 사각형 | `false` → `E_NOTIMPL`(0x80004001) → `reject-d3d12-device-error` → 장치 제거 | 사각형마다 판 크기로 자른 뒤 Gallium CPU 도우미 `util_clear_depth_stencil`·`util_clear_render_target`(u_surface.c)로 채움. 보기의 모든 층(`first_layer`~`last_layer`), 깊이만·스텐실만·둘 다(`buffers`) |
| 영수증 | `measure-d3d12-clear-rect` hr=0x80004001 | 같은 이름, hr=S_OK, {사각형 번호, 사각형 수, left, top, right, bottom, 판 너비, 높이}. 프로세스의 처음 16개와 256개마다 |

- 부분 사각형 지우기는 그리기와 합치지 않습니다(`absorb_clears` 3573~3577 `AGX_D3D12_ABSORB_RECT`). 그래서 언제나 `run_draw_clears` → 위 경로로 옵니다.
- Asahi에는 `clear_render_target`·`clear_depth_stencil`이 없고, 가위(scissor) 지우기는 문맥을 망가뜨립니다(EXP1882). 그래서 CPU 도우미를 씁니다. CPU 도우미는 사각형마다 `texture_map`을 합니다. 이때 그 텍스처에 쓰는 GPU 작업을 기다립니다. **느리지만 결과는 정확합니다.** Godot은 그림자 아틀라스 칸을 갱신할 때마다 이 길을 탑니다. 속도는 C의 표에 넣었습니다.
- 지휘 세션 질문 (3) "판 전체를 덮는 사각형은 통과하는가": 예. 2796도 덮는 사각형은 위 표 첫 줄로 처리했습니다. 거절된 것은 일부만 덮는 사각형뿐입니다(장면 23 줄의 사각형 `00000800 00000000 00000c00 00000400` = (2048, 0)~(3072, 1024), 판 4096×4096).

**점 조명 두 문제와의 관계(가설, 실기 확인 전):**
- (가) 그림자 켠 스포트·점 조명의 장치 제거: 이 거절 그대로입니다. 장면 23 영수증이 이것을 보여 줍니다.
- (나) 원래 장면에서 점 조명 빛이 통째로 없는 것: 그림자 켠 점 조명 6개는 아틀라스 칸을 사각형으로 지웁니다. 지우기가 거절되면 그 명령 목록의 나머지(그림자 그리기)가 돌지 않습니다(`agx_d3d12_ddi.cpp` 8122 재생 조건 `SUCCEEDED(hr) && c < list->commands`). 그러면 아틀라스는 지워지지 않은 값(0 = 리버스 Z에서 가장 먼 깊이)으로 남습니다. 이때 그림자 비교가 모든 화소를 "그림자 안"으로 판정하면 점 조명의 기여가 0이 됩니다. 재생이 멈추는 것은 코드로 확인했습니다. 나머지(아틀라스 값, 그림자 비교 결과)는 증상과 맞는 설명일 뿐입니다. 2797에서 장면 7·9의 점 조명이 보이면 맞는 것입니다.

### B. mobile 3D 빈 화면 (읽기만: `nwoas_scripts/apps-s282/runs/S2M/`)

**1. 색 패스는 그립니다.**
- `s2m-pick.txt`의 `measure-d3d12-rt-average 8460a628 00000018 … 00000072 00000500 000002d0 00000010 00000032 00000052 0000001d 00006b40 00000010 00000024 00000055 00000000`를 칸 정의(`agx_d3d12_ddi.cpp` 7411~7413)대로 읽으면 다음과 같습니다.
  - 평균 (0.016, 0.050, 0.082, 0.029).
  - (0, 0)과 다른 화소 27,456개 = 1280×720의 3.0%.
  - (0, 0) = (0.016, 0.036, 0.085, 0).
- 지운 색은 환경 배경 (0.2, 0.3, 0.45)의 선형 값 × 0.5입니다. mobile은 색을 절반으로 저장합니다(PS `t8460a628-*-s4-frontend.nir`: `albedo × UBO2.rgb × 0.5`, 알파 1).
- 알파 평균 0.029는 "알파 1인 화소 2.9%"와 맞습니다. 그 화소들의 평균은 (≈0, ≈0.5, ≈0)입니다. 장면 2의 상자 재질 `albedo_color = Color(0, 1, 0)`(`main.gd` 60)의 절반과 맞습니다.
- **즉 상자는 색 버퍼에 있습니다.** 이 값은 진단(0xcf00)을 켠 실행의 값입니다.

**2. 화면에는 배경만 있습니다.**
- `runs/D29-2796-scene9-d3d12-mobile.jpg`는 한 색 (0x33, 0x4d, 0x73) ≈ (0.2, 0.3, 0.45)입니다.
- 이 값은 환경 배경색입니다. Godot 기본 지우기 색 (0.3, 0.3, 0.3)이 아닙니다(`project.godot`·`main.gd`에 바꾸는 줄 없음).
- 그러니 톤매핑(`fb8223ee`)은 색 버퍼의 배경은 읽어 옵니다. 그런데 상자 화소는 화면에 없습니다.

**3. 톤매핑 PS** (`tfb8223ee-p976-n12-s4-frontend.nir`):
- `input_color`를 `texture2DArray`로 선언하고, `txf (frag_coord.xy, 0)`, lod 0으로 읽습니다.
- Godot은 입력 첨부 SRV를 텍스처의 기본 보기(`view_descs.srv`)로 만듭니다(`godot-4.7.2-rendering_device_driver_d3d12.cpp` 3579~3584). 2D 텍스처면 TEXTURE2D 보기와 배열 선언이 어긋납니다(가설: 색 버퍼가 2D 텍스처인지는 확인 못 함).
- Asahi의 배열 txf는 `libagx_lower_txf_robustness`로 층 < 디스크립터 depth를 검사합니다(`agx_nir_lower_texture.c` 229~249, `libagx/texture.cl` 101~125). 층 0이면 걸리지 않을 것으로 봅니다.

**4. 지휘 세션 1번의 "빈 칸 자르기" 확인** (Asahi 9aa1215f, VM 사본에서 읽음):

| 종류 | 개수로 자르는가 | 근거 |
|---|---|---|
| 텍스처 | 예(차례 9에서 막음) | `agx_nir_lower_bindings.c` 134~136 `umin(index, num_textures - 1)` |
| 이미지 | 예(C41B에서 이미 막음) | 같은 파일 97~99 `umin(index, num_images - 1)`, 우리 `agx_dxil_to_nir.c` 556~ |
| 샘플러 | 아니오. 16개를 넘을 때만 bindless로 바꾸고 자르지 않음 | 같은 파일 25~36, 108~113 |
| UBO·SSBO | 아니오. Asahi 드라이버·컴파일러·libagx 전체에 `num_ubos`·`num_ssbos`로 자르는 곳 없음(`findstr` 결과는 `agx_blit.c` 67의 대입 하나) | `findstr /n num_ubos num_ssbos …` |

mobile PS(`8460a628`)의 `num_textures` 13, `textures_used 0x16c0`(가장 높은 칸 12)입니다. 그러니 2796에서는 텍스처 자르기도 해당하지 않습니다.

**5. 색 형식 0x18(R10G10B10A2_UNORM, pipe 0x72)와 깊이 0x118**
- 이 형식으로 그리는 시험 단계가 없었습니다. 이번에 넣었습니다(D). WARP에서 통과했습니다.
- 참고: 우리 UMD는 커밋된 R10G10B10A2 렌더 타깃을 "화면 내보내기 텍스처"로 만듭니다(`agx_d3d12_ddi.cpp` 2808~2818 `presentable`, `agx_d3d12_windows.cpp` 2496~2513).
  - 이 경로는 R10G10B10A2 텍스처에 그리고, 내보낼 때(Present) RGBA8 저장소로 변환합니다.
  - D3D12 자원이 가리키는 것은 10비트 텍스처입니다(2580). 그래서 그리기와 SRV 읽기는 같은 텍스처를 봅니다.
  - 이것이 원인이라는 근거는 없습니다. 다만 forward_plus(RGBA16F)에는 없는 차이라서 적어 둡니다. 실기 요청 M3의 `measure-d3d12-presentation` 줄로 해당 여부를 봅니다.

**남은 후보(가설):**
- 톤매핑이 읽는 자원·보기가 색 패스의 그 자원이 아님(내보내기 텍스처 경로, 보기 차원).
- 진단 없이 돌 때 지우기와 그리기의 순서. 0xcf00은 그리기 전에 GPU 읽기로 비웁니다. 그래서 진단이 순서를 바꿨을 수 있습니다.
- 톤매핑 출력은 맞는데 그 뒤(캔버스 `b5bda082`)에서 사라짐.

요청서 M1~M4로 가릅니다.

### C. 속도 비용 표 (원인 후보만, 고치지 않음)

2796 실기 수치(10차):

| 장면 (forward_plus) | 프레임/초 |
|---|---|
| 물체 8개 | 233 |
| 400개, 그림자 없음 | 44.5 |
| + 태양 그림자 | 27.0 |
| + 점 조명 6개(그림자) | 12.0 |
| OpenGL 같은 장면 | 33 |

| 비용 | 코드 자리 | 그리기·실행마다 하는 일 | 잴 영수증(기본으로 나옴) |
|---|---|---|---|
| 그리기마다 상태 전부 다시 묶기·풀기 | `agx_d3d12_windows.cpp` `AgxD3d12OwnerDraw` 5408~5805 | 바뀌지 않았어도 매 그리기마다 다시 묶습니다: 프레임버퍼(5499), 정점 요소·버퍼(5525~5526), 샘플러(5569~5570), SRV·CBV. 그리고 그리기 뒤에 풉니다(5802) | `measure-d3d12-owner-time` {그리기 수, 묶기 µs, draw_vbo µs, 풀기 µs, 비우기 µs, 회수 µs, 간접 draw_vbo µs, 가장 긴 draw_vbo µs, 1 ms 넘은 그리기 수}(6038~6041) |
| 명령 재생(디스크립터 해석) | `agx_d3d12_ddi.cpp` `ReplayAndSubmit` 8079~ | 명령 목록을 실행 때 다시 해석. 그리기마다 루트 서명·표를 디스크립터 힙에서 다시 읽음 | `measure-d3d12-execute` {목록 수, 명령 수, 재생 µs, 제출 µs, 대기 번호}(8300~8304), `measure-d3d12-replay-time` {그리기·디스패치·복사·쿼리·간접 펼치기·나머지 µs, 그리고 각 개수}(8318~8323) |
| 실행마다 CPU가 GPU 끝을 기다림 | `agx_d3d12_ddi.cpp` 8290~8293, `agx_d3d12_windows.cpp` 6071~6078 | `APPLE_AGX_D3D12_GPU_WAIT=1`이 아니면 `ExecuteCommandLists`마다 `AgxD3d12OwnerSubmitAndWait`(제출 + 회수 대기). 큐 GPU 대기는 실험 스위치(4089~4095) | `measure-d3d12-execute` 칸 4, `measure-d3d12-owner-time` 칸 6(회수 µs) |
| 패스·제출 수 | `owner_render_submit` 616~ | D3D12 렌더 패스마다 Asahi 배치 하나 = GPU 제출 하나. 그림자 칸마다 패스가 따로 생김 | 프레임당 `measure-d3d12-pass-submit`(DIAG 0x200) 줄 수와 `measure-umd-submit` 줄 수 |
| 영수증 | `AdmissionUmdDiagnostic` 호출 108곳(UMD), 위 시간 영수증은 실행마다 | 추적 파일이 켜져 있으면 파일 쓰기. 진단 없는 실행에서도 실행마다 10여 줄 | 같은 장면을 `APPLE_AGX_UMD_TRACE_FILE` 없이 / `REFUSALS_ONLY=1` / 전체로 잰 프레임/초 비교 |
| 부분 사각형 지우기(이번 판 새로) | A | 사각형마다 CPU 맵 + GPU 대기 | `measure-d3d12-clear-rect` 줄 수 × 프레임 |

참고 값: 2796 mobile 상자 하나, 진단 0xcf00(진단이 시간을 늘림).
- `owner-time`: 그리기 2개에 묶기 5 µs, draw_vbo 97 µs, 비우기 47 µs, 회수 761 µs.
- `execute`: 재생 113 µs, 제출 861 µs.

진단 없는 400개 장면의 같은 줄은 요청서 P로 받습니다.

### D. 시험 단계 아홉 (WARP에서 모두 PASS, 101단계)

| 단계 | 하는 일 | 통과 줄 |
|---|---|---|
| `r-clear-depth-rect` | D16 512²를 1.0으로 지운 뒤 사각형 (256, 0)~(384, 128)만 0.0 | `in=0.0000,0.0000 out=1.0000,1.0000` |
| `r-clear-d32-rects` | D32 256²를 0으로, 사각형 둘을 0.5·0.25로 | `a=0.5000 b=0.2500 out=0.0000` |
| `r-clear-color-rects` | RGBA8 64², 사각형 둘을 빨강으로 | `rect0=1.000,0.000,0.000,1.000 rect1=1.000,0.000,0.000,1.000 out=0.200,0.298,0.451,1.000` |
| `x-sm6-rgb10a2`·`-d24s8` | Godot 색 패스 PSO로 R10G10B10A2_UNORM(깊이 없음 / D24S8 GREATER_EQUAL)에 그림 | `inst0=1.000,0.000,0.000,1.000 inst1=0.000,1.000,0.000,1.000 corner=0.200,0.300,0.450,1.000` |
| `x-sm6-tonemap-rgb10a2-2da-srv2d` | R10G10B10A2에 그린 뒤 전체 화면 삼각형이 `Texture2DArray.Load`(TEXTURE2D SRV — 보기와 선언이 어긋나는 경우, D3D12 결과가 정해져 있지 않아 WARP 값은 참고)로 RGBA8에 옮김 | `inst0=1.000,0.000,0.000,1.000 inst1=0.000,1.000,0.000,1.000 corner=0.200,0.302,0.451,1.000` |
| `x-sm6-tonemap-rgb10a2-2da-srv2da` | 같은 읽기, TEXTURE2DARRAY SRV | 같음 |
| `x-sm6-tonemap-rgb10a2-2d` | `Texture2D.Load`, TEXTURE2D SRV | 같음 |
| `x-sm6-tonemap-rgba16f-2da-srv2d` | 원본이 RGBA16F(forward_plus 형식) | 같음(corner G 0.298) |

새 셰이더는 `godot_load.hlsl`입니다. `build.ps1`의 작업 칸 6은 원본 파일, 칸 7은 `LOAD_ARRAY`입니다.

### 이번에 고친 것 / 고치지 않은 것

| 무엇 | 상태 |
|---|---|
| winsys | **부분 사각형 지우기(A).** 동작이 바뀌는 고침. 2796에서 거절(장치 제거)되던 호출만 바뀜 |
| UMD(ddi)·DXIL 변환기·KMD·ICD | 바뀌지 않음(ICD는 같은 winsys 객체를 링크해 판 번호만 바뀜) |
| mobile 3D | 고치지 못함. 사라지는 자리를 톤매핑~화면으로 좁히고 가를 실행(M1~M4)·시험 단계를 넣음 |
| 점 조명 (나) | 가설만. A가 원인이면 2797에서 함께 풀림 |
| 속도 | 원인 표만(C). 고치지 않음 |
| 실기 동작 | **모두 실기 확인 전** |

`P54-driver.diff`는 바탕 2787(커밋 777bb6a) 대비 차례 1~10을 합한 차이입니다.

### 빌드 기록 (차례 10)

`build-p54.sh`(기본 판 2797)를 한 번 돌렸습니다. 실행 이름은 `j274p54-11272225`(22:25~22:35)입니다. 16단계 모두 rc=0이고 prlctl 재시도는 없었습니다.
- 결과물: **`out/j274-full-20261127-2225-p54`**
- 기록: `build-logs/p54t10-build-2797.txt`
- 배달 목록: `delivery-p54.json`(10개 파일)

확인 사항:
- 패키지: DriverVer 30.0.2797.0, `Package versions coherent: 30.0.2797.0`, STAMPINF/INF2CAT/SIGN 0, INFVERIF_RC 1627.
- ICD: `COMPILE_PASS 26 warnings=69`, `EXPORTS_DRV 19/19`.
- 16단계: dxc 23개 모두 0. assert 검사 `assert_paths 0`(두 곳).
- VM 빌드 폴더의 `agx_d3d12_windows.obj`(ARM64·x64·Win32)가 22:32~22:34에 새로 만들어졌습니다. ARM64·x64 obj에 `util_clear_depth_stencil`·`util_clear_render_target` 참조가 있습니다(`findstr`). 그러니 A가 이번 UMD에 들어갔습니다.

| 파일 | 바이트 | sha256 |
|---|---|---|
| AppleAgxOpenGL64.dll (ARM64 ICD) | 18408448 | `f18f5f0ce44b5114e3261aa59fb387491b5d3c1af6bcc4514273e3250b88a539` |
| AppleAgxRenderAdmission.sys | 654096 | `1e9e34f68f4967c7af3111d0e04006230141fd0252a66869d4429d4ee5d1a098` |
| AppleAgxRenderAdmissionUmd.dll (ARM64X 전달) | 14848 | `764d2ddd8a9bd72e105646032dba9614b39fd8e0c5bdc39d93ed83e7fcf1cf4f` |
| AppleAgxRenderAdmissionUmdArm64.dll | 13563392 | `9f5c4f66bfa6bde11cbc3f2ecc2e60221402e392eb236271a855f38ee5783d89` |
| AppleAgxRenderAdmissionUmdX64.dll | 14133760 | `ec8f41a8364373760cfd58fc2bdc318b8e8a3ace99c2a7a35e2f253506867367` |
| AppleAgxRenderAdmissionUmd32.dll (x86) | 13775872 | `6cc53acc8276ac3f6eaa1b56036f03d4898ac963d7aa9216771b2e74dcdd771a` |
| AppleAgxRenderAdmission.arm64xwow.inf | 5824 | `079db028572ad1502a861eeeb93c16ca2cec2c11ef002f4dafbec2ebb7365bad` |
| appleagxrenderadmission.cat | 5101 | `8addf2f04f46d21940c467afe9bdef8c9a02c6c0e6a6a2dec887c07efbbfa850` |
| nwd3d12_godotinit-arm64.exe (결과물 폴더 맨 위, 패키지 밖) | 388096 | `f83a689405c9c75dfdd12d568148808db2564cca8087481e9bf7457d5675fd35` |
| nwd3d12_godotinit-x64.exe | 393216 | `5bb84f2dc22b1ec09b0cff4912a32b68d53c6267bde42aa8c3149a42db859412` |
| nwgl_probe.exe (P53) | 292352 | `d9c10344513f4816ecf50ac970b9888f82e68d6413f0bc3e257757f348309054` |
| nwd3d11_copy-arm64.exe (P49) | 165376 | `2ee858486b546df9de9f5e0ccd09a53dcb4852809d12967370254f9d06eaf415` |
| nwd3d11_copy-x64.exe (P49) | 179712 | `f13c11b91cb9db5fb8e23a401a12f78c3f45275111d0a6ecdaeada0958a541e6` |

시험 프로그램은 결과물 폴더의 exe 둘을 VM 로그인 사용자 세션의 WARP로 돌렸습니다(전문 `build-logs/p54t10-probe-vm-warp.txt`).

| 실행 | arm64 | x64 |
|---|---|---|
| 변수 없음 | `passed=101 failed=0 removed=0x00000000 result=PASS` | 같음 |

**VM에는 우리 드라이버가 없습니다.** 그래서 이것은 시험 프로그램이 맞게 짜였다는 확인뿐입니다. 2797의 새 코드(부분 사각형 지우기)는 한 번도 돌지 않았습니다. 빌드가 됐다는 것이 그림자 조명이나 mobile이 된다는 뜻은 아닙니다.

개발 중 VM 폴더 `C:\agx\p54t10-godotinit-dev`는 출력을 `build-logs/p54t10-probe-dev-run-{arm64,x64}-warp.txt`로 옮긴 뒤 지웠습니다.

### 아직 모르는 것 (`P54-HW-REQUEST.md`)

- 장면 21·23에서 장치 제거가 없어지는지, 장면 7·9에서 점 조명 빛이 나오는지(L).
- mobile 상자가 어느 단계에서 사라지는지(M1~M4). 시험 단계 `x-sm6-tonemap-*`·`x-sm6-rgb10a2*`가 실기에서 통과하는지(G1).
- 속도 영수증 값(P).

## P54 차례 11 (판 2798) — mobile 3D 빈 화면의 원인(배열 텍스처 읽기에 2D 보기)을 실기 시험 단계로 찾아 고침, 속도 고침 둘

결론:
- **mobile 3D가 비던 원인을 찾았고 고쳤습니다. 실기 확인 전입니다.**
  - 원인: 셰이더가 `Texture2DArray`로 선언한 텍스처를 층 하나짜리 텍스처의 `PIPE_TEXTURE_2D` 보기로 묶었습니다. 그러면 실기에서 지운 색만 읽힙니다.
  - 2797 실기 G1에서 `x-sm6-tonemap-*-2da-*` 셋이 FAIL하고 `-2d`가 PASS한 것이 이것을 보여 줍니다.
  - Godot Mobile의 톤매핑이 색 버퍼를 이렇게 읽습니다.
- 속도: 큐 GPU 대기를 기본으로 켜고, 그리기 사이에 샘플러 보기를 다시 씁니다. 둘 다 환경 변수로 끌 수 있습니다. 재생 때 디스크립터를 다시 읽는 것(다)은 손대지 않았습니다.

### A. mobile — 실기에서 본 것 (지휘 세션 11차 추가, 원문 `runs/D38-m{1..4}-*.txt`, `runs/D39-godotinit-2797-arm64-*.txt`)

| 실행 | 결과 |
|---|---|
| M1 (0x100, 태그 `8460a628` 색 패스) | 다른 화소 27,456개. 진단 하나만 켜도 색 버퍼에 상자가 있음 |
| M2 (0x100, 태그 `fb8223ee` 톤매핑) | 다른 화소 0. 톤매핑 출력이 전 화소 (0.200, 0.298, 0.450), 알파 0 |
| M3 (캔버스) | M2와 같음. `measure-d3d12-presentation` 세 줄은 모두 1280×720 RGBA8(스왑체인) |
| M4 (`CLEAR_ABSORB=0`) | 4,334바이트 그대로 |
| G1 `x-sm6-tonemap-rgb10a2-2da-srv2d`·`-2da-srv2da`·`-rgba16f-2da-srv2d` | **FAIL**: inst0·inst1이 모두 지운 색 |
| G1 `x-sm6-tonemap-rgb10a2-2d`, `x-sm6-rgb10a2`·`-d24s8` | PASS |

- 즉 색 패스는 맞게 그립니다. 톤매핑의 `Texture2DArray` 읽기가 그린 화소를 못 읽고 지운 색만 읽습니다.
- 형식(R10G10B10A2, RGBA16F)과 SRV 차원(2D, 2DArray)과는 관계없습니다. 셰이더가 배열이면 FAIL합니다.
- forward_plus의 톤매핑은 `texture2D`를 UV로 읽습니다(`runs/S2/dump/t0f61f582-*-s4-frontend.nir`). 그래서 forward_plus는 그려졌습니다.
- M3의 화면 내보내기 텍스처 세 줄은 스왑체인 버퍼입니다. Godot은 텍스처 자원을 늘 `family` 형식(R10G10B10A2_TYPELESS)으로 만듭니다(`godot-4.7.2-rendering_device_driver_d3d12.cpp` 1280). 그래서 mobile 색 버퍼는 `presentable` 조건(`DXGI_FORMAT_R10G10B10A2_UNORM`, `agx_d3d12_ddi.cpp` 2808~2818)에 들지 않습니다. 원인이 아닙니다.

### B. 원인 자리 (코드)

- `agx_d3d12_windows.cpp` `srv_texture_template`(2798 기준 4848~): 보기 대상이 `templ->target = texture->target`입니다. 층 하나짜리 2D 텍스처는 `PIPE_TEXTURE_2D`로 만들어집니다(2043 `layers > 1 ? 2D_ARRAY : 2D`). 그래서 보기도 늘 2D였습니다.
- 셰이더 쪽 차원 표 `dxbc_to_nir.c` `srv_dimension`(4118~)은 2D와 2D 배열을 같은 `DXBC_SRV_OTHER`로 셌습니다. 그러니 보기가 셰이더를 따를 길이 없었습니다.
- Asahi 디스크립터의 차원은 보기 대상에서 옵니다(`agx_state.c` 677 `cfg.dimension = agx_translate_tex_dim(state->target, …)`). 배열 txf 명령(`is_array`, 좌표 (x, y, 층), 덤프 `tfb8223ee-*-s4-agx.nir` 63)과 2D 디스크립터가 어긋납니다. 실기에서는 그린 화소를 못 읽었습니다. WARP는 이 단계들을 통과합니다(우리 드라이버 고유).
- `libagx_lower_txf_robustness`의 층 검사(`texture.cl` 116~119)는 층 0에서 통과합니다(덤프 NIR `%33 = 1 + depth 칸`). 그래서 원인이 아닙니다.

### C. 고침

| 곳 | 무엇 |
|---|---|
| `dxbc_resources.h` | `DXBC_SRV_2D_ARRAY = 7`(2D·다중 표본, 배열), `DXBC_SRV_2D = 8`(2D, 배열 아님) |
| `dxbc_to_nir.c` `srv_dimension` | 위 둘을 나눠 셈. 버퍼·그 밖은 그대로 `OTHER` |
| `agx_d3d12_windows.cpp` `srv_texture_template` | 셰이더가 2D 배열이고 텍스처가 `PIPE_TEXTURE_2D` → 보기 `PIPE_TEXTURE_2D_ARRAY`(층 1개). 셰이더가 2D이고 배열 텍스처의 한 층 보기 → `PIPE_TEXTURE_2D`(반대쪽 어긋남, Asahi가 보기를 첫 층 주소로 옮김 `agx_state.c` `agx_map_texture_gpu(rsrc, first_layer)`). `APPLE_AGX_D3D12_SRV_VIEW_FORM=0`이면 2797처럼 자원의 대상 |

- 범위: 셰이더 차원 표를 쓰는 칸 경로(루트 표를 칸으로 푸는 경로, Godot이 쓰는 길)만 바뀝니다.
- 힙 디스크립터 경로(`PackViewHeapForm`, 동적 색인 범위)는 SRV를 만들 때 셰이더를 모릅니다. 그래서 그대로 `OTHER`입니다. 그 경로의 같은 어긋남은 남아 있습니다.
- UAV(이미지)의 2D 배열도 이번에 보지 않았습니다.

### D. 속도 (차례 10 C의 표에서)

| 항목 | 바꾼 것 | 끄는 스위치 |
|---|---|---|
| (가) 실행마다 CPU가 GPU 끝을 기다림 | `APPLE_AGX_D3D12_GPU_WAIT`의 기본을 켬으로 바꿈(`agx_d3d12_ddi.cpp` `CreateCommandQueue`). 켜지면 Execute는 큐 문맥에 owner 렌더 펜스의 GPU 대기를 걸고 돌아옵니다(C83/Q11, `submit_owner`). 회수는 기다리지 않습니다 | `APPLE_AGX_D3D12_GPU_WAIT=0` |
| (나) 그리기마다 샘플러 보기 생성·해제 | 같은 텍스처·같은 템플릿의 보기를 제출(Execute 끝)까지 다시 씀(`cached_sampler_view`, 256칸, 4번 탐색). 영수증 `measure-d3d12-view-cache` {다시 쓴 수, 만든 수}를 제출마다 | `APPLE_AGX_D3D12_VIEW_CACHE=0` |
| (다) 재생 때 디스크립터 다시 읽기 | 이번에 손대지 않음 | — |

(가)가 정확한 까닭과 한계:
- 이 경로는 2797까지 기본 꺼짐이었고 실기에서 검증된 적이 없습니다(C83 문서 "default-off until hardware validates").
- 응용의 `Signal`·`Present`는 같은 큐에서 그 GPU 대기 뒤에 옵니다. 그래서 응용 펜스가 "끝남"이 되면 owner 작업도 끝난 것입니다. 이 펜스로 지키는 CPU 읽기(읽기 힙 맵, 쿼리)는 그대로 맞습니다.
- owner 안에서 CPU가 결과를 보는 곳은 그대로 `AgxD3d12OwnerSubmitAndWait`입니다(맵, 스테이징, CPU 지우기, 화면 내보내기).
- 다음 경우에는 CPU 회수로 돌아갑니다: 펜스 0, 콜백 없음, 콜백 실패, 폴트(`submit_owner` 6113~6131).
- 남은 한계(두 모드 공통): 다른 큐의 `Wait`가 owner 재생을 붙잡지 않습니다.
- 회수가 늦어지면서 자원 수명 문제가 드러날 수 있습니다(C83 문서). 그래서 요청서는 모든 기본 시험을 켬 상태로 돌리고, 장면 9는 켬·끔을 둘 다 잽니다.

(나)가 정확한 까닭:
- 캐시는 보기마다 참조를 하나 쥡니다(비원자 `pipe_reference`, 모든 호출자가 owner 잠금을 쥠). 이 참조는 `submit_owner`와 `AgxD3d12OwnerDestroy`에서 모두 놓습니다. 그래서 텍스처가 캐시 때문에 Execute를 넘어 살지 않습니다.
- Asahi는 묶인 보기의 디스크립터를 올릴 때마다 자원에서 다시 만듭니다(`agx_state.c` 2711~2717 "the layout might have changed from under us"). 그래서 다시 쓴 보기도 압축 풀기 등 배치 바뀜을 따라갑니다.
- 그리기마다 바인딩을 풀어 두는 것은 그대로입니다. 상수 버퍼·샘플러 상태의 재설정도 그대로입니다.

### E. 시험 단계 넷 (WARP에서 105단계 모두 PASS)

| 단계 | 하는 일 | 통과 줄 |
|---|---|---|
| `x-sm6-tonemap-godot-order` | 지운 색의 알파 0, 다음 패스의 렌더 타깃을 먼저 놓고 RT → SRV 전환(Godot 서브패스 순서), `Texture2DArray.Load` + TEXTURE2D SRV | `inst0=1.000,0.000,0.000,1.000 inst1=0.000,1.000,0.000,1.000 corner=0.200,0.302,0.451,0.000` |
| `x-sm6-tonemap-array2-l1-2d` | 2층 배열의 층 1에 그림(층 0은 파랑), 층 1의 1층 TEXTURE2DARRAY SRV를 `Texture2D.Load`로(Godot `TEXTURE_SLICE_2D`, 어긋남이라 WARP는 참고) | `inst0=1.000,0.000,0.000,1.000 inst1=0.000,1.000,0.000,1.000 corner=0.200,0.302,0.451,1.000` |
| `x-sm6-tonemap-array2-l1-2da` | 같은 것을 `Texture2DArray.Load`로 | 같음 |
| `x-perf-400-draws` | 한 패스에 그리기 400개(그리기마다 상태 전부), 12프레임, 첫 프레임 뺀 CPU 시간 | `frame_ms_first=… median=… min=… mean=… us_per_draw=…`(WARP arm64 median 8.26 ms, x64 9.42 ms — WARP 값이라 비교용 아님) |

2797 실기에서 FAIL한 셋(`x-sm6-tonemap-rgb10a2-2da-srv2d`·`-2da-srv2da`·`-rgba16f-2da-srv2d`)이 2798에서 PASS하면 B·C가 맞은 것입니다.

### 이번에 고친 것 / 고치지 않은 것

| 무엇 | 상태 |
|---|---|
| DXBC/DXIL 차원 표·winsys 보기 | **보기 대상이 셰이더의 2D 형태를 따름(C).** 동작이 바뀌는 고침. `APPLE_AGX_D3D12_SRV_VIEW_FORM=0`으로 끔 |
| UMD 큐 | **GPU 대기 기본 켬(D 가).** `APPLE_AGX_D3D12_GPU_WAIT=0`으로 끔. 실기에서 처음 켜는 경로 |
| winsys 그리기 | **보기 재사용(D 나).** `APPLE_AGX_D3D12_VIEW_CACHE=0`으로 끔 |
| 재생 디스크립터 다시 읽기(D 다), 힙 경로·UAV의 같은 어긋남 | 손대지 않음 |
| KMD | 바뀌지 않음(판 번호만) |
| 실기 동작 | **모두 실기 확인 전** |

`P54-driver.diff`는 바탕 2787(커밋 777bb6a) 대비 차례 1~11을 합한 차이입니다.

### 빌드 기록 (차례 11)

`build-p54.sh`(기본 판 2798)를 한 번 돌렸습니다. 실행 이름은 `j274p54-11272343`(23:43~23:53)입니다. 16단계 모두 rc=0이고 prlctl 재시도는 없었습니다.
- 결과물: **`out/j274-full-20261127-2343-p54`**
- 기록: `build-logs/p54t11-build-2798.txt`
- 배달 목록: `delivery-p54.json`(10개 파일)

확인 사항:
- 패키지: DriverVer 30.0.2798.0, `Package versions coherent: 30.0.2798.0`, STAMPINF/INF2CAT/SIGN 0, INFVERIF_RC 1627.
- ICD: `COMPILE_PASS 26 warnings=69`, `EXPORTS_DRV 19/19`.
- 16단계: dxc 23개 모두 0. assert 검사 `assert_paths 0`(두 곳).
- 이번 실행에서 새로 컴파일됨:
  - 런타임 네 벌(arm64, arm64wgl, x64, x86)의 `050-native-dxbc_to_nir.obj`(23:44~23:50)
  - UMD의 `agx_d3d12_windows.obj`·`agx_d3d12_ddi.obj`(ARM64·x64·Win32, 23:50~23:52)
- UMD ARM64·x64에 `APPLE_AGX_D3D12_SRV_VIEW_FORM`, `APPLE_AGX_D3D12_VIEW_CACHE`, `measure-d3d12-view-cache` 문자열이 있습니다.

| 파일 | 바이트 | sha256 |
|---|---|---|
| AppleAgxOpenGL64.dll (ARM64 ICD) | 18408448 | `f724742d9d99561e8d66faf8e46d68a86eab98aed28d6845d9c3261814122f61` |
| AppleAgxRenderAdmission.sys | 654096 | `c2a679f42eb4d26aef2c2c00ea606304a8a3e81a5ceeaae87904b09417b8e99e` |
| AppleAgxRenderAdmissionUmd.dll (ARM64X 전달) | 14848 | `28a698b94d141e1635c7915966f1098b11942a2380ab86d7147dab4c42d28035` |
| AppleAgxRenderAdmissionUmdArm64.dll | 13564928 | `2043a2dc89e2511db36b472254b9f8bbfae0dc712c748e25f0c7931aca1a0e53` |
| AppleAgxRenderAdmissionUmdX64.dll | 14134784 | `217cf2b65d6f5d4ceb1faad0dac4116462115118c65da1578446183dc8055f80` |
| AppleAgxRenderAdmissionUmd32.dll (x86) | 13776896 | `f4d10f368776ecc019deacdd4d516e11e26786f00302ee10326adb6d098e9bd3` |
| AppleAgxRenderAdmission.arm64xwow.inf | 5824 | `ea458b4eaa038d9023709cee8e451afb5aa1246c05f79dadeed8bce3bc9c1d4a` |
| appleagxrenderadmission.cat | 5101 | `461bb7f6760496d3cba7af72de89578a766610d1032ba6546f76822c1e4dede0` |
| nwd3d12_godotinit-arm64.exe (결과물 폴더 맨 위, 패키지 밖) | 391168 | `0b3c99e3d828e27d5c321a4b7b7c9d8cbe7e55ae9ca324ee5dd680035725a1bf` |
| nwd3d12_godotinit-x64.exe | 397824 | `d7baa317f325a47a44bfd1db4e357c2f82ea9a3c52c841cc5b7a7a57441ccd22` |
| nwgl_probe.exe (P53) | 292352 | `4de596a21062404d0fa34e0e006e8427b09222c1c02088b2df6aaf20568f45a0` |
| nwd3d11_copy-arm64.exe (P49) | 165376 | `a134abc168e564dd3ef5de1972f5e3bac4495ec5b524061389853105c58e125a` |
| nwd3d11_copy-x64.exe (P49) | 179712 | `6b4064e96c84331fd3e14f30c09f9e13dec8e3b6685ee58b0bddd7d04ee4bb2c` |

시험 프로그램은 결과물 폴더의 exe 둘을 VM 로그인 사용자 세션의 WARP로 돌렸습니다(전문 `build-logs/p54t11-probe-vm-warp.txt`).

| 실행 | arm64 | x64 |
|---|---|---|
| 변수 없음 | `passed=105 failed=0 removed=0x00000000 result=PASS` | 같음 |
| `x-perf-400-draws` median (WARP, 참고) | 8.90 ms | 9.07 ms |

**VM에는 우리 드라이버가 없습니다.** 그래서 이것은 시험 프로그램이 맞게 짜였다는 확인뿐입니다. 2798의 새 코드(보기 형태, GPU 대기 기본, 보기 재사용)는 한 번도 돌지 않았습니다. 빌드가 됐다는 것이 mobile이 그려진다는 뜻도, 빨라졌다는 뜻도 아닙니다.

개발 중 VM 폴더 `C:\agx\p54t11-godotinit-dev`는 출력을 `build-logs/p54t11-probe-dev-run-{arm64,x64}-warp.txt`로 옮긴 뒤 지웠습니다.

### 아직 모르는 것 (`P54-HW-REQUEST.md`)

- 2797에서 FAIL한 `x-sm6-tonemap-*-2da-*` 셋이 PASS하는지, mobile 상자·400개 장면이 보이는지(M, G1).
- GPU 대기 기본 켬이 장치 제거·멈춤 없이 도는지(전 시험), 속도가 얼마나 바뀌는지(S, `x-perf-400-draws`).
