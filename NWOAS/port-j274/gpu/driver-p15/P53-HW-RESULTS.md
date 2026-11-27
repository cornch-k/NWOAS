# P53 실기 결과 (맥미니 M1) — 지휘 세션 기록

## 1차 (2026-11-27 08:30~08:45, R0는 2785 기록, B21은 판 2786)

결론: **판정표의 셋째 줄입니다 — 단계 1, `pool-last-refusal reason=6 request_bytes=0x20000000`, `segment_refusals` 0 → 2.** 거절 순간 `reserved_mib=3340`, `required_mib=3852`, `admit_mib=3840` → **모자란 양 12 MiB.** Blender가 쥔 GPU 할당은 `measure-memory-state` 8·9칸 `c81b9600 00000000` = 3,357,251,072바이트(약 3,202 MiB), 칸 0xfef(4,079)개. Windows 쪽은 여유가 있습니다(거절 순간 남은 물리 메모리 약 4.7 GiB, 남은 커밋 약 13 GiB). 끝났다는 기준 1·2는 아직 채우지 못했습니다(EEVEE 그림자 없음, 거절 줄 그대로).

지휘 세션의 판단: 근본 해결은 GPU 풀(구역 4096 MiB)을 키우는 것으로 보고, 하이퍼바이저 쪽은 지휘 세션이 맡습니다. **다음 차례에 드라이버 쪽에서 필요한 것:**
1. Blender가 쥔 3,202 MiB의 내역을 가르기: 추적의 `measure-memory-storage` 첫 줄은 `00000e7a`(3,706)개 / `43d60000`(약 1,086 MiB)와 `00000174`(372)개 / `84449600`(약 2,116 MiB) 두 묶음입니다. 이 가운데 드라이버가 만든 낭비(64 KiB 올림, 밉·표본 과할당, BO 캐시, 지운 뒤 늦게 돌려주기, ICD가 붙인 그림자 사본 등)가 얼마인지 코드와 추가 영수증으로 확정하고, 확실한 낭비는 줄입니다.
2. **풀 구역을 4096 MiB보다 크게(예: 6144, 8192 MiB) 쓰려면 KMD·UMD·ICD에서 무엇이 바뀌어야 하는지**를 코드로 조사해 적습니다: 구역 크기가 박힌 곳, 승인 한도 계산(`render_pool_demand.h`), GPU 주소(UAT) 범위, 하이퍼바이저가 내줘야 하는 창(`NWOAS_AGX_POOL_IPA=0xd00000000`, 지금 4 GiB)과 그 크기를 KMD가 어떻게 아는지(ACPI·레지스트리·하이퍼콜), `DESIGN-P46-pool-split.md`(풀을 구역 둘로 나누는 설계)와의 관계. KMD 쪽 변경은 창 크기를 읽어 따르는 방식으로 넣되, 창이 4 GiB인 지금 기기에서는 동작이 2786과 같아야 합니다(하이퍼바이저가 큰 창을 내주면 그때 커짐).
3. 승인 여유분 256 MiB(`Wom1PoolAdmitMarginMiB`)가 왜 256인지(P38의 근거)와, 더 작은 값이 안전한 조건이 있는지 코드로 확인해 적습니다. 지휘 세션은 실험으로 여유분을 낮춰 EEVEE 그림자가 나오는지만 따로 확인합니다(결과는 아래 2차에 추가).

### R0: 2785 B19 추적의 `measure-memory-*`·`reject-` 줄 전부 (원문)

