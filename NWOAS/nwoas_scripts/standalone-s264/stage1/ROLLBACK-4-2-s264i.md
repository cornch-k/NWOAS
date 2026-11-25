# 4-2 배치(s264I) 뒤 되돌리는 길과 맥북 연결 사용 (2026-11-26, 초안) [설계, 실기 전]

> 표기: **[사실]** = 코드·기록으로 확인. **[가설]** = 확인하지 않은 추측.

## 0. 결론

배치(ESP `m1n1/boot.bin` = s264I + `nwoas_autostart=3`)는 되돌릴 수 있습니다. 다만 맥북을 연결해 쓰는 평소 래퍼(`run-s269.sh`)는 지금 그대로는 배치 뒤에 동작하지 않습니다 [사실: 아래 2장]. 그래서 배치 전에 "맥북이 s264I 프록시를 3초 안에 잡아 D4를 다시 올리는" 도우미를 만들고 리허설에서 확인해야 합니다.

## 1. 배치 뒤 켜지는 순서 [사실: 코드]

1. 전원 → iBoot → 1TR로 등록한 1단계(`stage1.bin`) → ESP `m1n1/boot.bin`을 읽어 넘김.
2. s264I가 3초 동안 맥북 프록시 손님을 기다립니다(`main.c:137-143`, 문구 `NWOAS-S264G: waiting 3 s for a MacBook proxy client`).
3. 3초 안에 맥북이 한 바이트라도 보내면 s264I 프록시에 머뭅니다(`Proxy: host seen`).
4. 아무도 없으면 ESP `m1n1/nowin`을 봅니다. 있으면 프록시에 계속 머물고, 없으면 `nwoas-s264.cfg`(없으면 기본값)와 `nwoas-payload.bin`으로 Windows를 켭니다(`nwoas_s264_auto.c:29`).

## 2. 지금 맥북 도구가 배치 뒤에 막히는 자리 [사실: 코드]

- `run-s269.sh idle -`은 `reboot.py`로 재부팅한 뒤 USB 장치 두 개가 다시 보일 때까지 기다리고(최대 180초), 그다음 4초 쉬고 실행기를 띄웁니다. 3초를 넘기므로 s264I가 먼저 Windows를 켭니다.
- 실행기의 첫 관문 `probe_fw135_s244.py`는 D4가 아니면 `3=not D4`로 멈춥니다. 3초 안에 붙더라도 s264I 프록시에서는 진행하지 않습니다.

## 3. 되돌리는 길

| 길 | 방법 | 필요한 것 | 확인 수준 |
|---|---|---|---|
| ① 맥북에서 D4 다시 올리기 | 재부팅 직후 3초 안에 s264I 프록시에 붙어 `chainload.py`로 D4(`m1n1-dcp-defer.bin`)를 올림 → 그다음 평소 래퍼 | 새 도우미(재부팅 → 장치 보이는 즉시 nop → D4 체인로드 → D4 확인) | 11-21 부정 리허설에서 1단계 프록시 → D4 되올림은 통과 [사실]. s264I 프록시에서는 안 해 봄 [가설] |
| ② ESP를 D4로 되돌리기 | Windows에서 `C:\NWOAS\drop\esp-4-2i\before\boot.bin`(복사 작업이 남긴 원래 D4)을 `S:\m1n1\boot.bin`으로 복사 + 지문 되읽기(md5 `7bec0225…`) | 작업 통로(맥북 연결 부팅)나 Windows 바탕화면에서 직접 실행할 `.cmd` | 만들 것 |
| ③ `m1n1/nowin` 두기 | ESP에 빈 파일 `m1n1/nowin` → 다음 부팅부터 Windows를 켜지 않고 프록시에서 맥북을 기다림 | Windows에서 쓰기(②와 같은 경로) | 판단 코드는 호스트 시험 27/27 [사실]. 실기는 안 해 봄 |
| ④ 1TR에서 D4로 | 복구 화면에서 1단계 등록을 D4로 되돌림(`go1.sh --d4`) | 콘치님 손 | 11-21 카드에 있음 |

- 맥북 없이 켠 부팅에는 작업 통로가 없습니다. ②·③을 맥북 없이 하려면 Windows 바탕화면에서 실행할 파일(`C:\NWOAS\s264\D4-back.cmd`, `nowin-on.cmd`)을 배치 전에 미리 넣어 두어야 합니다.

## 4. 배치 전에 할 일 (순서)

1. `esp42i/run-esp42i-rehearsal-copy.sh`: `m1n1/nwoas-s264i.bin`과 S280 `nwoas-payload.bin`을 ESP에 넣음(기존 S261 페이로드는 `before\`에). `boot.bin`은 건드리지 않음.
2. 4-2 리허설: `stage1/run-stage1-42i-rehearsal-slot.sh 42` (stage1-42i → ESP의 s264I → 3초 뒤 자동 시작). 콘치님 화면 확인. 2분 뒤 평소 부팅에서 T3로 `v4 START`·`v4 RUN` 줄 확인.
3. ①의 도우미를 만들어 리허설 상태에서 시험: `stage1-42i`로 s264I 프록시를 띄우고 3초 안에 붙어 D4 되올림 → 평소 래퍼.
4. ②·③용 `.cmd` 두 개를 Windows에 넣음(작업 통로).
5. 그 뒤에 배치: `esp42i/run-esp42i-boot-copy.sh` (`boot.bin` 교체, 원래 D4는 `C:\NWOAS\drop\esp-4-2i\before\boot.bin`).
