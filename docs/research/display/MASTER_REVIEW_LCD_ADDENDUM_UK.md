# Доповнення до CANBUS MASTER REPORT — ревізія LCD/INFO
Статус: часткова ревізія, не завершення всіх репозиторіїв. Джерела нижче прочитані повністю у двох останніх пакетах.

## Штатна поведінка
- [N12_CAN_LCD_TEMPLATES](N12_CAN_LCD_TEMPLATES.md): cold RAM 28F=8000000000000000, 290=C052616973652054, 291=8765636820202020, 292=0000002000000000. У пізніх логах 292=0000000020000000; не ототожнювати cold template з runtime. TX record 20 bytes, DLC at +8, payload +11; RX ABI інший. UART00/07 text, 06/26 control, ADC47B4 gated INFO. Повна closure непрямих writers не доведена.
- [N12_BK_INFO_WIRE_LIFECYCLE](N12_BK_INFO_WIRE_LIFECYCLE.md): власний AutoCAN native INFO body 05 06 00 80 / 05 06 00 00. LEN04 stereo body 04 06 P0 залишає попередній P1 у persistent output record; verified static defect, не доведена причина BC failure. D4.bit3 = seen401 ? P1.bit7 : P0.bit6. P0.bit6 також D7.bit4; P0.bit1 MD IN. 401 latch не freshness. ADC MODE gate seen401 && !seen433.
- [N12_BK_INFO_GATES](N12_BK_INFO_GATES.md): окремий opt-in host gate, default unchanged. Arbitration candidate, не stock proof.
- [N12_INFO_ONESHOT_FIELD_RESULT](N12_INFO_ONESHOT_FIELD_RESULT.md): ON, 205ms actual host release, no competing traced command, LCD no response; host write not CAN delivery. 285=600000, 400=0025FFFE00480114.
- [N12_BK_INFO_BASELINE_TRIAL](N12_BK_INFO_BASELINE_TRIAL.md): 20/28/20 candidate only in qualified local mode, label center independent from left trip field; long MODE enter, short MODE exit, 10s timeout. Physical qualification not established by this document.
- [N12_INFO_ONLY_RESTART](N12_INFO_ONLY_RESTART.md): trial142 failed BC, greeting leaves lo; isolate INFO, no repeat blind export.
- [N12_BK_PREV_RESET_EVIDENCE](N12_BK_PREV_RESET_EVIDENCE.md): local counter five modes, no verified native PREV; no four-forward emulation. RESET only qualified average speed/consumption, receiver behavior not proof of accepted Raise command.

## Моделі жестів та планувальника
- [N12_BK_FIRMWARE_GESTURES](N12_BK_FIRMWARE_GESTURES.md): ADC4 11 MODE,12 PREV,13 NEXT candidates; direction unverified; 1000/5000 test ticks; release actions, neutral after cancel.
- [N12_BK_GESTURE_SHADOW](N12_BK_GESTURE_SHADOW.md): diagnostic mailbox latest only, stock UART unchanged.
- [N12_BK_GESTURE_EXCLUSIVE](N12_BK_GESTURE_EXCLUSIVE.md): sole ADC4, neutral, 433 and qualified host gate; paired media on release changes hold/repeat semantics, experimental.
- [N12_BK_GESTURE_EDGES](N12_BK_GESTURE_EDGES.md): consume new edge once, mailbox diagnostic; 512 synthetic sessions.
- [N12_BK_INFO_PULSE](N12_BK_INFO_PULSE.md): NEXT only, high 200 ticks from first authorized candidate, neutral gap100 from low; busy discarded, no wire ACK.
- [N12_BK_INFO_INTEGRATION](N12_BK_INFO_INTEGRATION.md): 100 scenarios, UART backpressure, forced phase7 not real cadence.
- [N12_BK_INFO_DEADLINE](N12_BK_INFO_DEADLINE.md): 400 ticks to first high and from high to low, all ten initial phases tested; fault cannot guarantee neutral delivery.
- [N12_BK_SCHEDULER_INFO](N12_BK_SCHEDULER_INFO.md): synthetic full scheduler with 433/2A0, two high candidates, low after200, starvation fault.
- [N12_BK_INFO_OUTCOMES](N12_BK_INFO_OUTCOMES.md): accepted/completed/busy/canceled/expired counters, completed means candidate authorization only.
- [N12_BK_RESET_MODEL](N12_BK_RESET_MODEL.md): long hold1500, deadline1800, start400, gap100; abstract RESET, not deployed.
- [N12_SIMPLESOFT_LIVE_KEYS](N12_SIMPLESOFT_LIVE_KEYS.md): NEXT/PREV SET/CLOCK on press, retain while held, cap2500, at least one accepted high; integration test migration pending in that historical document.

## Локальний SPI LCD
- [N12_NUMERIC_SOURCE_CLOSURE](N12_NUMERIC_SOURCE_CLOSURE.md): mode0 UART85 hours/minutes; mode1 CAN400 ((D2&63)<<8)|D3; mode2 ((D4&63)<<8)|D5; mode3 ((D6&7)<<8)|D7; mode4 D1, unit D0&1. Thresholds 10000/10000/2000/253. Physical scale not calibrated. Separate SPI renderer, not CAN28F.
- [N12_BK_LOCAL_PAGE](N12_BK_LOCAL_PAGE.md): bidirectional local wrap, freshness, 262144 combinations; no receiver page observation.
- [N12_BK_TRIP_PAGE](N12_BK_TRIP_PAGE.md): external fresh page observation required for abstract RESET; no producer; 400 cannot establish selected page.
- [N12_BK_NUMERIC_RENDER](N12_BK_NUMERIC_RENDER.md): recovered segment masks and leading zero rules, 70144 combinations, physical labels unknown.
- [N12_BK_LOCAL_LCD](N12_BK_LOCAL_LCD.md): numeric overlay on qualified base, stale leaves base intact.
- [N12_BK_LOCAL_CLOCK](N12_BK_LOCAL_CLOCK.md): valid atomic hour/minute pair differs from stock independent retention; NEXT/PREV local wrap, RESET unexecuted.
- [N12_BK_SCHEDULER_LOCAL](N12_BK_SCHEDULER_LOCAL.md): exclusive local vs pulse route, SPI only, clock freshness60000 and blink500/500 engineering settings.
- [N12_BK_SHARED_RENDER](N12_BK_SHARED_RENDER.md): shared renderer, 368640 patterns; no measured RAM reduction claimed.
- [N12_BK_SINGLE_SNAPSHOT](N12_BK_SINGLE_SNAPSHOT.md): one 74-byte snapshot instead of duplicate, 14080 patterns; object BSS1408/text11406, stack frames88/240 not total.
- [N12_BK_LCD_TEXT_OWNERSHIP](N12_BK_LCD_TEXT_OWNERSHIP.md): text-only disable restores current base, preserves INFO/control/climate; empty enabled string blanks; 3328 cases. INFO and control share D4 bit3.

## Висновок
Локальна SPI модель не є доказом перемикання штатного LCD. Відрізняти host write, candidate authorization, enqueue, physical CAN TX та receiver response. Не повторювати trial142, native short INFO, 292 grouping або steady 50C як нові гіпотези. Усі наведені CI результати історичні; актуальний deployed build потребує окремої перевірки. Прошивку не змінено.
