# S283 — GPU 풀 창 크기를 실행기에서 정하기 (2026-11-27) [빌드만, 실기 전]

> 표기: **[사실]** = 코드·기록으로 확인. **[계산]** = 코드의 식에 값을 넣어 셈. **[가설]** = 확인하지 않은 추측. **[빌드만]** = 빌드·호스트 시험까지만 함.
> 맥미니에서는 돌지 않았습니다. 평소 바이너리·실행기·래퍼, `port-j274/gpu/driver-p15`, `m1n1-gpu-hv2`는 고치지 않았습니다.

## 0. 결론

1. **하이퍼바이저 g283A를 만들었습니다 [빌드만].** g262U에 풀 창 크기를 실행기에서 받는 것만 더했습니다. 실행기 변수 `NWOAS_AGX_POOL_SIZE_MIB`(기본 4096). 중개 표는 지금처럼 "창 + 512 MiB"를 따라 커집니다(6144 → 6656 MiB).
2. **기본값(4096)에서는 g262U와 같습니다 [사실: 호스트 시험].** 실행기가 보내는 512바이트 설정이 원래 모듈과 바이트까지 같고(`test_module_blob.py`), 하이퍼바이저의 크기·중개 표·저장량 계산이 g262U 상수·실기 기록 값과 같으며(`test_pool_size.c`), 목적 파일 141개 가운데 다른 것은 바꾼 `nwoas_agx_broker.o`와 판 이름 글자만 다른 `main.o`·`usb_dwc3.o`뿐입니다.
3. **6144 MiB는 들어갈 자리가 있습니다 [사실: 코드·기록].** `0xd00000000`부터 vGIC `0xF00000000`까지 8 GiB가 비어 있습니다(2장 표). 6144 창은 `0xe80000000`에서 끝납니다. 하이퍼바이저 힙도 남습니다 [계산: +8.9 MB, 남은 자리 93 MB].
4. **실기에서 큰 창은 한 번도 돌지 않았습니다 [사실].** 4 GiB를 넘는 창으로 Windows가 켜지는지, KMD가 6144 구역을 받는지는 5장 순서로 확인해야 합니다.

## 1. 찾은 자리 (g262U 소스 = `m1n1-gpu-hv2`(g260O) + g262P·Q·R·T·U 패치)

| 무엇 | 자리 | 지금 값 |
|---|---|---|
| 풀 창 크기 | `src/nwoas_agx_broker.c` 116 `HV_AGX_POOL_WINDOW_CAPACITY` | `0x100000000` 고정. 실행기로 바꿀 길 없음 |
| 중개 표 여유 | 같은 파일 117 `HV_AGX_BROKER_EXTRA_BYTES` | `0x20000000`(512 MiB) |
| 중개 표 크기 | 같은 파일 375~390 `pool_window_select()` | (창 + 512 MiB) / 16 KiB, 게스트 RAM 쪽수가 상한 → 294,912쪽. 기록 줄 "GPU broker table 294912 system pages (23937024 bytes)" |
| 힙 예산 | 같은 파일 317~330 `pool_window_bytes_needed()`, 965~975 | 창 쪽 배열 + RAM 비트맵 + 단계2 L3 표(32 MiB마다 16 KiB) + 중개 표 저장 |
| 단계2 창 준비 | `src/hv_vm.c` 4883 `hv_window_prepare()` | 32 MiB 정렬, 끝 ≤ `BIT(vaddr_bits)`, 이미 매핑된 쪽 있으면 거절. L3 표는 힙에서 `memalign`(334~358) |
| 창이 RAM·브로커 쪽과 겹치면 거절 | `nwoas_agx_broker.c` 347~352, `hv_agx_pool_window.c` 46~48 | 크기와 상관없음 |
| 드라이버에 알리는 레지스터 | `hv_agx_pool_window.c` 273~274 `REG_CAPACITY` = `w->capacity`, `REG_BROKER_PAGES`; 오프셋은 `agx_shared/include/apple_agx_pool_window_abi.h` | KMD가 읽어 따름(`driver-p15/PATCHES.md` P53 차례 2 B) |
| 풀 창 코드의 폭 | `hv_agx_pool_window.c` 전체 `uint64_t` | 4 GiB 넘는 오프셋에서 잘림 없음 [사실: 코드, 호스트 시험 5장] |
| 설정 구조체 | `src/nwoas_agx.h` `struct nwoas_agx_config`(512 B, packed, 크기·판 검사) | 남는 칸 없음. `flags`의 0x1·0x2·0x4만 씀, 나머지 비트는 거절(`nwoas_agx_broker.c` 149) |
| 실행기 파이썬 | `port-j274/gpu/hv/tools-hv2/agx_hv2_module.py` 29, 59 | `NWOAS_AGX_POOL_IPA`만 받음. 크기 변수 없음 |
| 평소 실행기 | `agxdcp-s269-guest-test.sh` 106~114 | `NWOAS_S269_POOL=1` → `0xd00000000`. 모듈 지문 고정(174) |
| 평소 래퍼 판정 | `bt-s268/run-s269.sh` 65 | `bytes=0x100000000`을 문자 그대로 찾음 → 큰 창이면 `pool armed=0`으로 틀리게 나옴 |
| 맥북 없이 켜기 | `port-j274/gpu/hv/hv2-g262Q-to-s264.patch` 1963(겹침 검사 `0x100000000` 고정), 2151~2153(설정을 C가 꾸림, `flags`는 `agx_cfg_flags` 그대로), `standalone-s264/s264i.py` 22 | 6장 |