```
measure-memory-refusal hr=0x8007000e qpc=6983986026 00000003 00000001 00000000 00001ce1 00000000 00000001 00000001 0000000f 20000000 00000000 00000001 00000000 00000fef 00000001 00000000 00000000
measure-memory-storage hr=0x8007000e qpc=6983986872 00000003 00000001 00000000 00001ce1 00000000 00000001 00000001 00000fee c81a9600 00000000 00000e7a 43d60000 00000000 00000174 84449600 00000000
measure-memory-storage hr=0x8007000e qpc=6983987134 00000003 00000001 00000000 00001ce1 00000000 00000001 00000002 00000000 00000000 00000000 00000000 00000000 00000000 00000000 00000000 00000000
measure-memory-storage hr=0x8007000e qpc=6983987340 00000003 00000001 00000000 00001ce1 00000000 00000001 00000003 00000000 00000000 00000000 00000000 00000000 00000000 00000000 00000000 00000000
measure-memory-system hr=0x8007000e qpc=6983987535 00000003 00000001 00000000 00001ce1 00000000 00000001 00000001 00000000 f83e8000 00000000 41e9f000 00000003 52369000 00000000 79e9f000 00000003
measure-memory-process hr=0x8007000e qpc=6983987751 00000003 00000001 00000000 00001ce1 00000000 00000001 00000001 00000000 8b207000 00000001 97f54000 00000000 9c3a8000 00000000 8ca93000 00000001
measure-memory-state hr=0x8007000e qpc=6983987954 00000003 00000001 00000000 00001ce1 00000000 00000001 00000000 00000fee c81a9600 00000000 00000048 00000000 00000000 00000000 00000000 00000000
measure-memory-residency hr=0x8007000e qpc=6983988152 00000003 00000001 00000000 00001ce1 00000000 00000001 00000001 00000fee c81a9600 00000000 0000002f 02fd0000 00000000 00000000 00000000 00000000
measure-memory-residency hr=0x8007000e qpc=6983988348 00000003 00000001 00000000 00001ce1 00000000 00000001 00000002 00000000 00000000 00000000 00000000 00000000 00000000 00000fbf c51d9600 00000000
reject-screen-create hr=0x80004005 qpc=6983988870 00000fee 00000001 20000000 00000000 8007000e 00000000 0000000f
measure-memory-refusal hr=0x8007000e qpc=6985026212 00000003 00000001 00000000 00001ce2 00000000 00000002 00000001 0000000f 20000000 00000000 00000001 00000000 00000fc5 00000001 00000000 00000000
measure-memory-storage hr=0x8007000e qpc=6985027530 00000003 00000001 00000000 00001ce2 00000000 00000002 00000001 00000fc4 c4bd9600 00000000 00000e5c 43260000 00000000 00000168 81979600 00000000
measure-memory-storage hr=0x8007000e qpc=6985027765 00000003 00000001 00000000 00001ce2 00000000 00000002 00000002 00000000 00000000 00000000 00000000 00000000 00000000 00000000 00000000 00000000
measure-memory-storage hr=0x8007000e qpc=6985027968 00000003 00000001 00000000 00001ce2 00000000 00000002 00000003 00000000 00000000 00000000 00000000 00000000 00000000 00000000 00000000 00000000
measure-memory-system hr=0x8007000e qpc=6985028408 00000003 00000001 00000000 00001ce2 00000000 00000002 00000001 00000000 f8c89000 00000000 41e9f000 00000003 52369000 00000000 79e9f000 00000003
measure-memory-process hr=0x8007000e qpc=6985028750 00000003 00000001 00000000 00001ce2 00000000 00000002 00000001 00000000 8b207000 00000001 90cb3000 00000000 9c3a8000 00000000 8ca93000 00000001
measure-memory-state hr=0x8007000e qpc=6985028951 00000003 00000001 00000000 00001ce2 00000000 00000002 00000000 00000fc4 c4bd9600 00000000 00000048 00000000 00000000 00000000 00000000 00000000
measure-memory-residency hr=0x8007000e qpc=6985029147 00000003 00000001 00000000 00001ce2 00000000 00000002 00000001 00000fc4 c4bd9600 00000000 0000002f 02fd0000 00000000 00000000 00000000 00000000
measure-memory-residency hr=0x8007000e qpc=6985029343 00000003 00000001 00000000 00001ce2 00000000 00000002 00000002 00000000 00000000 00000000 00000000 00000000 00000000 00000f95 c1c09600 00000000
reject-screen-create hr=0x80004005 qpc=6985031270 00000fc4 00000001 20000000 00000000 8007000e 00000000 0000000f
reject-batch hr=0x80004005 qpc=6985031717 00000005 00000005 00020000 00001001
reject-wgl-resource hr=0x8007000e qpc=6985031962 00000d07 00000400 00010400 00000080 0000800a 00000004 00000002 00000fc4 00000000
```

### B21(=작업 B22): 2786, 장치 시작 직후 첫 GPU 시험 — 영수증 전·Blender 4.5.9 무거운 장면·영수증 후 (원문)

