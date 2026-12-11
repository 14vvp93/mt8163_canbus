# N12 LCD foreground service and CAN cadence

Original FW_DUMP job 145308428072 (21916 bytes); reconstructed decoded blocks with popcount/permutation. Actual local clang ARMv7-M and llvm-objdump disassembly of 0FC0..104F, 4E80..4EE3, 4EE4..4FAD. Full digest not recomputed in this pass. Offsets below are file offsets.

## CAN event timing

4F10 LDRB event byte 200000EA; 4F12 LSLS #29 tests bit2; 4F18 BIC mask4 and 4F1C STRB consume flag. 4F1E BL 101C. 101C loads 200000EC (literal 104C); 1022 LSLS #24 tests bit7. When set, calls alternate routine 3D60 and skips LCD scheduler. Otherwise 102C BL 4E90, then 4FB0 and two ADC calls; no assertion about physical ADC semantics. 4E94..4E9A increments halfword at 200003E6. Calls 245C with records at 200004B4, +20,+40,-20 for phases 2,4,6,8 (IDs 290,291,292,28F). 4EBC..4EC2 resets counter if >=10. Under normal clock audit TIM4 1 ms and periodic bit2 threshold 10, nominal CAN cycle 100 ms: phases 20/40/60/80 ms from phase zero, four candidates per cycle. Measured latency, missed events, and actual CAN delivery remain unknown. SPI event bit3 and 50 ms cadence documented separately; full joint repeat 1100 ms (11 CAN cycles, 2 SPI cycles).

## Offline service

n12_lcd_service.h owns LCD settings, input history and both selector phases. Ordered 20-byte CAN RX record validation precedes n12_lcd_input_observe; extended/RTR/invalid DLC rejected. Explicit qualification and fresh base remain caller requirements. Call service_loss on receive gaps/drop count changes before accepting new input; reset input history and both phases, cancel INFO, retain text/control settings. No automatic A1 reseed. The observer must receive ordered noncoalesced frames; not yet wired into n12_app_step. Service consumes each provided event once, not an elapsed-time catch-up loop. It composes one snapshot per due foreground call, then produces at most one CAN and one SPI candidate. Both are based on the same snapshot on coincident events; not a frozen cycle across separate events. Stock bit7 mode inhibits both schedules without advancing phases; cancellation of our INFO pulse while inhibited is a proposed safety policy. Independent missing auxiliary bytes reset/block SPI without blocking CAN. Expiration and INFO cancellation occur even with no due event. Candidate mask controls which output fields are valid; caller must discard old candidates. No frame enqueue, actual CAN TX, SPI MMIO, hardware initialization or deployment.

## Validation

110000 nominal tick steps (4400 CAN and 2000 SPI candidates), all 256 mode bytes, literal payload checks, ordered climate history, malformed records, missing aux, loss/requalification, expiry, INFO and wrap. Cortex-M4 compile wrapper. Existing passive app unchanged, real queue-loss integration and physical base qualification remain future work. Full CI pending at commit.
