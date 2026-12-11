# Roadmap

1. Verify migrated offline regression workflow and fix every failure before new work.
2. Reconstruct exact LCD segment renderer at file offset 1570, including sentinel paths, signed temperatures and SPI placement; compare against original bytes. Continue HVAC flags and SPI transport audit. Do not guess physical meanings.
3. Resolve stock steering CAN source and gesture edge handling; validate INFO gate and PREV semantics. Qualify scheduler cadence and coherent LCD updates.
4. Harden UART session freshness, reconnect handling, 43E DLC and telemetry provenance; design Android API 28 single-owner service without changing production.
5. Confirm exact PCB/MCU, UART route, original application and bootloader, non-destructive backup/recovery route. No protection removal, erase, guessed SWD wiring, trial flash or installation image.
6. Only after separate user authorization and successful recovery qualification: bench validation, passive vehicle capture, calibrated decoding, hardware-in-loop checks.

See the imported original recovery gate in the research index. Physical hardware access remains the blocking prerequisite for deployment. Preserve evidence and report verified vs candidate interpretations.
