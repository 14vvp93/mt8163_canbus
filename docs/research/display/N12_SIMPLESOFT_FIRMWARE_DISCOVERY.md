# SimpleSoft RP5-MZ-002 firmware discovery

2026-12-21. Goal: obtain the known-working SimpleSoft firmware for static analysis of the Mazda 3 BK native trip-computer INFO switching; implement only independently understood behavior in Raise. Do not cross-flash adapters.

## Exact target from owner's label

- SimpleSoft (XP), RP5-MZ-002, SW V2.20.007CYN, DC 20250910, P/N K0090.
- Manufacturer lists RP5-MZ-002 / MZ-SS-06 for Mazda 3 (2003–2009), CX-7 and CX-9 and explicitly lists Trip Info display: https://www.ssinterface.com/show.php?id=762
- A 2023 forum post describes the identical software version on a 20221229-labelled device, but contains a sales link rather than an update binary: https://mazdas247.com/forum/threads/2008-mazda5-head-unit-died-android.123879396/page-2 (#22).
- Current Raise field result: entry on long MODE release, TripComputer label, media-key suppression, manual exit and 10-second timeout reportedly work; native trip-page advance still fails with ignition ON. See N12_SIMPLESOFT_SETTINGS_MODE.md. Do not interpret successful mode entry as proof of native CAN INFO delivery.

## Public search results and limits

Searched exact model, aliases MZ-SS-06 / XP, exact version, K0090, UPDE, ZIP/HEX/BIN and Chinese/Russian/English firmware terms in public web and GitHub code search. No target firmware bytes or verified direct download found. The indexed product description has a Firmware tab but no indexed download; both live manufacturer URL variants failed HTTP2 in browser, so whether that tab is empty is unverified. Related manufacturer pages do publish firmware ZIPs, e.g. https://ssinterface.com/show.php?id=764 (MZ-SS-07A, CX-5; NOT the target) and https://ssinterface.com/show.php?id=742 (unrelated Chrysler).
4PDA mentions SimpleSoft's CANBUS.UPDE format: https://4pda.to/forum/index.php?showtopic=975880&st=1440 (#1446). Other vendors' CANBUS.UPDE files are not a model match.
Official Mazda catalog/contact: https://www.ssinterface.com/show_list.php?id=48&pid=72 (sales1@ssinterface.com).
No firmware was downloaded, and no manufacturer's message was sent.

## Reopened owner AutoCanUpgrade static-analysis artifacts

Source branch: https://github.com/14vvp93/public_worker/tree/research/autocanupgrade-50793655372/artifacts/AutoCanUpgrade — previously decompiled owner AutoCanUpgrade.apk, not RP5-MZ-002 firmware. Reopened JADX and matched key details against smali.

- CanUpGradeManager.java / .smali: manufacturer ID 1 (XP) selects CanSimpleSoftUpdate; local directory literal is `/simpplesoft/` (two p characters), case-insensitive filename contains `.UPDE`. Thus search for existing `CANBUS.UPDE`, including `/sdcard/simpplesoft/`. This is an updater selection rule, not device compatibility.
- CanSimpleSoftUpdate.java / .smali: reads whole file through CanUpdateData.EnterUpdateMode; transfer copies original data, in up-to-64-byte blocks. Java checksum method sums unsigned file bytes; no host-side decryption observed in this traced path. This does not establish whether target payload is plaintext.
- The class declares address 0x08002000 (confirmed smali), a possible Cortex-M flash-layout clue, not proof of the RP5-MZ-002 MCU or application base; no target firmware available to validate.
- AutoCanUpgradeActivity.initWirelessUpdateCanBox() has only RaiseCanBox and HiWorldCanBox online providers. No SimpleSoft online download implementation was identified in this APK; do not invent an XP URL or start automatic update searching for a file.

## Next acquisition / analysis priority

1. Obtain exact RP5-MZ-002 V2.20.007CYN update from manufacturer/seller, or other RP5-MZ-002 versions with independently confirmed provenance. Request original file (e.g. CANBUS.UPDE) and release notes.
2. If not available, photograph both PCB sides while unpowered to identify MCU, debug pads, and transceivers; investigate read-only backup using existing hardware. Avoid erasure, readout protection changes or writing to functional SimpleSoft.
3. Once bytes available: fingerprint, characterize container, identify CPU/vector layout, follow MODE/NEXT/PREV gesture and periodic CAN TX paths; compare entire frame ID/DLC/payload, cadence and press/release, gates and display state with Raise 0x28F candidate. Do not assume SimpleSoft uses identical CAN IDs or physical signal route.
4. Only after static evidence, implement minimal Raise correction and offline tests. If static acquisition fails, passive capture on parked vehicle is the fallback.

This batch is documentation only, no modified firmware, no device interaction.
