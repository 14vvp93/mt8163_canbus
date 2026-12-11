# N12 LCD composition and input freshness

Combines previously recovered [HVAC](N12_HVAC_INDICATORS.md) and [temperature](N12_CLIMATE_SOURCE.md) models with text, host flags and INFO. No new stock behaviour inferred here.

- Foreground-only, explicit qualification by caller. The new input state accepts qualified standard non-RTR 2A0 DLC4 and 433 DLC8 payloads with capture and foreground ticks. It is not directly wired to CAN RX or telemetry coalescing; consume every ordered climate observation so retained airflow bits are not lost.
- Independent 2000 ms age limits (chosen research policy, not measured stock period), inclusive boundary, unsigned tick subtraction. Expiry invalidates stored history; caller must poll regularly (less than a full timer wrap). Old/future arrivals rejected. Out-of-order samples rejected within the active age window.
- Caller supplies a qualified A[1] seed. Climate expiry invalidates it; re-seeding requires a new 2A0 sample. Without seed, temperature may be available but status is not composed. Missing/invalid AMB does not inhibit valid HVAC flags. 
- Compose from fresh qualified base, not a previously modified frame. Returns success plus two layer bits (status and temperature). No overlay for unavailable data; this does not clear an already asserted bit in the base or imply a physical display has been cleared. Caller must handle unavailable data and not schedule unqualified output.
- Loss of qualification cancels INFO and invalidates input history, leaves output untouched; custom text/host control settings are retained. Existing INFO gate semantics are unchanged. No MMIO, physical CAN/SPI TX or app wiring.

Regression covers ordered state transitions without composition, age boundaries, independent expiry, out-of-order and invalid inputs, seed invalidation, missing AMB, qualification loss, full snapshot comparison and tick wrap. ARM compile wrapper added.
