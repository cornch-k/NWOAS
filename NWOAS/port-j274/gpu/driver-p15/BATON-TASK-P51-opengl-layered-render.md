# baton 과제 P51 — OpenGL 드라이버: 층에 한 번에 그리기(`gl_Layer`)와 남은 거절들 (Blender EEVEE 그림자)

이 문서가 과제 전문입니다. 작업 저장소는 `~/Desktop/DEV/NWOAS/port-j274/gpu/driver-p15`(원격 없음)입니다.
먼저 그 저장소의 `BATON-TASK-P47-opengl-icd.md`의 "빌드 환경"과 "지킬 것"을 읽으십시오. **그 규칙이 이 과제에도 그대로 적용됩니다**(맥미니 건드리지 않기, 푸시·원격 금지, 기존 폴더·파일 삭제 금지, kill 금지, VM 빌드는 한 번에 하나·시간 제한, 빌드 성공을 동작 성공으로 적지 않기, AI 도구 이름 넣지 않기). `PATCHES.md`의 P47·P48·P50 절과 `P50-HW-RESULTS.md`를 읽으십시오. 판 번호는 `PATCHES.md`의 마지막 판 + 1, 패치 이름은 P51입니다.

## 실기에서 확인된 사실 (2026-11-27, 맥미니 M1, 드라이버 30.0.2783.0)

원문: `~/Desktop/DEV/NWOAS/nwoas_scripts/apps-s282/README.md` 10·11장, `runs/B15-*.txt`, `runs/B16-*.txt`, 그림 `runs/B16-r-eevee.jpg`(GPU, EEVEE)와 `runs/B16-r-cycles.jpg`(CPU 기준) — 읽기만.

1. Blender 4.5.9(ARM64)는 강제 설정 없이 뜨고, 뷰포트 4방식과 Workbench·EEVEE·Cycles CPU 렌더가 끝까지 됩니다.
2. **무거운 장면(36개 물체, 136만 면, 태양 1개, 하늘)의 EEVEE 렌더에 태양 그림자와 직사광이 없습니다.** Cycles 기준 그림에는 물체마다 길게 드리운 그림자와 밝은 직사광이 있는데, EEVEE 그림에는 물체 밑의 흐린 어두움과 작은 반사 점만 있습니다(지휘 세션이 두 그림을 눈으로 비교). 형태·재질 색·환경 반사는 나옵니다.
3. `nwgl_probe layered`: 층마다 지우기는 6/6이지만 `layered_draw ran=1 layers=6 faces_ok=0/6`. 추적: `reject-wgl-layered-draw hr=0x80070057 00000006 00000001 00000004 00000054 00000604 00000001` → `reject-private-escape hr=0x80070057 00000001 80070057 00000008 00000008 00002020 00000006 00000001` → `reject-batch hr=0x80004005 00000003 000003f5 00000000 00000101`. `PATCHES.md` P50 절이 적은 대로 KMD(`gpuva_g3_windows.c` 2930 `q.Layers!=1u`, 장면 저장소 2969)와 G4 빌더(`apple_agx_g4_builder.c` 33·181·285)가 층 1개만 받습니다.
4. 그 밖의 거절 줄:
   - B15(기본 장면, 방식 전환 + 렌더): `reject-batch hr=0x80004005 00000006 00000010` 8줄.
   - B16(무거운 장면): `reject-screen-create hr=0x80004005 00000fc5 00000001`, `reject-screen-create hr=0x80004005 00000fef 00000001`, `reject-wgl-resource hr=0x8007000e 00000d07 00000400 …`, `reject-batch hr=0x80004005 00000005 00000005 …` 각 1줄.
   - B18(Blender 5.0.1 ARM64, 기본 장면, 방식 전환 + 렌더 — 전부 끝까지 됨): `reject-private-escape hr=0xd000009a 00000001 d000009a …` 16줄(자원 부족 상태 코드로 보임)과 `reject-batch hr=0x80004005 00000003 000003f5 …` 16줄, `reject-batch … 00000006 00000010` 8줄. 원문 `runs/B18-*.txt`, 추적 전체는 맥미니 `C:\NWOAS\apps\p50\b18-trace.log`(5.6 MB, 지휘 세션에 요청하면 해당 줄 원문을 가져옴).
   - `nwgl_probe buffers`: 버퍼 2만 개를 만든 뒤 그리기가 검게 나옴(`after alloc=0x0 draw=0x0 centre=0,0,0,0 ok=0`), 추적 `reject-batch hr=0x80004005 00000003 00000494 00000146 00000100` 2줄.
