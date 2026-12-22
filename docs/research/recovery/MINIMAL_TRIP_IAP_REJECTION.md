# Minimal Trip V001 — IAP rejection

Date: 2026-12-22. Target: Raise RZ-MZD05 / N12.

## Physical observation
Android initially rejected the small UPG with `UPG size`. Commit `ec55897d624d39836a7bd7ee1f7bf7beabd6c79f` lowered the host minimum to 640 bytes. Subsequent update entered IAP (LCD blank), failed at 0% with `Update failed loader 132. Do not retry blindly`, then restored the stock LCD text. This supports continued stock application operation, but does not prove flash was untouched.

## Loader analysis
Pinned V0113 full flash SHA-256: `7bcba9bae9c3d0adfd806d4c6a104c510f9179e56b891ad8d7e08fcd4e92bc0a`.

Audit runs: [1](https://github.com/14vvp93/mt8163_canbus/actions/runs/51152428285), [2](https://github.com/14vvp93/mt8163_canbus/actions/runs/51152603147).

Error response function at 0x08001B5C emits `84 XX 00 00 00`. Host reported only 0x84; actual subcode is unknown.

| Subcode | Evidence |
|---|---|
| 01 | State-machine branch 0x08001F50 |
| 04 | Header checksum mismatch, 0x08001D96–0x08001DAA |
| 05 | Masked identity mismatch, 0x08001DC4–0x08001DFC |
| 0A | 32-bit comparison mismatch, 0x08001CEC–0x08001D1A |

The loader decodes the complete 128-byte header, checks that byte 41 equals the sum of all other decoded bytes modulo 256, subtracts key byte 40 from the identity, and compares selected identity bytes against its own table at 0x08001020. It then extracts big-endian payload length and sum. No minimum-size rejection was established by this analysis.

## Root defect and correction
The new packer reused the original header tag despite changing length and payload sum. The previous V0113 integration workflow recomputed the header checksum. The old verifyHeader helper did not independently check this loader condition. Commit `a06444a62880ddfde9a43cc426ecdfd43af34e68` changes the Minimal Trip packer; intended correction is to recompute the tag and validate with the independent IAP decoder. Firmware runtime and profiles are unchanged.

## Validation and remaining gates
CI result and actual corrected package acceptance must be checked before deployment. Verify the committed implementation actually contains the intended changes, stock roundtrip, independent header checksum and identity comparison (prefer pinned loader identity), and each payload block. Actual error subcode was not captured, so the checksum defect is a strong hypothesis, not a proven explanation of the physical failure. Do not retry blindly. No physical recovery or successful Minimal Trip installation has been established.
