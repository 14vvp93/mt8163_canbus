# Bench readiness checkpoint

Baseline adbd0c6, offline #106 (48988974800) passed. Reviewed RAISE_N12_INIT_BOUNDARY, RAISE_N12_IRQ_AUDIT, RAISE_N12_REGISTER_SEMANTICS, RAISE_CLOCK_CAN_TIMING_VERIFIED and N12_RECOVERY_DECISION against core/init/register code.

| Area | Source-derived or offline candidate | Required physical evidence |
|---|---|---|
| MCU | G432CB/G435CB/L406CB/L436CB conditional shortlist | Exact device/revision and pin continuity |
| Clocks | HSE 24 MHz, HCLK 36 MHz, APB1 18 MHz, APB2 36 MHz nominal | Actual clock/oscillator and reset behavior |
| CAN | 125 kbit/s nominal, BTR 003C0007, proposed silent bit31 and IDE/RTR filter | Independent transmitter isolation, actual bitrate, FIFO and W1C behavior |
| UART | BRR 1875, nominal 19200 under assumed clock; updater baud separately unresolved | Voltage, direction, actual baud and framing |
| TIM4 | PSC 359, ARR 99, nominal 1 ms | Actual tick and loss/coalescing under interrupt load |
| IRQ | candidate CAN54/UART37/TIM30; proposed priorities 2/3/4 | Exact vector mapping, grouping, measured latency |
| ADC/SPI | offline models only | Pin routing, reference, sample cadence, electrical timing and LCD protocol |
| Recovery | original UPG application only | Two matching full readbacks and independently established restoration route |

Found a software readiness gap: filter programming and UART/timer setup were assumed successful after writes. Added stable-field readback checks to candidate injected register path, reject mismatch before source enable or IRQ callback. No data/FIFO read for this check. Filter readback checks bank0 and sole active bank as configured. Tests inject lost writes at BTR, filter mask, BRR, PSC, ARR, assert no activation and successful subsequent mock startup. Exact register readback semantics remain candidate; no hardware proof and no guessed cleanup on failure. Isolation is a platform obligation, not inferred from silent bit.

Bench entry criteria: exact hardware and voltage qualification, independent isolation, verified read-only backup/recovery prerequisites, explicit authorization, then separate passive measurements and logged acceptance criteria. No flashable image or physical operations. CI pending. Next: audit mock startup failure boundaries and prepare capture/measurement record format, not hardware execution.
