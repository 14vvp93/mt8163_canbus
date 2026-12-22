# Firmware versioning
Public versions use MAJOR.MINOR.PATCH, starting at 0.0.1, then 0.0.2, etc. Release 0.0.1 is unchanged V101 DIS experimental firmware. Internal historical source names remain. Manifest version is a string. Physical qualification pending.

Decimal carry: 0.0.9 -> 0.1.0 -> ... -> 0.9.9 -> 1.0.0. CI rejects changed bytes under a published version and skips identical republication. APK blocks same/older known versions and identical hashes using the last loader-confirmed update on this head unit; this is not physical device identification. Unknown local filenames cannot establish version. Recovery is exempt for the pending matching hash. External flashing or adapter replacement invalidates the local record.

0.0.2 adds polled USART1 read-only ASCII !N12VER? / !N12VER=X.Y.Z LF. APK queries actual device, rechecks before IAP, verifies SHA-256 before transfer, and queries after loader success. No reply means unknown (legacy migration allowed with confirmation). Bootloader entry remains unchanged and physical availability is unverified. Local journal is not device identity.

APK safety follow-up: a single readiness gate covers download, version query, verification and update state. Confirmation snapshots package bytes, digest and version; failed downloads discard old selection. Unknown candidate versions are blocked outside exact-digest recovery; legacy installed version may be unknown. SHA-256 is checked again before IAP. Manual digest is not an authenticated target manifest; loader identity remains mandatory. No firmware or bootloader changes in this batch.
