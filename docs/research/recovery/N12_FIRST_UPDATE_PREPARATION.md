# First-update preparation: integration and reference comparison

2026-12-17. Baseline 14bfe801acb9c76ebfe58356bf3e9e0fbede550e, offline CI #153 (50160213083) passed. User requests first update preparation and accepts experimental risk. This batch provides tested source and offline comparison tooling, not a flashable update.

## Source audit and corrections

- The nine-slot passive vehicle snapshot was integrated in the stock candidate lifecycle, but the independent 433/43E evidence helper was only a separate test module. Integrate both observations in the existing single CAN consumer after the same structural and ordering validation. Expose n12_life_body_locked with independent per-source TTL, stock UART40 arbitration unchanged; no invented physical identities or trunk mapping. Clear on lifecycle fault; expire half-range-old observations before timer wrap. Test ingress, disagreement, loss and full-wrap behavior in the existing lifecycle/endurance model.
- Standalone BK candidate transport retained BkAge but did not run its half-range maintenance. Call it even with negotiation disabled or stock traffic busy, validate TTLs and pointers, reject older same-source captures. The stale bit remains the existing wire contract: stale raw payload is not a valid measurement. No stock command allocated, no new transmission route.
- Separate native telemetry prototype skipped over-age records but retained their seen flag. Revoke seen/dirty/sent at the existing 2000-tick limit even before session readiness or backpressure checks; reject older same-slot arrivals. Tests cross a full timer cycle and verify new input restores eligibility. This is a prototype correction, not activation of native protocol alongside stock UART or a complete host loss policy.

## Reference-preserving update comparison

tools/reverse/compare_upg.mjs reuses SHA-pinned archived Mazda UPG and existing header/codec audit. The current archive is MZD-RZ-05-0113-N12.upg, SHA256 263067f88b0d664c29e0dad2bf800a490ae7a124b64681f91180122512e99074, 21916 file bytes / 21788 decoded app bytes at 08002800..08007D1C exclusive. Reference against itself passes; no modified image produced.

For a future external candidate, check structural validity, identical app size, original stack/reset pointer, same unresolved tag, original decoded header identity against embedded original identity. Report changed decoded payload bytes and offsets. Preserve five conservative regions (file offsets):
- 0x80..0x1DC: vector/pre-reset prefix;
- 0x978..0xA30: version service;
- 0xF58..0xFA4: IAP reset/marker range;
- 0x18A0..0x18E0: identification template;
- 0x53C8..0x559C: scatter table and initialized image tail.

These are selected protected ranges, not an exhaustive code map; same tag and checksum are not loader authorization. No bytes can be considered safe to overwrite solely because outside protected ranges. Compare in memory and report only; never emit a UPG. Tests check original, all range boundary changes in decoded arrays, length changes, corrupted raw header/payload and wrong reference; no generated valid update candidate.

## Validation

Local workspace: matched all unchanged firmware source blobs against baseline SHA; 54 C test executables compiled with GCC C11 warnings-as-errors and UBSan and passed sequentially (public replay requires external capture and is left to workflow). Core-only lifecycle and endurance also passed. Full/core synthetic replay 20000 records, 97634 matching UART bytes, 267033 byte-identical complete traces. Original UPG comparison regression passed with exact SHA. Added standalone BK transport and comparison test to existing CI. ARM object resource and public replay validation pending CI; no Cortex-M4 compiler on this local executor.

## First-update release boundary

Choose the proposed stock-preserving first update, not a replacement HAL from guessed silicon. Existing core-only C model is not linked firmware: there is no verified vector wrapper/startup, linker placement, native drivers or independent restoration for a new image. Native telemetry cannot simply be added alongside stock UART without a qualified single owner and compatibility decision. The reference gap is not proven erased/free; do not extend the app into it. Need actual MCU/revision, original bootloader/flash and verified restoration, and actual UART path, timing and isolation evidence. An original UPG is app-only, not a complete backup. This batch does not produce flashing artifacts, initiate update, enable physical CAN TX or change the vehicle. First experimental feature after qualification should be bounded passive telemetry using the existing stock path; preserve heater/LCD, stock key and media semantics.
