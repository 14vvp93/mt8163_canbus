# Recovery batch storage reuse

Baseline e788033, offline #103 (48986274972) passed. Target BSS 1232 B, scheduler text 8982 B (previously 9006), event frame 232 B (previously 288), step 176 B and UART batch 56 B unchanged. Compiler frames are not total high-water.

CAN, ADC and periodic model events now generate directly into the existing 86-byte retained batch after service returns READY. Publish immediately or retain exactly that batch on backpressure. Clear count/flag on success or empty output. Fault reset reuses the discarded retained storage rather than allocating a second batch. No new persistent storage; no model event allowed while a batch is blocked. Existing submit helper retained for external offline callers, now refuses submission while faulted or pending. No physical CAN/SPI TX or hardware operation.

Added a seven-message periodic event regression with full TX ring, blocked ADC/event calls, preserved timestamp and payload, then exact encoded drain comparison. Existing timeout, loss, neutral rearm and scheduler tests retained. Expected source-level stack reduction, actual compiler measurements pending CI. Next: comprehensive optimized core audit, including fault ordering and cumulative stack bounds; physical latency and recovery remain unverified.
