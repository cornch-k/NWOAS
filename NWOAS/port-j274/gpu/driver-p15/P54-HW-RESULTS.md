# P54 실기 결과 (판 2788, 맥미니 M1, 2026-11-27 11:00~11:10) — 지휘 세션 기록 (1차, 일부만)

결론: **Godot 4.7.2가 D3D12로 12초 시험을 끝까지 돕니다(장치 제거 없음, `reject-d3d12` 0줄).** 그러나 **화면 캡처 파일이 세 실행 모두 4,334바이트**(1280×720 PNG)라 그림이 단색(검은 화면 등)일 가능성이 큽니다 — 그림은 아직 눈으로 확인하지 못했습니다. 끝났다는 기준 1의 "화면이 OpenGL 실행과 같은 장면"은 미확인·미충족으로 봅니다.

| 실행 | 결과 | 프레임/초 | 캡처 크기(바이트) | UMD 추적(바이트) |
|---|---|---|---|---|
| G1 `nwd3d12_godotinit-arm64` | 32/33, `removed=0`. 실패: `step=placed-1d hr=0x80070057 dim=2 fmt=27 64x1x1 mips=1 flags=0x0 size=18446744073709486080 align=65536` (1D 텍스처 할당 정보의 크기가 잘못된 값) | — | — | 110,341 |
| Godot ARM64 d3d12 forward_plus | `NWGD frames=159 seconds=12.01 fps=13.2`, `api=12_0` | 13.2 | 4,334 | 79,719,646 |
| Godot ARM64 d3d12 mobile | `frames=214 fps=17.8` | 17.8 | 4,334 | 93,715,982 |
| Godot x64 d3d12 mobile | `frames=143 fps=11.9` | 11.9 | 4,334 | 62,868,000 |

참고: 같은 장면의 OpenGL 실행은 33.0 프레임/초, 캡처 535,652바이트(정상 그림)였습니다. 추적 파일이 60~94 MB로 큽니다(`APPLE_AGX_UMD_REFUSALS_ONLY=1`인데도) — 어떤 줄이 그렇게 많은지 줄 단위로 흘려 읽어 확인해야 합니다(통째로 읽지 말 것).

아직 안 한 것: 캡처 그림 확인(`C:\NWOAS\apps\godot\shot-arm64-d3d12-forward_plus.png`), G1 x64, 기본 시험(D3D 45/45, GravityMark, Blender, Edge), G6. 원문: `~/Desktop/DEV/NWOAS/nwoas_scripts/apps-s282/runs/D5-godotinit-20261127-110105.txt`, `D6-godot-*.txt`.

다음 차례에 필요한 것(지휘 세션이 그림을 확인한 뒤 확정): ① Godot D3D12 화면이 비는 원인(그리기는 되는데 표시·캡처가 비는지, 그리기 자체가 버려지는지 — 추적의 줄 종류로 가를 것), ② 배치 1D 텍스처의 할당 정보 크기, ③ D3D12가 OpenGL보다 2~3배 느린 까닭과 추적 폭주.

## 2차 (11:33~11:36) — Godot D3D12 화면 확인과 추적 요약

