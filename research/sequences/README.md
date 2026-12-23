# Mazda CAN Lab — replay contract (draft)

Separate Android APK; existing updater remains unchanged. Target firmware 0.0.7. All experiments maintained in this repository, fetched by CHECK GITHUB. No flash writes for experiments.

## Sequence format v1

UTF-8 JSON manifest: schema=1, name, duration_ms, tracks. Each track has period_ms (0 for one-shot), repeat (positive finite count), frames with at_ms (relative to track start), id (three hexadecimal digits), data (even hexadecimal string, 0–8 bytes). Stable ordering by timestamp, track index, frame index. DLC derived from data length. No executable scripts. Validate entire expanded schedule before arming. Reject invalid, oversized or overlapping schedules exceeding bus budget. Firmware owns monotonic timing and TX acknowledgement; Android must not pace individual frames.

## Safety and lifecycle

Stationary vehicle only. Initial transmit allowlist: 28F, 290, 291, 292, 50C, with observed LCD payload patterns and bounded rates. Never replay vehicle-originated 400/401/501/511; unknown IDs require separate isolated bench research. Finite duration, explicit START, STOP, heartbeat timeout, abort on TX failure, restore normal LCD scheduler with release frame. Suspend normal LCD/radio producers during replay; preserve watchdog and stock IAP entry. Capture timestamped TX acknowledgements and RX 400/401, report dropped records. No automatic execution on download. Exclusive UART ownership; close updater/AutoCAN before connecting.

## Delivery

Independent APK and GitHub Actions workflow. Versioned manifest index under research/sequences; immutable commit references and SHA-256 verification. Firmware capability handshake before START. Host tests for parser, bounds, scheduler, cancellation and IAP coexistence; physical qualification required. First experiment: observed SimpleSoft long INFO followed by short INFO, with periodic LCD groups. Exact timing to be derived from captures before publication.

Status: design only; firmware, APK and executable sequences not implemented yet.
