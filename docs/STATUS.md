# Current status

Baseline: source commit `8794b5ec1453aa452e69715e7d7fa41903d7782c`; source HAL #57 and Index #137 succeeded. Migration commit `1fd6280b21e356bd922c4223be821c4efe03dcb5` published after [successful import #2](https://github.com/14vvp93/mt8163_canbus/actions/runs/48806013077). All migrated offline regressions passed. Standalone CI is configured; check its run for the current HEAD.

| Area | State |
| --- | --- |
| CAN RX, UART transport, queues, diagnostics | Offline C model and host reference tested; physical device unverified |
| Telemetry | Candidate IDs 201/420/265/433/285/400/460/2A0/295/43E; DLC/units require captures |
| LCD | ASCII text, 28F control mapping, INFO pulse, 290/291/292/28F invocation scheduler; three opaque SPI buffers |
| Temperature | Positive ordinary glyph decomposition only, no exact segment placement or signed/sentinel handling |
| Steering buttons | Stock UART profile reference; actual native CAN input unknown |
| UPG | Header/payload codec roundtrip on original files; unknown tag meaning and loader acceptance |
| Hardware | MCU variant, loader, recovery and UART routing unresolved |
| Android | JS reference only; no Java service or APK |

Latest control correction: bit 5 -> 28F data[4] bit 3 and data[7] bit 4; bit 6 -> data[4] bit 4 and data[7] bit 2. Original disassembly file offsets 2E60/2FF4. INFO shares data[4] bit 3; gate policy must be validated.

Known limitations: scheduler cadence unknown, templates must be fresh and qualified; partial telemetry DLC assumptions; missing SWC release timeout; INFO gate preserves base state; no physical tests. Do not treat self-consistent tests as independent stock evidence.
