# Architecture

The current strategy is stock-preserving application development on the existing Raise N12 hardware, using the exact V0113 application as baseline and the verified owner V0112 as recovery reference. Keep the original bootloader and stock functionality; add qualified capabilities incrementally. The independent native firmware/Android protocol below remains a longer-term candidate, not the first update. No new Android service at this stage. See [V0113 package 1](research/recovery/N12_V0113_DEVELOPMENT.md).

```text
Mazda MS-CAN (125 kbit/s)
    -> passive CAN RX / bounded queues
    -> telemetry coalescing and diagnostics
    -> native UART v1 (COBS + CRC16, 19200 8N1)
    -> Android single-owner serial service (future)
    -> typed state / Events / UI (future)

Qualified LCD templates -> text / INFO / climate overlays
    -> candidate CAN frames and SPI buffers (offline only)
```

Firmware code stays hardware-independent until exact MCU, pinout, clocks and recovery are qualified. Host JavaScript is a protocol reference. Portable Java key and action classes live under android/core; no platform service or production integration yet. Stock UART parsing is separate from the native protocol. Preserve unknown fields and distinguish stale from unavailable. No concurrent serial ownership or polling without need.

Older probes are retained for dependency and regression evidence; the canonical runtime is `n12_app.h`, with `n12_core.h`, `n12_runtime.h`, `n12_telemetry.h` and `n12_protocol.h`. Canonical host session is `host/native_session.mjs`. LCD model is `n12_lcd.h`.

## Android toolchain

Use JDK 17 and Java 17 for the host core. The future Android application targets minSdk 28 (Android 9); Java language level and Android API availability are separate. Configure the Android build toolchain and D8/desugaring when adding an APK, and validate platform API usage against API 28. JVM compilation alone does not establish Android runtime compatibility.

## Stock-compatible offline scheduler profile

The stock UART/CAN/LCD lifecycle and scheduler (`n12_scheduler.h` / `n12_lifecycle.h`) are a separate evidence-backed candidate path, not wired to the native UART architecture above. Compile with `-DN12_CORE_ONLY=1` to exclude integrated experimental gesture/pulse/local numeric routes from that path; the default full research profile retains them for regression. Both profiles keep common freshness, transport, lifecycle and physical isolation boundaries. See [profile/bench checkpoint](research/recovery/N12_BK_CORE_PROFILE.md). Neither profile constitutes an installation image or hardware qualification.