```
APPS B22 (2786) pool receipt before, Blender 4.5.9 heavy scene, pool receipt after (first GPU test of this boot)
---- RECEIPT BEFORE
NWGL poolreceipt memory when=now os=1 avail_phys_mib=10296 total_phys_mib=13342 avail_commit_mib=11368 total_commit_mib=14238 load=22 process=1 private_mib=1 dxgi=1 vendor=0x4c505041 local_budget_mib=4290 local_usage_mib=0 nonlocal_budget_mib=2317 nonlocal_usage_mib=0
NWGL poolreceipt pool when=now read=1 version=16 segment_mib=4096 admit_mib=3840 base_segment_mib=4096 ram_mib=13342 reserved_mib=119 peak_reserved_mib=119 promised_mib=119 held_mib=120 committed_mib=118 reserved_allocations=764 reserve_failures=0 floor_refusals=0 segment_refusals=0 headroom_refusals=0 refusals_low_nosignal_backing_arith=0,0,0,0 new_slab_failures=0 pressure_waits=0 pressure_failed=0 native_staging_mib=0
NWGL poolreceipt pool-last-refusal when=now reason=0 request_bytes=0x0 reserved_mib=0 held_mib=0 committed_mib=0 high=0 low=0 required_mib=0 reserve_cap_mib=0 private_mib=0 time_ms=0
---- RECEIPT AFTER
NWGL poolreceipt memory when=now os=1 avail_phys_mib=7609 total_phys_mib=13342 avail_commit_mib=8656 total_commit_mib=14238 load=42 process=1 private_mib=1 dxgi=1 vendor=0x4c505041 local_budget_mib=4290 local_usage_mib=0 nonlocal_budget_mib=2317 nonlocal_usage_mib=0
NWGL poolreceipt pool when=now read=1 version=16 segment_mib=4096 admit_mib=3840 base_segment_mib=4096 ram_mib=13342 reserved_mib=162 peak_reserved_mib=3803 promised_mib=329 held_mib=2804 committed_mib=2513 reserved_allocations=912 reserve_failures=0 floor_refusals=0 segment_refusals=2 headroom_refusals=0 refusals_low_nosignal_backing_arith=0,0,0,0 new_slab_failures=0 pressure_waits=0 pressure_failed=0 native_staging_mib=0
NWGL poolreceipt pool-last-refusal when=now reason=6 request_bytes=0x20000000 reserved_mib=3340 held_mib=3720 committed_mib=3463 high=2 low=2 required_mib=3852 reserve_cap_mib=4096 private_mib=256 time_ms=204648
---- BLENDER
NWBL backend Apple M1 (G13G) | 4.6 (Core Profile) Mesa 26.3.0-devel
NWBL scene objects=39 evaluated_faces=1366273
NWBL mode SOLID
NWBL viewport fps mode=SOLID frames=464 seconds=20.0 fps=23.2
NWBL shot solid ok
NWBL mode MATERIAL
NWBL viewport fps mode=MATERIAL frames=275 seconds=30.0 fps=9.2
NWBL shot material ok
NWBL mode RENDERED
NWBL viewport fps mode=RENDERED frames=283 seconds=30.0 fps=9.4
NWBL shot rendered ok
NWBL mode SOLID
NWBL render BLENDER_EEVEE_NEXT ok seconds=10.5 file=701888
NWBL render CYCLES ok seconds=25.6 file=733594
NWBL done
---- TRACE
measure-memory-refusal hr=0x8007000e qpc=4914522739 00000003 00000001 00000000 00001cfd 00000000 00000001 00000001 0000000f 20000000 00000000 00000001 00000000 00000ff0 00000001 00000000 00000000
measure-memory-storage hr=0x8007000e qpc=4914522953 00000003 00000001 00000000 00001cfd 00000000 00000001 00000001 00000fef c81b9600 00000000 00000e7c 43db0000 00000000 00000173 84409600 00000000
measure-memory-storage hr=0x8007000e qpc=4914523036 00000003 00000001 00000000 00001cfd 00000000 00000001 00000002 00000000 00000000 00000000 00000000 00000000 00000000 00000000 00000000 00000000
measure-memory-storage hr=0x8007000e qpc=4914523109 00000003 00000001 00000000 00001cfd 00000000 00000001 00000003 00000000 00000000 00000000 00000000 00000000 00000000 00000000 00000000 00000000
measure-memory-system hr=0x8007000e qpc=4914523182 00000003 00000001 00000000 00001cfd 00000000 00000001 00000001 00000000 2e99c000 00000001 41e9f000 00000003 50334000 00000000 79e9f000 00000003
measure-memory-process hr=0x8007000e qpc=4914523258 00000003 00000001 00000000 00001cfd 00000000 00000001 00000001 00000000 8bfa4000 00000001 5bcb0000 00000000 964c9000 00000000 8bfa4000 00000001
measure-memory-state hr=0x8007000e qpc=4914523333 00000003 00000001 00000000 00001cfd 00000000 00000001 00000000 00000fef c81b9600 00000000 00000048 00000000 00000000 00000000 00000000 00000000
measure-memory-residency hr=0x8007000e qpc=4914523427 00000003 00000001 00000000 00001cfd 00000000 00000001 00000001 00000fef c81b9600 00000000 0000002f 02fd0000 00000000 00000000 00000000 00000000
measure-memory-residency hr=0x8007000e qpc=4914523503 00000003 00000001 00000000 00001cfd 00000000 00000001 00000002 00000000 00000000 00000000 00000000 00000000 00000000 00000fc0 c51e9600 00000000
reject-screen-create hr=0x80004005 qpc=4914523658 00000fef 00000001 20000000 00000000 8007000e 00000000 0000000f
measure-memory-refusal hr=0x8007000e qpc=4915566453 00000003 00000001 00000000 00001cfe 00000000 00000002 00000001 0000000f 20000000 00000000 00000001 00000000 00000fc6 00000001 00000000 00000000
measure-memory-storage hr=0x8007000e qpc=4915567116 00000003 00000001 00000000 00001cfe 00000000 00000002 00000001 00000fc5 c4be9600 00000000 00000e5e 432b0000 00000000 00000167 81939600 00000000
measure-memory-storage hr=0x8007000e qpc=4915567244 00000003 00000001 00000000 00001cfe 00000000 00000002 00000002 00000000 00000000 00000000 00000000 00000000 00000000 00000000 00000000 00000000
measure-memory-storage hr=0x8007000e qpc=4915567320 00000003 00000001 00000000 00001cfe 00000000 00000002 00000003 00000000 00000000 00000000 00000000 00000000 00000000 00000000 00000000 00000000
measure-memory-system hr=0x8007000e qpc=4915567392 00000003 00000001 00000000 00001cfe 00000000 00000002 00000001 00000000 2e99c000 00000001 41e9f000 00000003 50329000 00000000 79e9f000 00000003
measure-memory-process hr=0x8007000e qpc=4915567467 00000003 00000001 00000000 00001cfe 00000000 00000002 00000001 00000000 8bfa4000 00000001 5bcb0000 00000000 964c9000 00000000 8bfa4000 00000001
measure-memory-state hr=0x8007000e qpc=4915567547 00000003 00000001 00000000 00001cfe 00000000 00000002 00000000 00000fc5 c4be9600 00000000 00000048 00000000 00000000 00000000 00000000 00000000
measure-memory-residency hr=0x8007000e qpc=4915567625 00000003 00000001 00000000 00001cfe 00000000 00000002 00000001 00000fc5 c4be9600 00000000 0000002f 02fd0000 00000000 00000000 00000000 00000000
measure-memory-residency hr=0x8007000e qpc=4915567699 00000003 00000001 00000000 00001cfe 00000000 00000002 00000002 00000000 00000000 00000000 00000000 00000000 00000000 00000f96 c1c19600 00000000
reject-screen-create hr=0x80004005 qpc=4915567859 00000fc5 00000001 20000000 00000000 8007000e 00000000 0000000f
reject-batch hr=0x80004005 qpc=4915567942 00000005 00000005 00020000 00001001
reject-wgl-resource hr=0x8007000e qpc=4915568032 00000d07 00000400 00010400 00000080 0000800a 00000004 00000002 00000fc5 00000000
APPS B22 DONE
```

