# Roadmap

1. Verify migrated offline regression workflow and fix every failure before new work.
2. Validate the recovered 1570 raw-byte renderer, trace the setpoint/ambient source and resolve signed physical interpretation; integrate only qualified inputs into LCD snapshot. The raw-byte segment placement and sentinel paths are now implemented offline. The unified offline composition and input age policy are implemented; bounded SPI packet/transfer model added. Verify CI, then validate the recovered selector 1 and logical GPIO trace; identify auxiliary RAM runtime producers and physical timing (nominal scheduler caller recovered) before any target-specific driver. Continue HVAC flags and SPI transport audit. Do not guess physical meanings.
3. Resolve MODE/PREV/NEXT CAN source and gesture edge handling; 470 voice/telephone source and isolated 47B4 MODE routing recovered, but caller and physical INFO gate/PREV semantics remain unknown. Host configurable gestures and release/gate-loss lifecycle implemented offline. Portable Java key controller and action dispatch contract added; verify CI, confirm raw key source and implement Java serial framing/session before platform integration. Qualify scheduler cadence and coherent LCD updates.
4. Harden UART session freshness, reconnect handling, 43E DLC and telemetry provenance; design Android API 28 single-owner service without changing production.
5. Confirm exact PCB/MCU, UART route, original application and bootloader, non-destructive backup/recovery route. No protection removal, erase, guessed SWD wiring, trial flash or installation image.
6. Only after separate user authorization and successful recovery qualification: bench validation, passive vehicle capture, calibrated decoding, hardware-in-loop checks.

See the imported original recovery gate in the research index. Physical hardware access remains the blocking prerequisite for deployment. Preserve evidence and report verified vs candidate interpretations.