## 2. `0xd00000000` 위로 비어 있는 곳

| 쓰는 것 | 주소 | 출처 |
|---|---|---|
| IPA 폭 | 36비트 → 끝 `0x1000000000` | 기록 "HV: Initializing for 36-bit PA range"(`logs/retest40-22h2.run14.log` 111), `hv_vm.c` 260 |
| 파이썬이 만든 단계2 지도의 끝 | `PT[bffe20000:c00000000] -> HW:RAM-HIGH`가 마지막 | `logs/launcher-agxdcp269-pool-20261127-091813.out`·`agxmed1g-…JLoVYa`의 PT 줄 |
| 풀 창(지금) | `0xd00000000`–`0xdffffffff` | 같은 부팅 "pool window v1 IPA=0xd00000000 bytes=0x100000000" |
| 0xc~0xf 대역의 하이퍼바이저 상수 | vGIC `0xF00000000`(DIST), `0xF10000000`(REDIST), `0xF20000000`(ITS) 뿐 | `hv_vgic.c` 74~81, `src/*.c *.h` grep |
| Mu 메모리 지도 | MMIO는 `0x780000000` 아래와 `0xF00000000`·`0xF10000000`·`0xF20000000`(GIC) | `fw-btmadt-s280-mu/Silicon/Apple/T810XFamilyPkg/Include/Library/T810XFamilyVirtualMemoryMapDefines.h` 22~63, `MemoryInitPeiLib.c` 581~700 |
| S280 ACPI 표 | 0xc 이상의 주소는 MADT의 `0xF20000000` 하나 | `T810XFamilyPkg/AcpiTables` grep |

→ `[0xd00000000, 0xF00000000)` = 8,192 MiB가 비어 있습니다. 6144는 `0xe80000000`에서, 8192는 vGIC 시작 주소에 딱 붙어 끝납니다(32 MiB 경계라 L3 표를 나눠 쓰지 않음) [사실: 위 표].

## 3. 바뀐 것 (`hv2-g262U-to-g283A.patch`, 바탕 g262U)

| 파일 | 내용 |
|---|---|
| `src/nwoas_agx_pool_size.h` (새) | 크기 풀기·검사·중개 표 쪽수 계산(하드웨어 접근 없음). `flags` 8~15비트 = 64 MiB 단위, 0 = 4096 MiB |
| `src/nwoas_agx_broker.c` | ① `HV_AGX_POOL_WINDOW_CAPACITY`를 상수 대신 `nwoas_agx_pool_bytes(cfg.flags)`로(쓰는 곳 7군데는 그대로) ② `flags` 검사에 8~15비트 허용 ③ 크기가 주어졌을 때만: 풀 주소 있음, 4096 이상, 32 MiB 정렬, `BIT(vaddr_bits)` 안, vGIC와 안 겹침. 어기면 `config REFUSED: pool window size …`, 맞으면 `config: G283A pool window size <n> MiB, GPU broker table wanted <p> system pages` 한 줄 |

