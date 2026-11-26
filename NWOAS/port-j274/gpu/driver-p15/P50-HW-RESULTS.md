# P50 실기 결과 (판 2783, 맥미니 M1, 2026-11-27 04:58~05:02) — 지휘 세션 기록

결론: **Blender 4.5.9(ARM64)가 강제 설정 없이 떴습니다.** 출력에 `NWBL backend OPENGL | Mesa | Apple M1 (G13G) | 4.6 (Core Profile) Mesa 26.3.0-devel`, `NWBL screenshot ok`, 접근 위반·crash 파일 없음, 추적의 `reject-` 줄 0개, 스스로 정상 종료. 화면 캡처(1920x1009)에는 메뉴·3D 뷰포트(격자, 카메라, 조명)·아웃라이너·속성 패널·타임라인·시작 화면이 깨짐 없이 그려져 있습니다(지휘 세션이 그림을 눈으로 확인). `nwgl_probe --isolate`는 11개 중 10개 PASS입니다.

설치: VC 30.0.2783.0, 다시 시작 뒤 정상, D3D 쪽 확인은 따로 함. P2(비교 스위치)는 돌리지 않았습니다.

## 남은 것 (다음 과제)

1. `buffers`: 살아 있는 버퍼 20000개는 만들어지지만(`live wanted=20000 made=20000`, 10.5초) 그 뒤의 그리기가 검게 나옵니다(`after alloc=0x0 draw=0x0 centre=0,0,0,0 ok=0`). 그 프로세스의 추적: `reject-batch hr=0x80004005 00000003 00000494 00000146 00000100` 두 번.
2. 층에 한 번에 그리기(`gl_Layer`): `layered_draw ran=1 layers=6 faces_ok=0/6`, 추적 `reject-wgl-layered-draw hr=0x80070057 00000006 00000001 00000004 00000054 00000604 00000001` → `reject-private-escape … 00000008 00000008 00002020 00000006 00000001` → `reject-batch … 00000003 000003f5 00000000 00000101`. 컨텍스트는 살아 있음(이후 그리기 정상). Blender의 EEVEE 등이 쓰면 그 그림이 빠집니다.

## nwgl_probe --isolate 판정 줄과 거절 줄 (원문)

