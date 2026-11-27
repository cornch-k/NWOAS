# S285 — 모니터 전원을 껐다 켜면 화면이 안 들어오는 문제: 하이퍼바이저 g285A (2026-11-27) [빌드만, 실기 전]

> 표기: **[사실]** = 코드·기록으로 확인. **[계산]** = 코드의 식이나 기록 값으로 셈. **[가설]** = 확인하지 않은 추측. **[빌드만]** = 빌드·호스트 시험까지만 함.
> 맥미니에는 아무것도 보내거나 실행하지 않았습니다(시리얼 장치·`run-*.sh`·`reboot.py` 사용 안 함). `display-s284`, `m1n1-gpu-hv2-s284`, `port-j274/gpu/driver-p15`는 읽기만 했습니다.

## 0. 결론

**g285A를 스위치 모두 끈 기본값으로 평소처럼 쓰면 됩니다. 다음에 모니터 전원을 껐다 켤 때 감시가 무엇을 물었고 DCP가 무엇을 답했는지가 기록에 남으므로, 고침 후보 두 개는 그 기록을 본 뒤에 켤지 정하면 됩니다 [빌드만].**

1. **감시는 화면 갱신 때문에 굶지 않습니다 [사실: 코드].** 표시 한 번이 끝나면 반영 판정(17 ms)을 기다리는 동안 `present_active`가 거짓이고, 다음 표시는 그 판정이 끝나야 받기 때문입니다(1장 ③). 그래서 (나)는 만들지 않았습니다.
2. **색 모드 수가 0이 되는 경우는 g284A가 이미 끊김으로 봅니다 [사실: g284A `display.c` 1750].** 그날 화면이 돌아온 `hpd 0, modes 45/0`도 이 경로로 잡혔습니다. 놓치는 것은 색 모드 수가 0이 아닌 다른 값으로 바뀌는 경우뿐이고, 이 경우는 스위치 (가)로 넣었습니다(기본 끔).
3. **실제로 신호를 버리는 경로가 하나 있습니다 [사실: 코드].** 감시의 GET_HPD가 날아가 있는 동안 다른 요청이 들어오면 `nwsvc_watch_drain`이 그 답을 대신 읽습니다. 이때 타이밍 수가 바뀐 답이면 새 값만 저장하고 다시 연결을 하지 않으며, 다음 답부터는 바뀐 것으로 보지도 않습니다. 이 경우는 스위치 (나')로 넣었습니다(기본 끔). HPD가 낮아진 답은 이 경로에서도 버려지지 않습니다.
4. **그날(20:27) 기록에는 감시가 끊김을 봤다는 흔적이 없습니다.** 가능한 설명은 셋입니다 [가설: 무엇인지 g284A는 기록하지 않음]. ㄱ) 그 시각에 감시가 묻지 못했다(코드상 화면이 켜져 있고 순서가 돌지 않으면 1초마다 묻습니다. 그 시각 근처에 순서 줄은 없었습니다). ㄴ) DCP의 답(hpd·타이밍 수·색 모드 수)이 그동안 바뀌지 않았다. ㄷ) 1초보다 짧게만 바뀌었다. g285A는 이 셋을 가리는 기록을 남깁니다.
5. **(다) 값이 전혀 안 변하는 모니터를 알아챌 방법은 iBoot 통로의 호출 9개 안에 없습니다 [사실: 코드].** 연결 상태를 알려 주는 호출은 GET_HPD 하나뿐이고, 그 답은 hpd·타이밍 수·색 모드 수와 해석 안 된 3바이트입니다. 다만 아직 모르는 정보원이 둘 있습니다. 하나는 그 3바이트이고, 다른 하나는 DCP가 이 통로로 먼저 보내는 메시지입니다(지금은 버려지고 기록도 안 됨). g285A는 이 둘을 기록만 하고 고침에 쓰지 않습니다.

## 1. 모니터 전원 끄기·켜기를 놓칠 수 있는 경로 (g284A 기준)

줄 번호는 `m1n1-gpu-hv2-s284/g284A-1/src-g284A/src/` 파일 기준입니다(최상위 `m1n1-gpu-hv2-s284/src-g284A/src/display.c`와 같은 파일임을 `cmp`로 확인했습니다).