- 크기를 `flags`에 실은 까닭 [사실: 코드]: 구조체 크기(512)를 바꾸지 않아 기본값의 설정 바이트가 그대로이고, g262U는 이 비트를 모르는 비트로 거절하므로(`nwoas_agx_broker.c` 149) 큰 창을 요청한 실행기가 옛 하이퍼바이저에서 조용히 4 GiB를 받는 일이 없습니다(실행기 모듈의 `assert ret == 1`에서 멈춤, Windows는 시작 안 함).
- 0 단위(기본)에서는 새 검사도, 새 기록 줄도 없습니다. `vaddr_bits`는 `hv_init()`에서 정해지고, 실행기 모듈은 `hv.init()` 뒤에 돕니다(`m1n1_windows/proxyclient/tools/run_guest.py` 56) [사실].
- 실행기 쪽: `agx_hv2_module_s283.py` = 원래 모듈 + `NWOAS_AGX_POOL_SIZE_MIB`(64의 배수, 4096~16320, 풀 주소 필요). 4096·빈 값·없음이면 원래 모듈과 같은 바이트와 같은 기록 줄.

## 4. 빌드와 호스트 시험 [빌드만]

| 판 | 크기 (B) | sha256 | 경고 수 |
|---|---|---|---|
| g262U (사본에서 재현) | 2,326,528 | `7ef111d7e0bcc1b2b769818354e860afd26e8773f233e9757f9461a529ce9d7a` (기록과 같음) | 44 |
| g283A | 2,326,528 | `08e0b81abb2e7d8e914d7d892ec0cd6117217346a3de58d6383b49bf9e832fd7` | 44 |

- 재현: `bash build-g283a.sh <새 폴더>` (`U_WORK=`로 이미 만든 g262U 작업 폴더를 씀, `WANT=<sha>`면 비교). 두 번(`g283A-1`, `g283A-2`) 빌드해 sha256이 같았습니다(`logs/build-g283A-1.txt`, `-2.txt`의 "g283A reproduced").
- 바이너리: `out/m1n1-g283A-agx-hv2-poolsize.bin`(+ `.elf`), 지문 `out/SHA256SUMS`. 평소 경로에는 넣지 않았습니다.
- 작업 사본: `~/Desktop/DEV/NWOAS/m1n1-gpu-hv2-s283/`(`src-g262U`, `build-g262U`, `src-g283A`, `g283A-1`, `g283A-2`).

| 시험 | 결과 | 보는 것 |
|---|---|---|
| `hosttest/test_pool_size.c` | 44/44 | 기본값 = g262U(294,912쪽, 23,937,024 B — 11-27 09:18 실기 기록과 같음, L3 표 128개); 6144·8192의 쪽수·끝 주소; 거절 9가지; 힙; `hv_agx_pool_window.c`를 그대로 묶어 4096·6144·8192 창을 1 GiB씩 채우기·끝 쪽 주소·한 쪽 더 = Capacity·끝 1 GiB 풀었다 다시 매핑·모두 풀기 |
| `hosttest/test_module_blob.py` | 23/23 | 원래 모듈과 S283 모듈을 가짜 hv/u/p로 돌려 설정 바이트 비교. 기본·4096·빈 값·풀 끔·로그 모드 모두 같음. 6144는 바이트 45 하나(`flags` 0x2 → 0x6002)만 다름. 잘못된 크기 6가지 거절 |
| `hv-latch-g262U/hosttest/test_latch.c` | 18/18 | g262U 고침이 그대로인지 |
| `tools-hv2/hosttest`(run.sh의 명령, 소스만 사본) | S251 밖 31 PASS·0 FAIL (g262U와 같음) | 아래 참고 |
| 목적 파일 비교(디버그 정보 뺌) | 141개 중 3개 다름 | `nwoas_agx_broker.o`(바꾼 것), `main.o`·`usb_dwc3.o`(판 이름 "g262U"→"g283A" 글자만, 바이트 비교로 확인) |

| 창 (MiB) | 창 끝 | 중개 표 (쪽 / MiB) | 중개 표 저장 (B) | L3 표 | 힙 더 씀 (B) |
|---|---|---|---|---|---|
| 4096 | 0xe00000000 | 294,912 / 4,608 | 23,937,024 | 128 | 0 |
| 6144 | 0xe80000000 | 425,984 / 6,656 | 30,752,768 | 192 | 8,912,896 |
| 8192 | 0xf00000000 | 557,056 / 8,704 | 45,957,120 | 256 | 26,214,400 |