## 2차 (2026-11-27 08:40~08:55, 판 2786) — 정정: EEVEE 그림자는 원래 나오고 있었음

결론: **과제 문서의 "EEVEE 렌더에 태양 그림자와 직사광이 없다"는 지휘 세션의 잘못된 판단이었습니다.** 비교에 쓴 무거운 장면의 하늘(Sky 텍스처)에는 그 자체의 태양(낮은 고도)이 있어 Cycles에서는 긴 그림자를 만들지만, EEVEE는 기본 설정에서 하늘 태양의 그림자를 만들지 않습니다. 드라이버 결함이 아니었습니다. 근거:

1. 여유분 실험(`Wom1PoolAdmitMarginMiB=64`, admit 4032 MiB, 실험 뒤 값 삭제·다시 시작으로 원복): 같은 무거운 장면에서 `segment_refusals=0`, 거절 줄 0, `peak_reserved_mib=3850` — 512 MiB 할당이 들어갔는데도 EEVEE 그림은 그대로였습니다.
2. 작은 장면(바닥 + 정육면체 + 구, 광원 하나씩: 태양·점·스폿·면): EEVEE 그림자가 네 경우 모두 Cycles CPU 그림과 일치(`apps-s282/runs/B23-shadow-montage.jpg`), 거절 줄 0.
3. 무거운 장면에서 하늘을 단색으로 바꾸고 태양 등을 낮은 각도(72°)로: EEVEE에 긴 태양 그림자가 Cycles와 같은 방향·모양으로 나옴(`B25-nosky-eevee.jpg` 대 `B25-nosky-cycles.jpg`), 거절 줄 0. 남은 차이(유리 굴절, 발광 번짐, 금속 반사)는 두 렌더 방식의 차이입니다.

