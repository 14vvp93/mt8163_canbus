# Full analysis run 4: call contexts and timer callback

Run 48868804485 and regression 48868804489 passed. Artifact 16566281963. 508 argument contexts, no limit hits, 1356 resolved RAM access contexts (+323), 427 peripheral (+228), 17 system. 829 sites unknown in at least one context; 492 unknown in every explored context (337 gained at least one resolved address). Counts are deduplicated entry/instruction/access tuples or entry/instruction/address tuples, not dynamic execution coverage.

Auxiliary SPI pointer now resolves to a read at 425E in entry 41A4; still no resolved writer. UART83 three settings TX data pointers are independently resolved at 05E2. C2 and CD references unchanged; physical meaning of CD not established.

## Timer callback correction

Actual Capstone listing from run 4: 432C sets index zero; 4338 increments to one, 433A ANDS with FF, 433E BEQ back to 4330 is NOT taken. The second index starts at zero at 4344; 436C increments, 436E ANDS FF, 4372 BEQ back is also NOT taken. Thus only slot zero is processed on ordinary entry, not a 256-slot traversal. 434C reads saved countdown; zero skips callback; nonzero <= elapsed clears slot and calls pointer at 200000F4 (435A/435E); greater subtracts elapsed. Initial RAM pointer 08006AFD resolves to 437C. Caller 1046 passes 1. Nominal event interval 10ms. The callback is not an independent physical button sample. Runtime mutability of pointer remains open. 

Next pass extends bitwise/shift/extension constant tracking and targeted SPI/ADC/timer listings. This is bounded static candidate propagation, not an emulator. No firmware installation or runtime modifications.