- 힙: 11-27 부팅에서 설치 뒤 남은 자리는 93,346,176 B(`heap … ->0x8067e2680`, `heap_limit=0x80c0e8000`) [사실: 기록]. 6144·8192 모두 들어갑니다 [계산].
- 알려 둘 것: `tools-hv2/hosttest`의 S251 화면 서비스 부분은 고치지 않은 g262U 소스에서도 똑같이 FAIL 13줄을 내고 `test_scanout_svc.c` 511의 기다림에서 끝없이 돕니다 [사실: `logs/tools-hv2-hosttest-g262U-15s.txt`와 `-g283A-15s.txt`, 앞 3000바이트 같음]. 까닭은 g251F 때 쓴 시험이 뒤의 화면 서비스 변경과 어긋난 것 또는 함께 묶는 `driver-p15` 헤더가 바뀐 것으로 보입니다 [가설]. 그래서 15초에서 자르고 S251 밖만 셉니다(31/0을 고정값으로 비교하므로 `driver-p15`가 바뀌면 이 숫자도 달라질 수 있음). 처음 시도 때 이것을 몰라 시험이 멈췄고, 제가 띄운 그 백그라운드 작업을 작업 중지 도구(TaskStop)로 멈췄습니다(kill/pkill은 쓰지 않음, 기록 `logs/build-g283A-1-stopped-test_hv2-hang.txt`). 그 시도의 작업 폴더 `g283A-1`(제가 몇 분 전에 만든 것)은 지우고 같은 이름으로 다시 빌드했습니다.
- 돌리지 않은 것: `standalone-s264/s264i_offline_test.py`. s264I 소스(`build-s264i.sh`의 작업 폴더, s264A~H를 다시 빌드해야 함)가 필요하고, 이번 변경은 s264 트리를 건드리지 않아 그 시험이 볼 것이 없습니다.

## 5. 실기 절차서 (지휘 세션용 — 이 문서를 쓴 에이전트는 실행하지 않았습니다)

실행기 사본: `agxdcp-s283-guest-test.sh`(= S269 + g283A + 모듈 사본), `run-s283.sh`(= run-s269 + 크기에 맞춘 판정, 결과 `runs/run-s283-*.txt`). 둘 다 `make_s283.py`가 만들고 원본 sha256을 머리말에 적습니다. 평소 실행기와의 차이는 `diff`로 보면 위 내용뿐입니다.

기록 주의 [사실: 11-27 09:18 기록]: 하이퍼바이저의 설정 단계 줄(`config accepted`, 새 `config: G283A …`·`config REFUSED: pool window size …`)은 지금 남는 기록 어디에도 잡히지 않습니다(`.vuart`·실행기 기록·`.out`을 찾아봄). 잡히는 것은 실행기 기록(`$LOG`)의 `HVLOG: NWOAS-AGX …` 줄과 `.vuart`의 설치 단계 줄(`pool window …`, `GPU broker table …`, `MEDIATE armed …`)입니다. 아래 판정은 이 둘로만 합니다.

1. **기본값으로 한 번(평소와 같은지)**: Windows가 평소 구성으로 떠 있을 때 `bash gpupool-s283/run-s283.sh <지금 .out> <지금 .link>`(멈춰 있으면 `… idle -`).
   - `$LOG`: `HVLOG: NWOAS-AGX config mode=2 ret=1 … pool=0xd00000000 …`, `HVLOG: … S283 pool window size` 줄은 **없음**.
   - `.vuart`: `pool window v1 IPA=0xd00000000 bytes=0x100000000 broker+0xe00`, `GPU broker table 294912 system pages (23937024 bytes)`, `MEDIATE armed … pool=1`.
   - `pool armed=1`, 끝 줄 `S283 DONE … pool=1 pool_mib=4096 el2_exc=0`.
   - Windows: `nwgl_probe.exe --pool-receipt`의 `pool-bounds` 줄 `segment_mib=4096 broker_mib=4608 broker_bound_mib=4352 … share_bound_mib=6415`(지금과 같음).
   - 이 단계가 "기본값 = g262U"의 실기 증거입니다. 호스트 쪽 증거는 순수 함수 시험·설정 바이트 비교·코드 읽기이고, 바꾼 `nwoas_agx_broker.c` 줄(비트 허용, 크기 매크로) 자체를 돌리는 호스트 시험은 없습니다.