**따라서 끝났다는 기준 2("EEVEE 그림에 태양 그림자")는 이미 충족된 것으로 봅니다.** 남은 실제 문제는 기준 1입니다: 뷰포트 3방식을 거친 뒤 렌더하는 원래의 무거운 장면 시험(B19/B22)에서는 풀 승인 한도(3840 MiB)에 걸려 512 MiB 그림자 아틀라스 할당이 거절됩니다(1차 결과). 풀이 실무 장면 하나로 거의 차는 것은 실제 한계이므로 1차의 세 가지 지시(낭비 내역, 풀 구역을 4096 MiB보다 크게 쓰기 위한 KMD 쪽 준비, 여유분 근거)는 그대로 유효합니다. 할당이 거절됐을 때 EEVEE 그림에서 무엇이 빠지는지는 아직 가려지지 않았습니다(B19의 그림에는 태양 등의 짧은 그림자가 흐리게 보임).

## 3차 (2026-11-27 09:19~09:40, 판 2787)

결론: **원래의 무거운 장면(뷰포트 3방식 뒤 렌더)에서 512 MiB 그림자 아틀라스가 최종 할당됩니다.** 첫 시도는 여전히 승인 한도에 걸리지만(`segment_refusals` 0 → 1, `reject-screen-create` 1줄, `required_mib=3855 > 3840`), 동기 파괴 + 다시 시도 뒤 성공해 `reject-wgl-resource`·`reject-batch`는 0줄입니다. EEVEE 결과 파일은 할당이 들어갔던 2차 실험의 것과 같은 크기(697,285바이트)입니다. `nwgl_probe --isolate` 15/15 PASS(`poolramp` 포함), Blender 4.5.9 기본 시험 정상(거절 0줄), D3D 기본 시험 arm64·x64 45/45.

지휘 세션의 판정: 끝났다는 기준 1의 문구("`reject-screen-create`·`reject-wgl-resource` 0줄")에서 `reject-screen-create` 1줄은 첫 시도의 기록으로 남지만, 기준의 뜻(그 할당이 실패하지 않을 것)은 충족됐다고 봅니다. 기준 2는 2차에서 충족, 기준 3 충족. 풀 구역 자체를 4 GiB보다 키우는 일(하이퍼바이저 창, Windows 그래픽 메모리 정책)은 지휘 세션의 다음 일로 넘깁니다(차례 2의 조사 결과를 씁니다). B27(고침 끔으로 BO 내역 받기)은 돌리지 않았습니다.

### B26: 2787, 장치 시작 직후 — 영수증 전·Blender 4.5.9 무거운 장면·영수증 후 (원문 발췌)