5. 뷰포트 속도(136만 면, 물체마다 회전 애니메이션): 솔리드 23.3, 재질 미리보기 9.5, 렌더(EEVEE) 9.5 프레임/초. 이번 과제의 목표는 속도가 아니라 정확성이지만, 층 그리기 구현이 프레임마다 큰 비용을 더하지 않게 하십시오.

## 할 일

A. **층에 한 번에 그리기를 실제로 동작하게 합니다.** 길은 둘이고, 근거를 대고 고르십시오(둘 다 해도 됨).
   - (가) **UMD/ICD 쪽 여러 번 그리기**: 층이 N개인 프레임버퍼에 대한 배치를 층마다 한 번씩(층 1개짜리 프레임버퍼로) 내보내고, 셰이더가 쓴 `gl_Layer`가 그 층이 아닌 프리미티브는 버립니다(Mesa의 lowering 패스나 Asahi가 층·뷰포트 인덱스를 다루는 방식 참고). KMD를 바꾸지 않아도 됩니다. `gl_Layer`를 쓰지 않는 층 프레임버퍼 그리기(전부 층 0으로 감)도 맞게 처리합니다.
   - (나) **KMD·G4 빌더가 층 여러 개 렌더를 받게 하기**: Asahi(리눅스)의 공개 동작(렌더 명령의 층 수, 층별 타일 저장소)을 참고하되 코드는 옮기지 않습니다(라이선스). 펌웨어 구조체 칸의 위치가 확정되지 않으면 추측으로 넣지 말고, (가)를 먼저 하고 (나)는 조사 결과와 실기에서 가를 시험만 남기십시오.
   - Blender EEVEE(4.5, `source/blender/draw/engines/eevee/` 의 그림자: 가상 그림자 맵, 아틀라스·층·`gl_Layer`/`gl_ViewportIndex` 사용 방식)를 공식 소스에서 확인해(VM에서 `curl`로 원문 받기), 그 방식이 고친 경로로 동작하는지 `nwgl_probe`에 `shadowatlas` 시험으로 재현합니다. `gl_ViewportIndex`·`GL_ARB_shader_viewport_layer_array`(정점 셰이더에서 층 쓰기)·지오메트리 셰이더에서 층 쓰기를 각각 시험합니다.
B. **4의 거절 줄 각각의 원인을 코드로 찾아** 고치거나(확실할 때), 무엇이 거절됐는지 풀어 적고 가르는 시험을 넣습니다. 특히 `reject-batch 6 0x10`(B15에서 8번)과 버퍼 2만 개 뒤의 `reject-batch 3 0x494 0x146`.
C. **시험 프로그램**: `nwgl_probe`의 `layered`가 실기에서 `faces_ok=6/6`이 되게 하고, `shadowatlas`, 층 있는 프레임버퍼의 `glBlitFramebuffer`·`glCopyImageSubData`·`glGenerateMipmap`(큐브맵·배열) 시험을 더합니다. `buffers`의 "2만 개 뒤 그리기"가 PASS가 되게 합니다.
D. **패키지**: 새 판을 처음부터 빌드(기존 8개 파일 구성, 결과물 폴더 맨 위에 `nwgl_probe.exe`). KMD를 바꿨다면 D3D 쪽에 영향이 없다는 근거(코드 경로)를 `PATCHES.md`에 적습니다.
E. **기록**: `PATCHES.md` P51 절, `P51-driver.diff`, `P51-HW-REQUEST.md`(명령 줄, 통과 줄, 실패하면 볼 줄. Blender로는 지휘 세션이 무거운 장면의 EEVEE 그림에 그림자가 생겼는지 Cycles 그림과 비교합니다).

## 끝났다는 기준 (빌드까지)

1. A의 고침이 들어 있고 근거(파일:줄)가 적혀 있습니다. 스위치로 꺼서 2783 동작으로 되돌릴 수 있습니다.
2. B의 거절 줄마다 원인 또는 가르는 시험이 있습니다.
3. C의 시험이 VM에서 빌드·실행됩니다.
4. D의 패키지가 직전 판과 같은 수준으로 빌드됩니다.
5. `P51-HW-REQUEST.md`, `PATCHES.md` P51 절, `P51-driver.diff`가 있고 작업 트리가 깨끗합니다.

막히면 `P51-NOTES.md`에 막힌 지점과 시도한 것을 적으십시오.
