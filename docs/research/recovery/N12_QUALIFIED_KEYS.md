# Qualified key composition and timer reference audit

Baseline a424ec7, Full #16 (48955343048, job 150571913181), offline #69 (48955326569) and #70 (48955343092) all successful.

## Timer resolved references

Full #16 prints exactly six resolved starting-address accesses in 200000F0..F7:

| Seed | Offset | Access | Address |
|---|---|---|---|
| 101C | 4330 | read | 200000F0 |
| 101C | 4356 | write | 200000F0 |
| 101C | 435A | read | 200000F4 |
| 101C | 4362 | read | 200000F0 |
| 101C | 4368 | write | 200000F0 |
| 437C | 2DE4 | write | 200000F0 |

All three writes correspond to known clear, subtract, reload operations. No new initial arming site. 46 resolved key-callback region accesses corroborate CAN CB/CC, ADC D1..D4 and gate CF/D0. This is a bounded static analysis (533 contexts, 300 unknown-only sites), not proof against all derived aliases, overlapping writes or indirect execution. Keep stock timer cold zero and fixture-only explicit seed. Do not spend further packages on speculative arming without new evidence.

## Optional integration

n12_qualified_keys.h wraps existing N12AdapterModel rather than altering it. The explicit enable mask (CAN470, ADC4, ADC10) selects the proposed level-only arbitration, not physical auto-detection. CAN470 stock state still updated through existing decoder; wrapper replaces only its UART12 output with policy outputs, including unchanged valid frames after source loss. ADC4/10 use recovered sample classifier and debounce, then normalized level events. All other stock CAN and LCD/SPI behavior delegated unchanged. No repeat-marker or timer packets in this optional policy; host must consume levels. CAN470 does not gain MODE/PREV/NEXT decoding.

Lifecycle: explicit qualification before events; invalid sample/unsupported selector ignored, caller signals acquisition loss. Per-source loss resets that ADC classifier and releases only that source; next valid CAN level is accepted even if stock history matches. Global loss returns an abstract release and resets qualification, classifiers, key policy and stock state, retains user text and mask. Mode inhibit cancels all key levels and resets classifiers, including CAN in this optional policy; next valid sample/frame after inhibit may press again. This differs from stock mode behavior. Caller must serialize inputs, supply ordered/fresh CAN frames and qualified ADC conversions, notify gaps and own actual delivery. No automatic timeout or hardware sample scheduling.

INFO policy is additive: after existing LCD composition, set bit3 of emitted 28F data[4] only while qualified ADC MODE policy info is active. Gate closure removes that contribution, never clears independent host/base bit. Legacy adc_info/adc_owned mechanism is not used; do not mix APIs. No guarantee of physical delivery of release or INFO clearing after transport loss. Output is bounded batches; event inhibition yields no stock messages before cancellation, and CAN470 is single-message before substitution.

Regression: prequalification, ADC/CAN duplicate levels, source handoff, source loss, fresh MODE gate, LCD text and SPI candidate, gate closure, stale CAN, identical CAN after source loss, mode inhibit/resume, global loss, missing base and disabled masks. Sequential UBSan host test and freestanding Cortex-M4 compile. New CI pending. Existing legacy and stock mux tests retained. No hardware changes, Android work, firmware installation or archive modifications.

Next: host contract validation for level-only UART12 and source qualification using existing evidence; return to remaining bounded transport/runtime initialization and recovery gates rather than extending speculative button features.
