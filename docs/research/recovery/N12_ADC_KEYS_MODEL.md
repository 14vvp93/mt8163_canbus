# Offline ADC key model

Baseline e58f540, offline regression [#47](https://github.com/14vvp93/mt8163_canbus/actions/runs/48947808253) passed. Evidence: [ADC classification and phases](N12_ADC_KEY_STATE.md), [independent countdown review](N12_FULL_ANALYSIS_RUN5.md), and [raw code tables (selector numbering corrected)](N12_INDIRECT_KEY_DISPLAY.md).

The model implements the two active normal-mode selectors 4 and 10. Selector 4 raw codes 16/11/12/13/14/15 (hex); selector 10 raw codes 31/30/08 (hex). The midpoint classifier operates on 12-bit samples, uses integer floor and inclusive lower boundaries, and converts the high idle bin and below-table range to FFFF. Selector 10 bins: 3495..4095 idle, 2813..3494 code31, 1932..2812 code30, 713..1931 code08, 0..712 idle.

Each channel has independent saved key, countdown and phase. One valid conversion advances one channel by one tick. Starting with a changed valid sample at tick 0, marker1 occurs at tick 5; phase2 is entered at tick 15; marker2 occurs at tick 115 and repeats every 10 ticks. Any change in phase1/2/3 releases the previous key immediately (marker0). Direct replacement retains the new key with zero countdown, so the next stable sample emits marker1; no additional five-tick debounce is inserted in that branch. The nominal 10 ms cadence suggests 50 ms debounce and 1.1 s from press to first marker2; physical cadence not measured.

The callback event is not the actual UART frame. Existing 47B4 model normalizes release to zero and suppresses identical raw/marker pairs, so repeated marker2 callbacks do not imply repeated identical UART messages. ADC INFO versus host INFO priority remains our separate policy.

Tests: 8192 classifications against independently expressed interval boundaries; exact tick sequences; noise; release in all active phases; direct replacement; channel isolation; invalid input; reset; single-channel callback routing; freestanding Cortex-M4 compile. Check current CI, not yet claimed passed.

Model decisions: explicitly initialize saved keys to FFFF; reject samples outside the assumed 12-bit domain and unsupported selectors without advancing counters; explicit loss reset. These are offline API policies, not independent proof of cold hardware state or invalid-conversion behavior. Unexpected phase handling is a defensive local reset, not proof of persistent stock behavior.

No analog acquisition/MMIO, hardware TX, flash, or Android changes. Keep scanner isolated from the qualified adapter until shared callback routing across the two selectors, simultaneous key handling, gate transitions and ADC acquisition are reviewed. In particular, the adapter currently resets its shared ADC route state when the INFO gate closes; that cannot yet be assumed equivalent to stock global callback history. No claim of physical key identity or electrical threshold calibration.
