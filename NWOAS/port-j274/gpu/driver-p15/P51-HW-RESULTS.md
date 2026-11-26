# P51 실기 결과 (판 2785, 맥미니 M1, 2026-11-27 07:43~07:55) — 지휘 세션 기록

결론: **`nwgl_probe --isolate` 14개가 전부 PASS입니다**(층 그리기 8가지 경우 모두 6/6, `drawbuf0none`, `buffers`의 2만 개 뒤 그리기, `shadowatlas`의 512 MiB 할당과 8192 렌더 포함). **그러나 Blender 무거운 장면(B19)의 EEVEE 그림은 2783 때와 같고(그림자·직사광 없음, 결과 파일 크기도 같음), 같은 거절 4줄이 그대로 나옵니다.** 즉 P51의 고침들은 실기에서 동작하지만, EEVEE 그림자를 막는 512 MiB 할당 실패는 Blender가 이미 자원을 많이 잡은 상태에서만 납니다.

## 요청하신 원문 줄 (2783 때의 추적, 잘리지 않음)

B16 (Blender 4.5.9 무거운 장면):
```
reject-screen-create hr=0x80004005 qpc=12162570668 00000fef 00000001 20000000 00000000 8007000e 00000000 0000000f
reject-screen-create hr=0x80004005 qpc=12163574612 00000fc5 00000001 20000000 00000000 8007000e 00000000 0000000f
reject-batch hr=0x80004005 qpc=12163574700 00000005 00000005 00020000 00001001
reject-wgl-resource hr=0x8007000e qpc=12163574812 00000d07 00000400 00010400 00000080 0000800a 00000004 00000002 00000fc5 00000000
```
B18 (Blender 5.0.1 기본 장면, 40줄 중 처음 12줄 — `reject-batch 6 0x10 0x103 0` 8줄 뒤에 아래 짝이 16번):
```
reject-batch hr=0x80004005 qpc=16338177489 00000006 00000010 00000103 00000000
reject-private-escape hr=0xd000009a qpc=16748165894 00000001 d000009a 00002000 00002000 00002020 00000001 00000001
reject-batch hr=0x80004005 qpc=16748166490 00000003 000003f5 00000000 00000101
```

## 2785에서 B19 (Blender 4.5.9 무거운 장면, 136만 면) — 거절 줄 종류별 개수(앞 4칸만)

```
REJECTLINES 4
T 1 reject-batch hr=0x80004005 00000005 00000005
T 1 reject-screen-create hr=0x80004005 00000fee 00000001
T 1 reject-screen-create hr=0x80004005 00000fc4 00000001
T 1 reject-wgl-resource hr=0x8007000e 00000d07 00000400
```
(2783 때는 첫 칸이 `00000fef`/`00000fc5`, 이번은 `00000fee`/`00000fc4`. 뷰포트 솔리드 23.3, 재질 미리보기 9.4, 렌더 9.4 프레임/초, EEVEE 10.6초, Cycles 26.7초 — 2783과 같음.)

## 다음 차례에 필요한 것

1. **Blender 안에서 512 MiB(1024×1024×128층 R32UI) 할당이 실패하는 원인 확정과 고침.** 시험 프로그램에서는 같은 크기가, 2 GiB를 잡은 뒤에도, 버퍼 4000개를 잡은 뒤에도 할당됩니다(`alloc-pressure`, `alloc-slots` 줄). Blender에서는 첫 칸이 `0xfee`/`0xfc4`(약 4078/4036)일 때 실패합니다 — 이 칸이 무엇인지(살아 있는 할당 수? 칸 번호?)와 4096 근처라는 점이 단서입니다. P50에서 늘린 것은 ICD의 칸 표였는데, 같은 4096 한도가 다른 곳(KMD의 할당 표, GPU 주소 예약, 풀 예산 4 GiB, 한 번에 예약 가능한 크기)에 더 있는지 확인하십시오. 실패 때 그 원인을 가르는 값(살아 있는 할당 수·총 바이트·KMD가 돌려준 상태 코드)을 추적 줄에 더 찍으십시오.
2. `nwgl_probe`에 Blender 상황을 닮은 시험 추가: 수천 개의 작은 텍스처·버퍼(총 1~2 GiB)를 잡은 상태에서 512 MiB 배열 텍스처 할당, 그리고 실패하면 어느 단계에서 실패하는지.
3. 16384×16384 첨부 없는 렌더(`shadowatlas case=atomic fb=16384`, `reject-private-escape hr=0xd000009a … 00004000 00004000 00002020 1 1`)와 B18의 8192×8192 거절(2783 때)은 자원 부족 상태 코드입니다. 2785에서는 시험의 8192가 통과하므로 B18을 다시 돌려 확인하겠습니다(지휘 세션).

## nwgl_probe --isolate (2785) 판정 줄과 거절 줄 원문