결론: **캡처는 배경색 한 가지만 있는 그림입니다**(지휘 세션이 `apps-s282/runs/D6-godot-arm64-d3d12-fp.jpg`를 눈으로 확인: 1280×720 전체가 장면의 배경색 #334d73 근처, 물체·바닥·그림자 없음). 같은 장면의 OpenGL 실행 그림(`D2-godot-arm64-opengl3.jpg`)에는 물체 400개와 그림자가 있습니다. 즉 **지우기는 되고, 그리기 호출은 전부 받아들여지는데(hr=0), 그린 결과가 화면에 없습니다.** 끝났다는 기준 1은 미충족입니다.

forward_plus 실행의 UMD 추적(563,747줄, 79.7 MB)을 줄 단위로 흘려 읽은 요약:
- 줄 수: `measure-d3d12-draw hr=0x00000000` 494,784, `measure-umd-submit`·`measure-gpu-completion`·`measure-gpu-stages`·`measure-batch-deps`·`measure-native-ready-cache` 각 8,187(159프레임 → 프레임당 약 51번 제출), `measure-gpu-tvb` 7,704, `measure-d3d12-srv` 3,007, `measure-perf-reason` 2,928, `measure-render-tile-layout` 1,446.
- 실패 hr이 찍힌 줄은 둘뿐: `measure-gpuva-map-time hr=0x8000000a 00000040 0000376d 00000004`(1), `measure-d3d12-rtv hr=0x80004001 00000001 0000003e 00000003`(1, 자원 없는 뷰). `reject-` 줄 0.
- `measure-d3d12-draw`의 값 패턴(영수증 7칸 중 앞 6칸, 개수): `0 00003000 1 0 4 2`(117,377), `0 00002880 1 0 4 2`(109,189), `0 00000024 1 0 4 2`(101,759), `0 00003180 1 0 4 2`(98,625), 같은 넷의 넷째 칸이 3인 것 각 약 14,700, `0 00000006 1 0 4 2`(7,473), `0 000000f0 1 0 4 2`(954), `0 00000006 1 1 4 2`(160), `0 00000003 1 1 4 0`(159), `0 00000006 1 3 4 2`(159). 일곱째 칸 예: `38203963`, `eb0d061f`, `80934bd0`, `b5bda082`, `0f61f582`.
- 성능 사유(40자, 표본): `submit ###x### dnone cZ l- zy` 200, `submit ###x### dtens cZ l- zy` 199, `submit ####x#### dfew c- lZ zy` 198, `submit ####x#### done c- lZ zy` 168, `submit ####x### done ca l- zn` 160, `submit ###x### dfew c- l- zn` 159, `submit ####x### dmany ca lZ zy` 159, `submit ####x### dmany cZS l- zy` 158, `Flush reader due to: Write from other ba` 200, `Flush writer due to: Read from another b` 199, `Flushing due to: Windows runtime flush` 164.

원문: `apps-s282/runs/D7-godot-trace-sum-*.txt`, `D8-godot-draw-receipts-*.txt`. 추적 전체는 맥미니 `C:\NWOAS\apps\godot\tr-arm64-d3d12-forward_plus.log`(필요한 줄이 있으면 요청서에 "이 접두어의 줄 처음 N개"처럼 적어 주십시오. 통째로는 가져오지 않습니다).

다음 차례에 필요한 것:
1. **그린 것이 보이지 않는 원인**을 코드로 좁히고(Godot의 D3D12 그리기 경로 — 정점 입력·인스턴스·인덱스 형식, 깊이/스텐실과 역방향 깊이(reverse-Z) 설정, 뷰포트·시저, 블렌드, MSAA resolve, 렌더 타깃 형식(R11G11B10·RGBA16F)과 최종 톤매핑·복사 패스, 루트 시그니처·디스크립터 테이블, DXIL 셰이더 변환), 어느 단계에서 사라지는지 가르는 시험을 `nwd3d12_godotinit`에 넣습니다: Godot과 같은 상태로 삼각형을 그려 중간 렌더 타깃과 최종 표시 자원을 각각 읽어 값 확인(깊이 방향 두 가지, 형식별, 인스턴싱, 인덱스 16/32비트, 톤매핑식 전체 화면 패스).
2. 배치 1D 텍스처의 할당 정보 크기(`size=18446744073709486080`) 고치기.
3. `measure-d3d12-draw`가 그리기마다 한 줄씩 찍혀 추적이 80 MB가 됩니다 — 거절·측정 전용 모드에서는 성공한 그리기 줄을 찍지 않게(또는 처음 몇 개만) 줄이십시오.

### 기본 시험 (2788, 11:37~11:50)

`nwgpuprobe18 tex ui interop present`: arm64 45/45, x64 45/45. Blender 4.5.9 기본 시험: 정상, 거절 0줄. GravityMark D3D12(`-info 0 -fps 0`): 점수 10,153, 60.8 프레임/초(2784 때 10,327 / 61.8과 같은 수준). Edge와 G1 x64, G6은 돌리지 않았습니다.