```
NWGL poolreceipt pool when=now read=1 version=16 segment_mib=4096 admit_mib=3840 base_segment_mib=4096 ram_mib=13342 reserved_mib=131 peak_reserved_mib=131 promised_mib=131 held_mib=132 committed_mib=131 reserved_allocations=823 reserve_failures=0 floor_refusals=0 segment_refusals=0 headroom_refusals=0 refusals_low_nosignal_backing_arith=0,0,0,0 new_slab_failures=0 pressure_waits=0 pressure_failed=0 native_staging_mib=0
NWGL poolreceipt pool-bounds when=now segment_mib=4096 broker_mib=4608 broker_bound_mib=4352 graphics_share_mib=6671 share_bound_mib=6415 base_segment_mib=4096 pool_percent=75 policy_percent=50 policy_max_percent=80 policy_cpu_only_mib=16384 policy_flags=0x0
NWGL poolreceipt pool-last-refusal when=now reason=0 request_bytes=0x0 reserved_mib=0 held_mib=0 committed_mib=0 high=0 low=0 required_mib=0 reserve_cap_mib=0 private_mib=0 time_ms=0
NWGL poolreceipt pool when=now read=1 version=16 segment_mib=4096 admit_mib=3840 base_segment_mib=4096 ram_mib=13342 reserved_mib=161 peak_reserved_mib=3802 promised_mib=417 held_mib=2912 committed_mib=2529 reserved_allocations=889 reserve_failures=0 floor_refusals=0 segment_refusals=1 headroom_refusals=0 refusals_low_nosignal_backing_arith=0,0,0,0 new_slab_failures=0 pressure_waits=0 pressure_failed=0 native_staging_mib=0
NWGL poolreceipt pool-bounds when=now segment_mib=4096 broker_mib=4608 broker_bound_mib=4352 graphics_share_mib=6671 share_bound_mib=6415 base_segment_mib=4096 pool_percent=75 policy_percent=50 policy_max_percent=80 policy_cpu_only_mib=16384 policy_flags=0x0
NWGL poolreceipt pool-last-refusal when=now reason=6 request_bytes=0x20000000 reserved_mib=3343 held_mib=3728 committed_mib=3471 high=2 low=2 required_mib=3855 reserve_cap_mib=4096 private_mib=256 time_ms=204218
NWBL viewport fps mode=SOLID frames=465 seconds=20.0 fps=23.2
NWBL viewport fps mode=MATERIAL frames=280 seconds=30.0 fps=9.3
NWBL viewport fps mode=RENDERED frames=284 seconds=30.0 fps=9.5
NWBL render BLENDER_EEVEE_NEXT ok seconds=10.7 file=697285
NWBL render CYCLES ok seconds=25.6 file=733483
measure-memory-refusal hr=0x8007000e qpc=4905221785 00000003 00000001 00000000 00001cfe 00000000 00000001 00000001 0000000f 20000000 00000000 00000001 00000000 00000fef 00000001 00000000 00000000
measure-memory-state hr=0x8007000e qpc=4905222867 00000003 00000001 00000000 00001cfe 00000000 00000001 00000000 00000fee c81a9600 00000000 0000002e 00000000 00000000 00000000 00000000 00000000
reject-screen-create hr=0x80004005 qpc=4905223192 00000fee 00000001 20000000 00000000 8007000e 00000000 0000000f
```

### P1: nwgl_probe --isolate (2787) 요약과 poolramp 판정 줄