```
APPS G7 read p51 p1 results
NWGL info version="4.6 (Core Profile) Mesa 26.3.0-devel" glsl="4.60" GL_MAJOR=4 GL_MINOR=6 profile_mask=0x1 override=0 result=PASS
NWGL buffers failed_checks=0 gl_errors=0 result=PASS
NWGL cubemap status=0x8cd5 read=1.000,0.500,0.000,0.000 matches_clear=1 gl_errors=0 result=PASS
NWGL readback checks=134 failed=0 gl_errors=0 result=PASS
NWGL layered clear status=0x8cd5 layers=6 faces_ok=6/6 faces=255.0.0/255.0.0/255.0.0/255.0.0/255.0.0/255.0.0 gl_error=0x0
NWGL layered case=vs-layer layers=6 faces_ok=6/6 faces=0.255.0/0.0.255/255.255.0/0.255.255/255.0.255/255.255.255 status=0x8cd5 gl_error=0x0 ok=1
NWGL layered case=gs-layer layers=6 faces_ok=6/6 faces=0.255.0/0.0.255/255.255.0/0.255.255/255.0.255/255.255.255 status=0x8cd5 gl_error=0x0 ok=1
NWGL layered case=fs-layer layers=6 faces_ok=6/6 faces=0.255.0/0.0.255/255.255.0/0.255.255/255.0.255/255.255.255 status=0x8cd5 gl_error=0x0 ok=1
NWGL layered case=no-layer layers=6 faces_ok=6/6 faces=0.255.0/0.0.0/0.0.0/0.0.0/0.0.0/0.0.0 status=0x8cd5 gl_error=0x0 ok=1
NWGL layered case=array-layer layers=4 faces_ok=4/4 faces=0.255.0/0.0.255/255.255.0/0.255.255 status=0x8cd5 gl_error=0x0 ok=1
NWGL layered case=viewport left=0.255.0 right=0.0.255 gl_error=0x0 ok=1
NWGL layered case=scissor-clear layers=6 inside_ok=6/6 outside_ok=6/6 faces=0.255.0|255.0.0/0.255.0|255.0.0/0.255.0|255.0.0/0.255.0|255.0.0/0.255.0|255.0.0/0.255.0|255.0.0 gl_error=0x0 ok=1
NWGL layered case=shared-context layers=6 faces_ok=6/6 faces=0.255.0/0.0.255/255.255.0/0.255.255/255.0.255/255.255.255 gl_error=0x0 ok=1
NWGL layered step=after-layered centre=0,255,0 fence=0x911a gl_error=0x0 ok=1
NWGL layered cases=8 skipped=0 failed_checks=0 gl_errors=0 result=PASS
NWGL recover provoked=1 result=PASS
NWGL cubemap status=0x8cd5 read=1.000,0.500,0.000,0.000 matches_clear=1 gl_errors=0 result=PASS
NWGL blenderinit main=4.6 secondary=4.6 failed_checks=0 gl_errors=0 result=PASS
NWGL shared failed_checks=0 result=PASS
NWGL xfb overflow_ext=1 gl_errors=0 result=PASS
NWGL msaa gl_errors=0 result=PASS
NWGL compute gl_errors=0 result=PASS
NWGL shadowatlas case=atomic fb=1024 page=32 status=0x8cd5 v0=100/ffffffff/z0 v1=200/ffffffff/z0 v2=300/ffffffff/z0 v3=400/ffffffff/z0 gl_error=0x0 ok=1
NWGL shadowatlas case=atomic fb=8192 page=256 status=0x8cd5 v0=100/ffffffff/z0 v1=200/ffffffff/z0 v2=300/ffffffff/z0 v3=400/ffffffff/z0 gl_error=0x0 ok=1
NWGL shadowatlas case=atomic fb=16384 page=512 status=0x8cd5 v0=4294967295/ffffffff/z0 v1=4294967295/ffffffff/z0 v2=4294967295/ffffffff/z0 v3=4294967295/ffffffff/z0 gl_error=0x0 ok=0
NWGL shadowatlas case=empty-layered fb=1024 layers=4 status=0x8cd5 l0=10/10 l1=11/11 l2=12/12 l3=13/13 gl_error=0x0 ok=1
NWGL shadowatlas case=alloc size=1024x1024x32 bytes=134217728 alloc=0x0 readback=0x12345678/0x0 ok=1
NWGL shadowatlas case=alloc size=1024x1024x64 bytes=268435456 alloc=0x0 readback=0x12345678/0x0 ok=1
NWGL shadowatlas case=alloc size=1024x1024x128 bytes=536870912 alloc=0x0 readback=0x12345678/0x0 ok=1
NWGL shadowatlas case=alloc-pressure held_mib=2048 judged=0
NWGL shadowatlas case=alloc size=1024x1024x128 bytes=536870912 alloc=0x0 readback=0x12345678/0x0 ok=1
NWGL shadowatlas case=alloc-slots held_buffers=4000 judged=0
NWGL shadowatlas case=alloc size=1024x1024x128 bytes=536870912 alloc=0x0 readback=0x12345678/0x0 ok=1
NWGL shadowatlas step=after-shadowatlas centre=0,255,0 fence=0x911a gl_error=0x0 ok=1
NWGL shadowatlas failed_checks=0 gl_errors=0 result=PASS
NWGL layercopy failed_checks=0 gl_errors=0 result=PASS
NWGL drawbuf0none failed_checks=0 gl_errors=0 result=PASS
NWGL summary isolate=1 info=PASS buffers=PASS cubemap=PASS readback=PASS layered=PASS recover=PASS blenderinit=PASS shared=PASS xfb=PASS msaa=PASS compute=PASS shadowatlas=PASS layercopy=PASS drawbuf0none=PASS passed=14 failed=0
---- REJECTS
reject-private-escape hr=0xd000009a 00000001 d000009a 00004000 00004000 00002020 00000001 00000001
reject-batch hr=0x80004005 00000003 0000041e 00000000 00000101
APPS G7 DONE
```