| # | 경로 | 언제 참인가 | 놓치는가 | 근거 |
|---|---|---|---|---|
| ① | 화면 꺼짐(`powered=false`) | Windows가 SET_POWER(0)을 보내 끝난 뒤부터 다음 켜기가 끝날 때까지 | 그동안은 묻지 않습니다. 켜기 순서가 처음부터 HPD를 다시 묻고 모드를 다시 설정하므로, 꺼진 동안의 변화는 켜기 순서가 대신 처리합니다 | `display.c` 1810, 2128(켜기·끄기가 끝나야 `powered`가 바뀜) |
| ② | 순서 진행 중(`nwsvc_seq_busy`)·해제 중(`quiescing`) | 켜기·끄기·모드 바꾸기·해제(RELEASE) 순서가 도는 동안. 한 번에 0.1~0.4 s(기록), 최악 약 24 s [계산: s284 README 1장 (b)] | 그동안 미룹니다. 순서가 끝나면 바로 다음 틱에 묻습니다(`watch_next`가 이미 지났으므로) | 1810, 1812, 1313~1317 |
| ③ | 화면 갱신 중(`present_active`) | `present_begin`(1894)에서 APPLIED(1918, 1933)까지, 기록상 평균 1.0~1.1 ms·최대 9.6 ms | **굶지 않습니다.** APPLIED 다음 서비스는 반영 판정 대기(`PRESENT_LATCH_POLL`)로 가고(조건인 능력 비트 4·5·6 = 0x70이 기록의 caps 0x37f에 들어 있음, `hv_agx_scanout_broker.h` 33~35), 기본 17,000 µs 동안 WAITING을 돌려줘 틱의 반복이 끝난 뒤 감시가 돕니다. 다음 표시는 IDLE에서만 받으므로(`take_request`) 표시마다 보통 17 ms(모드 설정이 그 표시를 대신 반영한 경우만 더 짧음)는 `present_active`가 거짓입니다 | `hv_agx_scanout_service.c` 295~298, 319~320, 363~364 · `nwoas_agx_broker.c` 728~733 · `nwoas_agx.h` 89 · 기록 `present #1024 … apply avg 1001 max 9574 us` |
| ④ | `watch_next` | 답을 받은 뒤 1 s(1743), 제출 실패 뒤 1 s(1817), 다시 연결 끝 뒤 1 s(1798) | 1 s보다 짧은 끊김은 놓칩니다(g254L 때부터 알려진 한계). 화면이 오래 꺼졌다 켜지면 `watch_next`가 이미 지나 있어 켜기가 끝난 틱에 바로 묻습니다 | 1171, 1743, 1798, 1812, 1817 · `port-j274/gpu/hv/README-dcp-s251.md` 12장 |
| ⑤ | **drain이 답을 대신 읽음** | 감시의 GET_HPD가 날아가 있는 동안 표시·켜기/끄기·해제·모드 바꾸기 요청이 들어올 때. 그 함수는 `powered=false`로 둔 채 답을 처리합니다 | **타이밍 수만 바뀐 답은 버려집니다.** 1758에서 새 값이 저장되고 1759에서 다시 연결을 건너뛰며, 다음 답은 같은 값이라 바뀐 것으로 보지 않습니다. HPD 낮음은 `watch_lost`가 남아 다음 답에서 다시 연결합니다(버려지지 않음) | 1765~1782(1773~1776), 1757~1760 · 부르는 곳 1892, 1974, 2091, 2163 |
| ⑥ | drain이 20 ms 안에 못 읽음 | GET_HPD 답이 20 ms 넘게 늦을 때 | 감시는 그대로 진행하고, 들어온 요청만 실패합니다(표시면 PRESENT_FAILED) | 1779~1780, 1892 |
| ⑦ | 판정 규칙 | 연결로 보는 답 = hpd > 0 이고 타이밍 수 > 0 이고 색 모드 수 > 0 | 셋 중 하나라도 0이면 끊김으로 봅니다(**색 모드 수 0도 이미 포함**). 다시 연결로 보는 것은 "끊김 → 연결" 또는 "타이밍 수 변화"뿐입니다. 색 모드 수가 0이 아닌 다른 값으로 바뀌는 것과 셋이 모두 그대로인 것은 놓칩니다 | 1750, 1757 |
| ⑧ | GET_HPD 제출 실패 | 통로가 다른 명령에 잡혀 있거나, 명령 하나가 시간을 넘겨(0.5 s) 통로가 "독 묻음" 상태가 됐을 때 | 줄도 셈도 없이 1 s 뒤 다시 시도합니다. 독 묻음은 풀어 주는 함수(`afk_epic_command_reap`)를 부르는 곳이 없어(소스 트리 전체 `grep`: `afk.c` 정의와 `afk.h` 선언뿐) 계속 실패합니다. 이때는 켜기 순서도 `get_hpd submit failed`로 실패합니다 | 1814~1817 · `afk_command.c` 15~20 · `afk_command_owner.c` 15~27 · `afk.c` 742(정의만 있고 부르는 곳 없음) |
| ⑨ | GET_HPD 답 실패 | 명령 실패·시간 초과 | 처음 8번만 `GET_HPD failed` 줄을 찍고 상태는 그대로 둡니다 | 1745~1748 |
| ⑩ | 켜기 순서의 HPD 단계 | 켜기 순서가 HPD를 최대 10번 100 ms 간격으로 물을 때 | "연결 안 됨" 답을 몇 번 받았는지 기록하지 않습니다(감시 상태에도 넣지 않음) | 1465~1484 |