```
NWGL poolramp step=10 held_mib=2560 objects=10360 step_ms=1063 atlas128=1/0x0 atlas64=-1/0x0 atlas32=-1/0x0
NWGL poolramp step=11 held_mib=2816 objects=11396 step_ms=953 atlas128=1/0x0 atlas64=-1/0x0 atlas32=-1/0x0
NWGL poolramp step=12 held_mib=3072 objects=12432 step_ms=954 atlas128=1/0x0 atlas64=-1/0x0 atlas32=-1/0x0
NWGL poolramp step=13 held_mib=3328 objects=13468 step_ms=1188 atlas128=0/0x505 atlas64=1/0x0 atlas32=0/0x505
NWGL poolramp step=14 held_mib=3584 objects=14504 step_ms=1047 atlas128=0/0x505 atlas64=0/0x505 atlas32=0/0x505
NWGL poolramp step=15 held_mib=3648 objects=14508 held_refused=texture error=0x505 step_ms=1109
NWGL poolramp ramp peak_held_mib=3648 first_atlas_failure_held_mib=3328 judged_2g=1
NWGL poolramp churn held_mib=2624 freed_mib=1024 now=1 finish=-1 after_100ms=-1 after_1s=-1 last_error=0x0
NWGL poolramp judged_2g=1 after_release=1 draw=1 gl_errors=0 result=PASS
NWGL summary isolate=1 info=PASS buffers=PASS cubemap=PASS readback=PASS layered=PASS recover=PASS blenderinit=PASS shared=PASS xfb=PASS msaa=PASS compute=PASS shadowatlas=PASS layercopy=PASS drawbuf0none=PASS poolramp=PASS passed=15 failed=0
reject-private-escape hr=0xd000009a 00000001 d000009a 00004000 00004000 00002020 00000001 00000001
reject-batch hr=0x80004005 00000003 0000041e 00000000 00000101
reject-screen-create hr=0x80004005 000034b8 00000001 20400000 00000000 8007000e 00000000 0000000f
reject-screen-create hr=0x80004005 000034b1 00000001 20400000 00000000 8007000e 00000000 0000000f
reject-screen-create hr=0x80004005 000034b1 00000001 20400000 00000000 8007000e 00000000 0000000f
reject-screen-create hr=0x80004005 000034b1 00000001 20400000 00000000 8007000e 00000000 0000000f
reject-screen-create hr=0x80004005 000034b1 00000001 20400000 00000000 8007000e 00000000 0000000f
reject-screen-create hr=0x80004005 000034b1 00000001 20400000 00000000 8007000e 00000000 0000000f
reject-screen-create hr=0x80004005 000034b1 00000001 20400000 00000000 8007000e 00000000 0000000f
reject-screen-create hr=0x80004005 000034b1 00000001 20400000 00000000 8007000e 00000000 0000000f
reject-screen-create hr=0x80004005 000034b1 00000001 20400000 00000000 8007000e 00000000 0000000f
reject-wgl-alloc-retry hr=0x8007000e 00000008 000003e8 00000001 00000204 00000007 00000001
reject-batch hr=0x80004005 00000005 00000005 00020400 00001001
reject-wgl-resource hr=0x8007000e 00000d07 00000400 00010400 00000080 0000000a 00000004 00000002 000034b1 00000000
reject-screen-create hr=0x80004005 000034b8 00000001 08100000 00000000 8007000e 00000000 0000000f
reject-screen-create hr=0x80004005 000034b2 00000001 08100000 00000000 8007000e 00000000 0000000f
reject-screen-create hr=0x80004005 000034b2 00000001 08100000 00000000 8007000e 00000000 0000000f
reject-screen-create hr=0x80004005 000034b2 00000001 08100000 00000000 8007000e 00000000 0000000f
reject-screen-create hr=0x80004005 000034b2 00000001 08100000 00000000 8007000e 00000000 0000000f
reject-screen-create hr=0x80004005 000034b2 00000001 08100000 00000000 8007000e 00000000 0000000f
reject-screen-create hr=0x80004005 000034b2 00000001 08100000 00000000 8007000e 00000000 0000000f
reject-screen-create hr=0x80004005 000034b2 00000001 08100000 00000000 8007000e 00000000 0000000f
reject-screen-create hr=0x80004005 000034b2 00000001 08100000 00000000 8007000e 00000000 0000000f
reject-wgl-alloc-retry hr=0x8007000e 00000008 000003e8 00000001 00000081 00000006 00000001
reject-batch hr=0x80004005 00000005 00000005 00008100 00001001
reject-wgl-resource hr=0x8007000e 00000d07 00000400 00010400 00000020 0000000a 00000004 00000002 000034b2 00000000
reject-screen-create hr=0x80004005 000038c1 00000001 20400000 00000000 8007000e 00000000 0000000f
reject-screen-create hr=0x80004005 000038bd 00000001 20400000 00000000 8007000e 00000000 0000000f
reject-screen-create hr=0x80004005 000038bd 00000001 20400000 00000000 8007000e 00000000 0000000f
reject-screen-create hr=0x80004005 000038bd 00000001 20400000 00000000 8007000e 00000000 0000000f
reject-screen-create hr=0x80004005 000038bd 00000001 20400000 00000000 8007000e 00000000 0000000f
reject-screen-create hr=0x80004005 000038bd 00000001 20400000 00000000 8007000e 00000000 0000000f
reject-screen-create hr=0x80004005 000038bd 00000001 20400000 00000000 8007000e 00000000 0000000f
reject-screen-create hr=0x80004005 000038bd 00000001 20400000 00000000 8007000e 00000000 0000000f
reject-screen-create hr=0x80004005 000038bd 00000001 20400000 00000000 8007000e 00000000 0000000f
reject-wgl-alloc-retry hr=0x8007000e 00000008 000003e8 00000001 00000204 00000004 00000001
reject-batch hr=0x80004005 00000005 00000005 00020400 00001001
reject-wgl-resource hr=0x8007000e 00000d07 00000400 00010400 00000080 0000000a 00000004 00000002 000038bd 00000000
reject-screen-create hr=0x80004005 000038bd 00000001 10200000 00000000 8007000e 00000000 0000000f
reject-screen-create hr=0x80004005 000038bd 00000001 10200000 00000000 8007000e 00000000 0000000f
reject-screen-create hr=0x80004005 000038bd 00000001 10200000 00000000 8007000e 00000000 0000000f
reject-screen-create hr=0x80004005 000038bd 00000001 10200000 00000000 8007000e 00000000 0000000f
reject-screen-create hr=0x80004005 000038bd 00000001 10200000 00000000 8007000e 00000000 0000000f
reject-screen-create hr=0x80004005 000038bd 00000001 10200000 00000000 8007000e 00000000 0000000f
reject-screen-create hr=0x80004005 000038bd 00000001 10200000 00000000 8007000e 00000000 0000000f
reject-screen-create hr=0x80004005 000038bd 00000001 10200000 00000000 8007000e 00000000 0000000f
reject-wgl-alloc-retry hr=0x8007000e 00000008 000003e8 00000001 00000102 00000000 00000001
reject-batch hr=0x80004005 00000005 00000005 00010200 00001001
reject-wgl-resource hr=0x8007000e 00000d07 00000400 00010400 00000040 0000000a 00000004 00000002 000038bd 00000000
reject-screen-create hr=0x80004005 000038bd 00000001 08100000 00000000 8007000e 00000000 0000000f
reject-screen-create hr=0x80004005 000038bd 00000001 08100000 00000000 8007000e 00000000 0000000f
reject-screen-create hr=0x80004005 000038bd 00000001 08100000 00000000 8007000e 00000000 0000000f
reject-screen-create hr=0x80004005 000038bd 00000001 08100000 00000000 8007000e 00000000 0000000f
reject-screen-create hr=0x80004005 000038bd 00000001 08100000 00000000 8007000e 00000000 0000000f
reject-screen-create hr=0x80004005 000038bd 00000001 08100000 00000000 8007000e 00000000 0000000f
reject-screen-create hr=0x80004005 000038bd 00000001 08100000 00000000 8007000e 00000000 0000000f
reject-screen-create hr=0x80004005 000038bd 00000001 08100000 00000000 8007000e 00000000 0000000f
reject-wgl-alloc-retry hr=0x8007000e 00000008 000003e8 00000001 00000081 00000000 00000001
reject-batch hr=0x80004005 00000005 00000005 00008100 00001001
reject-wgl-resource hr=0x8007000e 00000d07 00000400 00010400 00000020 0000000a 00000004 00000002 000038bd 00000000
reject-screen-create hr=0x80004005 000038c5 00000001 01020000 00000000 8007000e 00000000 0000000f
reject-screen-create hr=0x80004005 000038c1 00000001 01020000 00000000 8007000e 00000000 0000000f
reject-screen-create hr=0x80004005 000038c1 00000001 01020000 00000000 8007000e 00000000 0000000f
reject-screen-create hr=0x80004005 000038c1 00000001 01020000 00000000 8007000e 00000000 0000000f
reject-screen-create hr=0x80004005 000038c1 00000001 01020000 00000000 8007000e 00000000 0000000f
reject-screen-create hr=0x80004005 000038c1 00000001 01020000 00000000 8007000e 00000000 0000000f
reject-screen-create hr=0x80004005 000038c1 00000001 01020000 00000000 8007000e 00000000 0000000f
reject-screen-create hr=0x80004005 000038c1 00000001 01020000 00000000 8007000e 00000000 0000000f
reject-screen-create hr=0x80004005 000038c1 00000001 01020000 00000000 8007000e 00000000 0000000f
reject-wgl-alloc-retry hr=0x8007000e 00000008 000003e8 00000001 00000010 00000004 00000001
reject-batch hr=0x80004005 00000005 00000005 00001020 00001001
reject-wgl-resource hr=0x8007000e 00005402 00000800 00010800 00000001 0000000a 00000004 00000002 000038c1 00000000
```