2. **6144로**: `NWOAS_AGX_POOL_SIZE_MIB=6144 bash gpupool-s283/run-s283.sh <지금 .out> <지금 .link>`.
   - `$LOG`: `HVLOG: NWOAS-AGX config mode=2 ret=1 …`, `HVLOG: NWOAS-AGX S283 pool window size 6144 MiB flags=0x6002 ret=1`.
   - `.vuart`: `pool window v1 IPA=0xd00000000 bytes=0x180000000 broker+0xe00`, `GPU broker table 425984 system pages (30752768 bytes)`, `MEDIATE armed … pool=1`.
   - `pool armed=1 (want window 0x180000000, broker 425984 pages)`, 끝 줄 `S283 DONE … pool=1 pool_mib=6144 el2_exc=0`.
   - Windows `--pool-receipt`: 기대 `segment_mib=6144`, `broker_mib=6656`, `broker_bound_mib=6400`, `share_bound_mib=6415` [계산: 구역 = min(6144, 6400, 6415) = 6144, `render_pool_demand.c` 333~348]. 승인 한도는 5,888 MiB가 됩니다(구역 − 256).
   - 그다음 지휘 세션이 정한 Blender 무거운 장면(B26과 같은 것)에서 `segment_refusals`·거절 줄.
3. **실패했을 때 되돌리기** — 세 경우가 다릅니다.
   - (가) 설정 거절: `$LOG`에 `ret=0`과 `AssertionError: HV refused the AGX config`, 래퍼는 `ABORT: launcher exited before worker`. 실행기가 `run_guest.py --strict-init`으로 모듈을 돌려 예외가 나면 `hv.start()`(126) 전에 끝나므로 Windows는 시작하지 않습니다 [사실: `m1n1_windows/proxyclient/tools/run_guest.py` 105~110, `agxdcp-s283-guest-test.sh`의 `-r --strict-init`]. 되돌리기 `bash bt-s268/run-s269.sh idle -` — 이 상태에서 `reboot.py`가 듣는지는 확인하지 않았습니다 [가설]. 안 되면 전원 버튼.
   - (나) 설치 단계 실패: `.vuart`에 `pool window REFUSED`·`pool window unavailable`(풀만 빠짐, MEDIATE는 켜짐) 또는 `install REFUSED`(GPU 중개 전체가 빠짐). `nwoas_agx_install()`은 값을 돌려주지 않고 `hv_start()`는 그대로 게스트를 시작합니다(`src/hv.c` 175~177) [사실]. Windows는 뜨고 래퍼는 `pool armed=0`을 찍은 채 D28로 이어 갑니다(멈추지 않음). 6144에서 가장 그럴듯한 새 실패는 "단계2 범위가 비어 있지 않음"입니다 [가설]. 되돌리기는 W4 재시작: `bash bt-s268/run-s269.sh <s283 .out> <s283 .link>`.
   - (다) Windows가 떴는데 이상함(GPU 오류·화면 이상·장치 제거): 같은 W4 재시작.
   - 부팅 중 멈추거나 프록시 장치가 사라지면 전원 버튼으로 맥미니를 끄고 켠 뒤 `bash bt-s268/run-s269.sh idle -`가 필요할 수 있습니다(콘치님 손).
4. **위험 [가설]**: 큰 창은 처음입니다. 하이퍼바이저 쪽 검사가 막는 것은 겹침·주소 범위·힙까지이고, Windows VidMm이 6 GiB 구역을 받는 것, KMD의 `MmMapIoSpaceEx(0xd00000000, 6 GiB)`, 구역 3의 GPU 주소(0x1700000000 + 6 GiB)가 구역 1·2와 안 겹치는지는 실기로만 압니다(겹치면 KMD가 풀을 켜지 않고 영수증 상태 6, `PATCHES.md` P53 B). Windows 메모리 13.3 GiB 가운데 최대 6 GiB가 풀로 갈 수 있습니다.

## 6. 맥북 없이 켜기(s264I)에 필요한 것 [구현 안 함]

필요합니다. 하이퍼바이저와 C 기본값 둘 다입니다.

1. 하이퍼바이저: 같은 패치를 s264I 트리에 대야 합니다. `m1n1-standalone-s264`와 `m1n1-gpu-hv2`에 `patch --dry-run`으로 걸림 없이 들어갑니다(적용 안 함).
2. 크기 전달: s264는 AGX 설정을 C가 직접 꾸리고 `flags`에 `cfg->agx_cfg_flags`를 그대로 씁니다(`hv2-g262Q-to-s264.patch` 2153). 그래서 192 B 설정의 구조는 그대로 두고 `agx_cfg_flags`를 `0x2` → `0x6002`(6144)로 하면 됩니다. C 기본값은 `s264_default_config()`(`out-s264I/hv2-s264H-to-s264I.patch` 129 `c->agx_cfg_flags = 0x2`), ESP 파일은 `s264i_make_cfg.py`에 `--pool-mib` 같은 선택을 더해 그 칸만 바꿉니다. s264 실행 순서도 `hv_init` 다음에 AGX 설정입니다(`hv2-g262Q-to-s264.patch` 2045, 2176).
3. 겹침 검사: s264 계획기가 소리·Wi-Fi 창과 풀의 겹침을 `0x100000000` 고정 크기로 봅니다(`hv2-g262Q-to-s264.patch` 1963). 크기를 `flags`에서 읽게 고쳐야 정확합니다(지금 창들은 `0x6e0900000` 아래라 6144에서도 겹치지는 않음 [사실]).
4. 시험: `s264i_offline_test.py`·`s264i_compare.py`의 기대 바이트(설정 192 B, AGX 512 B)를 새 값으로.