```
APPS G5 read p50 p1 results
NWGL info version="4.6 (Core Profile) Mesa 26.3.0-devel" glsl="4.60" GL_MAJOR=4 GL_MINOR=6 profile_mask=0x1 override=0 result=PASS
NWGL summary info=PASS passed=1 failed=0
NWGL isolate test=info exit=0x0
NWGL buffers after alloc=0x0 draw=0x0 centre=0,0,0,0 ok=0
NWGL buffers failed_checks=1 gl_errors=0 result=FAIL
NWGL summary buffers=FAIL passed=0 failed=1
NWGL isolate test=buffers exit=0x1
NWGL cubemap status=0x8cd5 read=1.000,0.500,0.000,0.000 matches_clear=1 gl_errors=0 result=PASS
NWGL summary cubemap=PASS passed=1 failed=0
NWGL isolate test=cubemap exit=0x0
NWGL readback checks=134 failed=0 gl_errors=0 result=PASS
NWGL summary readback=PASS passed=1 failed=0
NWGL isolate test=readback exit=0x0
NWGL layered clear status=0x8cd5 layers=6 faces_ok=6/6 faces=255.0.0/255.0.0/255.0.0/255.0.0/255.0.0/255.0.0 gl_error=0x0
NWGL layered layered_draw ran=1 layers=6 faces_ok=0/6 faces=255.0.0/255.0.0/255.0.0/255.0.0/255.0.0/255.0.0 gl_error=0x0 judged=0
NWGL layered step=after-layered centre=0,255,0 fence=0x911a gl_error=0x0 ok=1
NWGL layered gl_errors=0 result=PASS
NWGL summary layered=PASS passed=1 failed=0
NWGL isolate test=layered exit=0x0
NWGL recover step=huge-buffer bytes=3758096384 gl_error=0x0
NWGL recover step=after-huge-buffer centre=0,255,0 fence=0x911a gl_error=0x0 ok=1
NWGL recover step=huge-texture size=16384x16384 format=RGBA32F gl_error=0x505
NWGL recover step=after-huge-texture centre=0,255,0 fence=0x911a gl_error=0x0 ok=1
NWGL recover step=layered-draw ran=1 faces_ok=0/6 gl_error=0x0
NWGL recover step=after-layered-draw centre=0,255,0 fence=0x911a gl_error=0x0 ok=1
NWGL recover step=after-alloc made=100/100
NWGL recover provoked=2 result=PASS
NWGL summary recover=PASS passed=1 failed=0
NWGL isolate test=recover exit=0x0
NWGL blenderinit step=wgl-extensions pixel_format=1 create_context=1 profile=1 choose=1
NWGL blenderinit step=main-pixelformat choose=1 count=32 format=3 set=1 error=0/0
NWGL blenderinit step=main-context version=4.6 share=0 ok=1
NWGL blenderinit step=main-current ok=1 error=203
NWGL blenderinit step=caps extensions=212 work_groups=65535,65535,65535 ssbo=134217728 failed=0
NWGL cubemap status=0x8cd5 read=1.000,0.500,0.000,0.000 matches_clear=1 gl_errors=0 result=PASS
NWGL blenderinit step=mip-render-workaround cubemap=PASS
NWGL blenderinit step=secondary-pixelformat choose=1 count=32 format=75 set=1 error=0/0
NWGL blenderinit step=secondary-context version=4.6 share=1 ok=1
NWGL blenderinit step=secondary-create window=1 dc=1 ctx=1 current=1 error=203 released=1 error=0 restored=1
NWGL blenderinit step=secondary-worker done=1 current=1 error=0 compiled=1 fence=0x911a gl_error=0x0 ok=1
NWGL blenderinit step=frame centre=0,255,0 swap=1 error=203 ok=1
NWGL blenderinit main=4.6 secondary=4.6 failed_checks=0 gl_errors=0 result=PASS
NWGL summary blenderinit=PASS passed=1 failed=0
NWGL isolate test=blenderinit exit=0x0
NWGL shared failed_checks=0 result=PASS
NWGL summary shared=PASS passed=1 failed=0
NWGL isolate test=shared exit=0x0
NWGL xfb overflow_ext=1 gl_errors=0 result=PASS
NWGL summary xfb=PASS passed=1 failed=0
NWGL isolate test=xfb exit=0x0
NWGL msaa gl_errors=0 result=PASS
NWGL summary msaa=PASS passed=1 failed=0
NWGL isolate test=msaa exit=0x0
NWGL compute gl_errors=0 result=PASS
NWGL summary compute=PASS passed=1 failed=0
NWGL isolate test=compute exit=0x0
NWGL summary isolate=1 info=PASS buffers=FAIL cubemap=PASS readback=PASS layered=PASS recover=PASS blenderinit=PASS shared=PASS xfb=PASS msaa=PASS compute=PASS passed=10 failed=1
---- REJECTS
reject-batch hr=0x80004005 00000003 00000494 00000146 00000100
reject-batch hr=0x80004005 00000003 00000494 00000146 00000100
reject-wgl-layered-draw hr=0x80070057 00000006 00000001 00000004 00000054 00000604 00000001
reject-private-escape hr=0x80070057 00000001 80070057 00000008 00000008 00002020 00000006 00000001
reject-batch hr=0x80004005 00000003 000003f5 00000000 00000101
reject-wgl-layered-draw hr=0x80070057 00000006 00000001 00000004 00000054 00000604 00000001
reject-private-escape hr=0x80070057 00000001 80070057 00000008 00000008 00002020 00000006 00000001
reject-batch hr=0x80004005 00000003 000003f5 00000000 00000101
APPS G5 DONE
```

## B14: Blender 4.5.9 (강제 설정 없음)

```
APPS B14 BLENDER 4.5.9 GUI (2783 OpenGL ICD, no override): user session, GPU info, screenshot, quit; refusal trace
FILE b14-out.txt 12496
FILE b14-trace.log 569311
FILE b3-shot.png 695476
B14 out lines=83
F 35: WARN (gpu.shader): workbench_smaa_stage_0 VertShader: 
F 39:       | workbench_effect_smaa_vert.glsl:20:28: Warning: `offset' used uninitialized
F 43: WARN (gpu.shader): workbench_smaa_stage_1 VertShader: 
F 47:       | workbench_effect_smaa_vert.glsl:22:50: Warning: `offset' used uninitialized
F 79: NWBL backend OPENGL | Mesa | Apple M1 (G13G) | 4.6 (Core Profile) Mesa 26.3.0-devel
F 80: NWBL screenshot ok
M 1       | workbench_effect_smaa_vert.glsl:20:28: Warning: `offset' used uninitialized
M 1 NWBL backend OPENGL | Mesa | Apple M1 (G13G) | 4.6 (Core Profile) Mesa 26.3.0-devel
M 1 WARN (gpu.shader): workbench_smaa_stage_0 VertShader: 
M 1 NWBL screenshot ok
M 1 WARN (gpu.shader): workbench_smaa_stage_1 VertShader: 
M 1       | workbench_effect_smaa_vert.glsl:22:50: Warning: `offset' used uninitialized
B14 crashfile=False
REJECTLINES 0
APPS B14 DONE
```