### 그날 기록에서 본 것 (`logs/agxmed1g-s249-20261127-195820.s4h3MG.vuart`)

| 무엇 | 값 | 표기 |
|---|---|---|
| 파일 전체의 S254 줄 | 1836·1837·1841행 세 줄뿐(`GET_HPD failed` 0줄) | [사실] |
| 20:27 무렵 HV 시각 | t ≈ 1700~1760 s. 파일 마지막 S233 줄 t=2156 s ≈ 파일 수정 시각 20:34:06(`stat`)으로 놓고 셈. 보고 시각이 분 단위라 폭이 넓음 | [계산] |
| t=1600~1843 s 사이의 화면 줄 | 없음(S233 통계 줄은 10 s마다 이어짐 → 기록이 끊긴 것은 아님) | [사실] |
| 1774~1779행 화면 끄기 3번(t≈1843~1853, 약 20:29), 1809~1813행 켜기 380,465 µs(t≈2004~2014, 약 20:31:3x), 1814~1819행 끄기 3번, 1827~1834행 켜기 117,569 µs(t≈2014~2024) | 지휘 세션 작업 21번 `APPS M3 display power cycle from the user session (monitor off 3 s, then on)`은 20:31:02에 `waited_s=96 done=False`로 끝남(`…link/job-21.log` 수정 시각). 첫 끄기는 이 작업이 낸 것과 시각이 맞음. 두 번째 켜기·끄기·켜기는 작업이 끝난 뒤라 누가 냈는지 모름 | [가설: 시각 대조만, ±10 s] |
| 1812행 켜기 380 ms(평소 103~117 ms) | 켜기 순서의 HPD 단계에서 "연결 안 됨"을 2~3번 받은 것과 맞는 길이(100 ms씩) | [가설: g284A는 횟수를 기록하지 않음] |
| 1836행 `monitor disconnected (hpd 0, modes 45/0)` | 켜기(1834)가 끝난 직후의 감시 답. 타이밍 수는 45로 남고 색 모드 수만 0 — 11-16 g254L 때(`modes 33/0`)와 같은 꼴 | [사실] |
| 1837·1841행 다시 연결 319,423 µs → 화면 돌아옴 | 콘치님 보고와 맞음 | [사실] |

## 2. 바꾼 것 (`hv2-g284A-to-g285A.patch`, 바탕 g284A)

줄 번호는 `m1n1-gpu-hv2-s285/src-g285A/src/` 기준입니다.