### Blender 5.0.1 기본 시험 (2787, 09:4x) — 원문

```
Q job 9 done -> /Users/angigyeom/Desktop/DEV/NWOAS/nwoas_scripts/apps-s282/runs/B27-blender5-modes-2787-20261127-092756.txt
APPS B21 BLENDER 5.0.1 MODES (2787): viewport solid/wire/material/rendered screenshots, Workbench/EEVEE/Cycles-CPU renders; refusal trace
O NWBL backend OPENGL | Apple M1 (G13G) | 4.6 (Core Profile) Mesa 26.3.0-devel
O NWBL mode SOLID
O NWBL shot solid ok
O NWBL mode WIREFRAME
O NWBL shot wire ok
O NWBL mode MATERIAL
O NWBL shot material ok
O NWBL mode RENDERED
O NWBL shot rendered ok
O NWBL mode SOLID
O NWBL render BLENDER_WORKBENCH ok seconds=0.4 file=342579
O NWBL render BLENDER_EEVEE_NEXT ok seconds=4.5 file=290653
O NWBL render CYCLES ok seconds=3.1 file=409738
O NWBL done
OLINES 14
REJECTLINES 0
APPS B21 DONE
```

위 실행으로 끝났다는 기준 3의 Blender 5.0.1 항목을 채웁니다(뷰포트 4방식 캡처, Workbench·EEVEE·Cycles CPU 렌더 모두 ok, `REJECTLINES` 줄 참조).