## 7. 8192 MiB에 더 필요한 것 [구현 안 함]

| 무엇 | 상태 |
|---|---|
| 하이퍼바이저 | g283A가 받습니다(창 끝 = vGIC 시작, 힙 +26 MB) [계산]. 실기 전 |
| 중개 표 | 8,704 MiB ≥ 필요한 8,448 [계산] |
| Windows 정책 | 기본 50%면 구역이 6,400에서 멈춤. `HKLM\SYSTEM\CurrentControlSet\Control\GraphicsDrivers\MemoryManager\SystemPartitionCommitLimitPercentage` ≥ 64(최대 80) + 재부팅 필요(`PATCHES.md` P53 B) |
| 기본 몫 너머 성장 규칙 | 구역이 기본 몫(6,400)보다 커지면 KMD의 `HighMemoryCondition` 규칙이 켜짐(같은 곳) |
| 자리 | 8 GiB를 넘기려면 창 주소를 `0xc00000000`으로 내려야 합니다(그 아래 4 GiB도 비어 있음, 2장). 실행기의 `0xd00000000` 고정을 바꾸는 일 |
| GPU 페이지 표 | `HV_AGX_GPUVA_V5_TABLES` 4096개 × 32 MiB = 128 GiB라 상한이 아님 [계산: `hv_agx_gpuva_v5.h` 11~16] |

## 8. 확인 못 한 것

- 큰 창으로 Windows가 켜지는지, KMD가 `segment_mib=6144`를 받는지 (실기 전).
- 구역 3의 GPU 주소가 구역 1·2와 겹치지 않는지(이 보드의 구역 1·2 실제 주소 미확인, P53과 같음).
- `tools-hv2/hosttest`의 S251 부분이 g252 이후 어긋난 까닭(이번 변경과 무관, g262U에서도 같음).

## 9. 실기 결과 (2026-11-27, 지휘 세션, 콘치님 재석) [사실]

| 단계 | 결과 |
|---|---|
| 1. g283A 기본값(15:43~15:45) | `config mode=2 ret=1`, `pool window v1 … bytes=0x100000000`, `GPU broker table 294912 system pages`, `MEDIATE armed … pool=1`, `pool armed=1`, D28 뒤 EL2 예외 0, `S283 DONE`. S283 크기 줄 없음. 콘치님 눈: 부팅 정상. 기록 `runs/run-s283-20261127-154328.txt` 계열(`wrap-step1-154328.txt`) |
| 2. 6144 MiB(16:09~16:11) | `S283 pool window size 6144 MiB flags=0x6002 ret=1`, `bytes=0x180000000`, `GPU broker table 425984 system pages (30752768 bytes)`, `MEDIATE armed … pool=1`, `pool armed=1 (want window 0x180000000, broker 425984 pages)`, EL2 예외 0, `S283 DONE`. 기록 `runs/run-s283-20261127-160914.txt` |
| 2의 Windows 쪽(19:49, 3시간 반 켜 둔 뒤) | `segment_mib=6144 admit_mib=5888 base_segment_mib=6144`, `broker_mib=6656 broker_bound_mib=6400 share_bound_mib=6415`, `peak_reserved_mib=3813 reserve_failures=0 segment_refusals=0`, DXGI `local_budget_mib=6328`, 드라이버 30.0.2793.0 상태 OK, 1920x1080. 원문 `apps-s282/runs/P3-pool-receipt-20261127-194923.txt` |

기대값(5장 2)과 전부 일치합니다. 무거운 장면에서의 거절 수 비교(B26)는 아직 돌리지 않았습니다. 주의: `run-s283.sh`는 `S283 DONE`을 찍은 뒤에도 실행기를 자식으로 둔 채 끝나지 않으므로, 끝났는지는 결과 파일의 DONE 줄로 봐야 합니다(지휘 세션이 종료 알림을 기다리다 3시간 반을 허비함).