| 파일:줄 | 내용 |
|---|---|
| `nwoas_hpd_watch.h` (새, 144줄) | 감시 판정 `nwoas_hpdw_decide()`와 기록 판정 `nwoas_hpdw_record()`. 하드웨어 접근 없음. 스위치가 0이면 g284A의 1737~1761행과 같음(호스트 시험으로 확인) |
| `display.c` 1166~1176 | `watch_lost`·`watch_tcnt`를 `hw.lost`·`hw.tcnt`로 옮김(값은 같음). 기록용 셈(건너뜀·drain·제출 실패·버림·미룸) |
| `display.c` 1482~1499 | 켜기 순서의 HPD 단계: "연결 안 됨" 답이 1번 이상 있었으면 한 줄(최대 64줄) |
| `display.c` 1745, 1757~1779 (1772 `nwsvc_watch_seq_done`) | 다시 연결이 미룬 변화를 지움. 기록 한 줄 함수. 다른 전체 모드 설정이 끝나면 미룬 변화를 지우는 함수 |
| `display.c` 1781~1854 `nwsvc_watch_finish(r, drained)`, 1857~1871 drain | 답을 받으면 먼저 기록, 그다음 판정. drain은 `powered`를 바꾸지 않고 `drained=true`로 부름(g284A와 같은 효과) |
| `display.c` 1874~1931 `display_nwoas_svc_watch_tick` | 물을 때가 됐는데 막혔으면 사유별로 셈(1초 구간마다 한 번). GET_HPD 제출 실패를 셈(처음 8번 한 줄). `display_nwoas_svc_configure_watch()` 새 함수 |
| `display.c` 2148, 2244, 2347, 2378 | 켜기·해제·모드 바꾸기·되돌리기 순서가 끝나면 미룬 변화를 지움(스위치 (나')를 켰을 때만 의미 있음) |
| `display.h` 67~68 | 새 함수 선언 |
| `afk.c` 120~122, 768~777, 791~796 · `afk.h` 52~54 | 이 통로가 우리 명령의 답이 아닌 메시지를 몇 개 받았는지와 마지막 메시지의 머리(종류·분류·하위 종류)를 셈. 처리 방식은 그대로(기록만) |
| `dcp_iboot.c` 611~615 · `dcp_iboot.h` 152~153 | 위 셈을 읽는 함수 |
| `nwoas_agx.h` 86~93 | 실행기 깃발 0x20(색 모드 수 변화), 0x40(drain 답 미룸). DCP 서비스(0x2)가 있어야 함. 모드 깃발(0x8)은 필요 없음 |
| `nwoas_agx_broker.c` 153~159, 214~217, 709~716 | 새 깃발을 받아들이는 검사, 설정 줄, 스위치를 감시에 넘기고 `NWOAS-AGX: G285A HPD watch record on …` 한 줄 |

### 기록 줄 (항상 켬)

| 줄 | 언제 | 최대 |
|---|---|---|
| `NWOAS-AGX: G285A HPD watch record on (S285 lines), switches: colour-count <0\|1>, drain-defer <0\|1>` | 설치 때 한 번 | 1 |
| `NWOAS-DCP-S285 watch hpd=… modes=…/… polls=… skipped_powered=… skipped_present=… skipped_busy=… pad=… size=… drained=… submit_fail=… swallowed=… deferred=… unsol=…/… fix=…` | 첫 답 `(first)`, (hpd, 타이밍 수, 색 모드 수)가 직전 줄과 다를 때(꼬리 없음), 그 셋은 같고 `pad`·`size`·`unsol`만 다를 때 `(aux)`, 300번째 답마다 `(heartbeat)`(화면이 켜져 있으면 약 5분). drain이 읽은 답이면 끝에 `(read by a drain)` | 변화 256줄, aux 32줄, 심박은 제한 없음(시간당 약 12줄) |
| `NWOAS-DCP-S285 on-sequence HPD connected after N not-connected answer(s) (last: hpd=… modes=…/…), … us after the start` | 켜기 순서가 "연결 안 됨"을 1번 이상 받은 뒤 연결됐을 때 | 64 |
| `NWOAS-DCP-S285 change (…) read by a drain was dropped …` / `… kept for the next answer` / `kept watch change dropped: a full modeset just ran` | 1장 ⑤가 실제로 일어났을 때 | 합쳐 32 |
| `NWOAS-DCP-S285 reconnect because …` | 스위치 때문에 다시 연결할 때(색 모드 수·미룬 변화) | — |
| `NWOAS-DCP-S285 watch GET_HPD submit failed (…), #N` | 1장 ⑧ | 8 |

칸의 뜻:

| 칸 | 뜻 |
|---|---|
| `polls` | 받은 답 수(실패 포함) |
| `skipped_powered` / `skipped_busy` / `skipped_present` | 물을 때가 됐는데 막힌 **1초 구간 수**. 사유는 화면 꺼짐 → 순서·해제 진행 → 화면 갱신 순서로 첫 번째 것 하나만 셈. 틱(5 kHz) 수가 아님 |
| `pad` | GET_HPD 답의 해석 안 된 3바이트(답 2~4번째 바이트, 작은 쪽이 먼저). 답이 없으면 `ffffff` |
| `size` | GET_HPD 답 길이(머리 8바이트 뺀 것). 구조체대로면 12 |
| `drained` / `swallowed` / `deferred` | drain이 읽은 답 수 / 그중 g284A 규칙으로 버려진 변화 수 / 스위치 (나')로 미룬 수 |
| `submit_fail` | GET_HPD 제출 실패 수 |
| `unsol=N/XXXXXXXX` | 이 통로가 받은 "답이 아닌 메시지" 가운데 `afk_epic_dispatch_deferred`까지 온 것의 수 / 마지막 것의 종류(8비트)·분류(8비트)·하위 종류(16비트). 머리보다 짧으면 아래 24비트가 `ffffff`. 우리 명령이 날아가 있는 동안에만 읽히므로(감시가 1초마다 물음) 그 밖의 때 온 메시지는 다음 명령 때 셈 [코드 읽기: g284A `afk.c` 680~716, 명령을 폴링할 때만 저장됨. 실기 미확인] |
| `fix` | 켠 스위치(0x1 색 모드 수, 0x2 drain 미룸) |

## 3. 스위치

| 실행기 환경 변수 | 깃발 | 하는 일 | 기본값 | 까닭 |
|---|---|---|---|---|
| (없음) | — | S285 기록 줄 | 항상 켬 | 다음 모니터 전원 껐다 켜기에서 1장의 어느 경로였는지 가리려면 필요 |
| `NWOAS_DISPLAY_WATCH_CCNT=1` | 0x20 | (가) 색 모드 수가 0이 아닌 다른 값으로 바뀌어도 다시 연결 | **끔** | 색 모드 수 0은 이미 잡힘(1장 ⑦). 0이 아닌 값으로 바뀐 사례는 아직 기록에 없음 [가설: 그런 모니터가 있다]. 켜면 DCP가 이 수를 흔들 때마다 화면이 0.3 s쯤 깜박일 수 있음 [가설] |
| `NWOAS_DISPLAY_WATCH_DEFER=1` | 0x40 | (나') drain이 읽은 "바뀐 답"을 버리지 않고 다음 답에서 다시 연결. 그사이 켜기·모드 설정·해제가 끝나면 지움(이미 다시 설정했으므로) | **끔** | 버려지는 경로는 코드로 확인됨(1장 ⑤). 다만 그날 기록은 이 경로와 맞지 않음(타이밍 수는 45로 그대로였음). 첫 실기에서는 기록이 어느 경로였는지 고르게 둠 |
| (만들지 않음) | — | (나) 화면 갱신이 감시를 굶기지 않게 | — | 굶지 않음(1장 ③) |
| (만들지 않음) | — | (다) 값이 안 변하는 모니터 대응 | — | iBoot 호출 9개 안에 방법 없음(0장 5). 주기적으로 무조건 모드를 다시 설정하는 방식은 넣지 않음 |

- 두 스위치를 모두 끄면(기록 줄 제외) 감시는 g284A와 같습니다. 근거는 호스트 시험(4장)과 `display.c` 코드 읽기입니다. 바뀐 것은 판정 함수 호출, 기록, 사유별 셈뿐이고, 셈에 쓰는 시계(`skip_mark`)는 `watch_next`를 건드리지 않습니다.
- g284A 이하는 0x20·0x40 비트가 있으면 설정을 거절합니다(옛 하이퍼바이저가 조용히 무시하지 않음, `test_module_blob_s285.py`).

### (다) iBoot DCP 통로 조사

줄 번호는 g284A 파일 기준입니다.

| 호출 (`dcp_iboot.c` 51~61) | 연결 상태 정보 |
|---|---|
| SET_SURFACE 1, SET_POWER 2, SET_MODE 6, SWAP_BEGIN 15, SWAP_SET_LAYER 16, SWAP_END 18 | 없음(설정·화면 보내기. 답은 결과 코드와 swap id뿐) |
| GET_HPD 3 | hpd(1바이트), 해석 안 된 3바이트, 타이밍 수, 색 모드 수(`dcp_iboot.c` 63~68). g285A는 3바이트와 답 길이를 기록 |
| GET_TIMING_MODES 4 / GET_COLOR_MODES 5 | 모드 목록. 11-16·11-27 기록에서 HPD가 0일 때도 타이밍 수는 그대로(33·45)였으므로 목록이 끊김을 알려 준다는 근거 없음. 주기적으로 묻는 것은 넣지 않음 |
| 통로가 먼저 보내는 메시지 | 구조는 있음(`afk.c` 756~783 `afk_epic_dispatch_deferred`). 그러나 iBoot 서비스에는 받는 함수(`call`)가 없어(`dcp_iboot.c` 123~129) 받은 메시지는 디버그 빌드에서만 찍히고 버려짐(`afk.c` 532, 545·`dprintf`). DCP가 모니터를 켜고 끌 때 이런 메시지를 보내는지는 **기록된 적이 없음** → g285A가 `unsol=`로 셈 |

결론: 지금 아는 9개 호출로는 "값이 전혀 안 변하는" 경우를 알아챌 방법이 **없음**입니다. `pad`나 `unsol`이 모니터 전원을 껐다 켤 때 바뀌는 것이 기록되면 그때 그것을 쓰는 고침을 따로 만듭니다.

## 4. 빌드와 호스트 시험 [빌드만]

| 판 | 크기 (B) | sha256 | 경고 수 |
|---|---|---|---|
| g284A (바탕, `m1n1-gpu-hv2-s284/g284A-1`) | 2,342,912 | `0de2f18d947f9decf6aa4d007791598e8d0885902905eaa6b21d94acbe772d09` (기록과 같음) | 44 |
| **g285A** | 2,359,296 | `f0a5665613aca85366709945d2d4939dfd19443ff875c2b5848098d1e8998240` | 44 (바뀐 파일의 경고는 g284A와 같은 `dcp_iboot.c:40` 1개뿐) |

- 재현: `A_WORK=/Users/angigyeom/Desktop/DEV/NWOAS/m1n1-gpu-hv2-s284/g284A-1 bash build-g285a.sh <새 폴더>`(없으면 g284A부터 다시 빌드). 두 번(`m1n1-gpu-hv2-s285/g285A-1`, `g285A-2`) 빌드해 `.bin`이 같았습니다(`logs/build-g285A-1.txt`, `logs/build-g285A-2.txt`의 `g285A reproduced`). `.elf`는 디버그 정보에 작업 폴더 경로가 들어가 빌드마다 다릅니다(`out`의 것은 `g285A-1`의 것). `logs/build-g285A-pre-warncheck-superseded.txt`는 경고 검사를 고치기 전의 기록입니다(같은 sha256, 기존 경고 1개를 새 경고로 잘못 셈).
- 바이너리: `out/m1n1-g285A-agx-hv2-hpdwatch.bin`(+ `.elf`), 지문 `out/SHA256SUMS`. 평소 경로에는 넣지 않았습니다.
- 패치: `hv2-g284A-to-g285A.patch` sha256 `6d1dcbf365bc09c1bcfd848f951fb68dcb927c27e454acb4be654671a1a6eef0`(빌드 스크립트가 확인).

| 시험 | 결과 | 보는 것 |
|---|---|---|
| `hosttest/test_hpd_watch.c` (새) | 45/45 | ① 스위치 0 = g284A: g284A 1737~1761행·drain·다시 연결 결과를 옮긴 모델과, 한 단계 입력 163가지의 3단계 조합 전부(4,330,747가지)와 임의 40단계 400,000개에서 출력(끊김 줄·다시 연결·오류)과 상태가 모두 같음. 스위치마다 다른 결과가 나오는 조합이 있음(색 모드 수 21,756, drain 미룸 864) ② 그날 기록 꼴(`hpd 0, 45/0` → 다시 연결), 색 모드 수 0, 값이 안 변하는 답, 스위치별 경우, drain이 HPD 낮음을 읽는 경우, 오류 ③ 기록 판정: 첫 줄·변화·aux·300번마다 심박·줄 한도 |
| `hosttest/test_module_blob_s285.py` (새) | 17/17 | 기본값·빈 값·S284 설정들에서 S284 모듈과 설정 바이트·기록 같음. 켜면 바이트 44만 다르고 g284A 검사가 거절함. 잘못된 값 4가지 거절 |
| `display-s284/hosttest/test_display_modes.c` | 100/100 | g285A 트리로 다시(바뀐 것 없음) |
| `display-s284/hosttest/test_broker_modes.c` | 68/68 | 〃 |
| `display-s284/hosttest/test_scanout_diff.c` | 같음 | 같은 게스트 레지스터 순서에 g284A와 g285A의 브로커+서비스 기록 356줄이 바이트까지 같음 |
| `gpupool-s283/hosttest/test_pool_size.c` | 44/44 | g283A 풀 크기 그대로 |
| `hv-latch-g262U/hosttest/test_latch.c` | 18/18 | g262U 고침 그대로 |
| `tools-hv2/hosttest`(S251 밖) | 31 PASS·0 FAIL (g284A와 같음) | S251 부분은 g262U 때부터 끝없이 돌아 15초에서 자름 |
| 목적 파일 비교 | 6개 다름 | 바꾼 4개(`afk.o`, `dcp_iboot.o`, `display.o`, `nwoas_agx_broker.o`) + 판 이름 한 바이트('4'→'5')만 다른 `main.o`·`usb_dwc3.o`(`cmp -l`로 확인) |
| 실행기·래퍼 | `bash -n`만 | `make_s285.py`가 만든 `agxdcp-s285-guest-test.sh`(sha256 `4cddd04a…`), `run-s285.sh`(`fb53bcad…`). 실행하지 않았습니다 |

- 호스트 시험이 증명하는 범위: 판정·기록 함수가 g284A의 규칙과 같다는 것, 브로커·서비스가 바뀌지 않았다는 것, 모듈 바이트. **`display.c` 안에서 이 함수들을 부르는 자리(drain·틱·켜기 순서)와 `afk.c`의 셈은 코드 읽기로만 확인**했습니다(m1n1 헤더에 묶여 호스트에서 컴파일하지 않음).

## 5. 실기 절차서 (지휘 세션용 — 이 문서를 쓴 에이전트는 실행하지 않았습니다)

콘치님께 모니터를 껐다 켜 달라고 부탁하지 않습니다. 평소처럼 쓰다가 모니터 전원을 껐다 켜는 일이 생기면 그때 기록을 읽습니다.

1. **켜기 (스위치 모두 끔)**: `bash display-s285/run-s285.sh <지금 .out> <지금 .link>`
   - 모드 기능을 함께 쓰려면 지금처럼 `NWOAS_DISPLAY_MODES=1 NWOAS_DISPLAY_SIZE_CM=71x40`을 앞에 붙입니다(서로 상관없음).
   - 통과 줄:
     - `.vuart`: `NWOAS-AGX: G285A HPD watch record on (S285 lines), switches: colour-count 0, drain-defer 0`, `DCP scanout service armed: ABI v2 caps 0x37f`(모드를 켰으면 `0x77f`), 넘겨받은 뒤 `NWOAS-DCP-S285 watch hpd=1 modes=45/35 polls=1 … size=12 … fix=0 (first)`(45/35는 11-27 기록의 개수, 모니터가 같으면 같을 것 [가설]).
     - 래퍼: `watch armed=1`, 끝 줄 `S285 DONE … watch=1 … el2_exc=0`. DONE 뒤에도 래퍼가 끝나지 않는 것은 S284와 같으므로 결과 파일의 DONE 줄로 판정합니다.
     - Windows: 지금과 같은 화면.
   - 실패 줄: 실행기 출력(`$CUR`)의 `HV refused the AGX config`와 래퍼의 `ABORT: launcher exited before worker`(모듈·하이퍼바이저가 안 맞음. 설정 단계 줄 `config REFUSED …`는 남는 기록에 잡히지 않음 [사실: s284 README 5장 머리]), `watch armed=0`.
2. **평소처럼 씀.** 화면이 켜져 있으면 약 5분마다 `(heartbeat)` 한 줄이 쌓입니다. 이 줄의 `polls`가 늘고 `skipped_*`가 `polls`에 비해 작으면 감시가 제대로 묻고 있는 것입니다.
3. **모니터 전원을 껐다 켠 일이 생기면** (콘치님이 말씀하시거나 화면이 안 들어온다고 하실 때) 기록을 읽습니다:
   ```
   V=<그 실행의 .vuart>
   grep -a -n -E 'NWOAS-DCP-S25[14]|NWOAS-DCP-S285|HVLOG: S233 MC t=' "$V" | tail -80
   ```
   `S233 MC t=` 줄(10초마다)로 그 시각 근처를 찾습니다. 파일 수정 시각 = 마지막 `t=`로 놓고 거꾸로 세면 벽시계와 맞출 수 있습니다(1장 표처럼).

   | 그 시각 근처에 보이는 것 | 뜻 | 다음 |
   |---|---|---|
   | `watch hpd=0 …` 또는 `modes=45/0` 줄 → `S254 monitor disconnected` → `reconnected` → `reconnect modeset done` | 감시가 끊김을 봤고 다시 설정함 | 그래도 화면이 검었다면 문제는 감지가 아니라 다시 설정한 뒤(DCP·모니터 쪽)입니다 [가설로 따로 조사] |
   | 변화 줄이 없고, 심박의 `polls`가 1초에 하나꼴로 늘었고 `skipped_*`가 거의 그대로 | 감시는 물었고 DCP의 세 값이 바뀌지 않았거나 1초보다 짧게만 바뀜 | `(aux)` 줄이 있는지 봅니다. 없으면 3장 (다): 이 통로로는 알 수 없음 |
   | `(aux)` 줄에서 `pad=`나 `unsol=`이 그 시각에 바뀜 | 아직 쓰지 않던 정보원이 끊김을 알려 줌 | 그 값을 쓰는 고침을 새로 만듭니다 |
   | `watch hpd=1 modes=45/36`처럼 색 모드 수만 0이 아닌 다른 값으로 바뀜 | 스위치 (가)가 필요했던 경우 | 다음부터 `NWOAS_DISPLAY_WATCH_CCNT=1` |
   | `change (…) read by a drain was dropped` | 1장 ⑤ | 다음부터 `NWOAS_DISPLAY_WATCH_DEFER=1` |
   | `skipped_powered`가 그동안 크게 늘었음 | Windows가 화면을 꺼 둔 상태였음(감시는 원래 묻지 않음) | Windows가 켤 때의 `on-sequence HPD connected after …` 줄을 봅니다 |
   | `on-sequence HPD connected after N …` | Windows가 켤 때 모니터가 아직 연결 안 됨으로 답했음(그날 380 ms 켜기와 같은 꼴 [가설]) | 그 뒤 화면이 들어왔는지와 함께 기록 |
   | `watch GET_HPD submit failed` | 통로가 잡혀 있음(1장 ⑧). 감시뿐 아니라 켜기도 실패할 수 있음 | 따로 조사(독 묻음을 풀지 않는 문제) |
   | `GET_HPD failed` | 답 실패(1장 ⑨) | 따로 조사 |

4. **스위치를 켤 때**: `NWOAS_DISPLAY_WATCH_CCNT=1` 또는 `NWOAS_DISPLAY_WATCH_DEFER=1`을 붙여 1과 같이 켭니다. 통과 줄: `$LOG`의 `HVLOG: NWOAS-AGX S285 watch switches flags=0x… ccnt=… defer=… ret=1`, `.vuart`의 설치 줄 `G285A HPD watch record on (S285 lines), switches: colour-count 1 …`(설정 단계 줄 `config: G285A …`는 남는 기록에 안 잡힐 수 있음), 기록 줄의 `fix=0x1`/`0x2`/`0x3`(꺼져 있으면 `fix=0`).
5. **되돌리기**: g284A는 `bash display-s284/run-s284.sh <.out> <.link>`, 평소 g262U는 `bash bt-s268/run-s269.sh <.out> <.link>`. g285A는 기록 줄과 스위치 말고는 g284A와 같으므로 화면이 안 나오는 경우의 되돌리기도 S284와 같습니다(s284 README 5장 4).

## 6. 확인 못 한 것

- g285A는 한 번도 부팅하지 않았습니다. 기록 줄이 실제로 찍히는지, 그 양이 예상(시간당 약 12줄)과 맞는지는 실기 전입니다.
- 그날 20:27에 감시가 실제로 물었는지와 DCP가 무엇을 답했는지(g284A는 기록하지 않음). 0장 4의 ㄱ·ㄴ·ㄷ 중 무엇인지 모릅니다.
- 그날 두 번째 화면 켜기·끄기·켜기(1809~1834행)를 누가 냈는지.
- `build-g285a.sh`를 `A_WORK` 없이(g284A부터 다시) 돌린 적은 없습니다. 두 빌드 모두 `A_WORK=…/m1n1-gpu-hv2-s284/g284A-1`로 했습니다.
- 1812행 켜기가 380 ms 걸린 이유(HPD 재시도 가설). 그 켜기 뒤 화면이 정말 검었는지와 그 이유.
- 다시 연결 모드 설정(1841행)은 화면을 살렸는데 바로 앞의 Windows 켜기 모드 설정(1834행)은 왜 못 살렸는지. 같은 순서(`nwsvc_seq_start_on`)라 코드 차이는 없고, 차이는 시점(HPD가 한 번 낮아졌다 올라온 뒤인지)뿐입니다 [가설].
- GET_HPD 답의 3바이트와 "답이 아닌 메시지"가 무엇을 뜻하는지, 모니터 전원과 관계가 있는지.
- 스위치 (가)·(나')를 켠 동작은 호스트 시험의 판정 함수까지만 확인했습니다. `display.c`의 부르는 자리는 코드 읽기만 했습니다.
- `afk.c`의 셈은 이 통로(iBoot, 끝점 0x23)뿐 아니라 같은 함수를 쓰는 다른 끝점에도 붙지만, 하이퍼바이저가 넘겨받은 뒤 쓰는 것은 iBoot 통로뿐이고 셈은 기록에만 씁니다.

## 실기 결과 (2026-11-27 21:29~21:31, 지휘 세션, 콘치님 재석) [사실]

`NWOAS_DISPLAY_MODES=1 NWOAS_DISPLAY_SIZE_CM=71x40 bash display-s285/run-s285.sh <.out> <.link>` (드라이버 2795, 풀 기본 4096):
- `.vuart`: `G285A HPD watch record on (S285 lines), switches: colour-count 0, drain-defer 0`, `NWOAS-DCP-S285 watch hpd=1 modes=45/35 polls=1 skipped_powered=0 skipped_present=0 skipped_busy=0 pad=000000 size=12 drained=0 submit_fail=0 swallowed=0 deferred=0 unsol=0/00000000 fix=0 (first)`.
- 래퍼: `watch armed=1`, D28 뒤 EL2 예외 0, `S285 DONE`. 기록 `runs/wrap-2129*.txt`, 로그 `logs/agxmed1g-s249-20261127-212931.SHrMz5.vuart`.
- 지금부터 이 판으로 켜 둠. **주의: 드라이버 설치 체인(`apps-s282/run-27xx-install.sh`)은 끝에 평소 실행기(`bt-s268/run-s269.sh`, g262U)로 돌아가므로, 설치 뒤에는 `run-s285.sh`로 다시 올려야 기록이 이어짐.** 모니터 전원을 껐다 켠 일이 생기면 5장 3의 표대로 그 시각의 S285 줄을 읽을 것.
