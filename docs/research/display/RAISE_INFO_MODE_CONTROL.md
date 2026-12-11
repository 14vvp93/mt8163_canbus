# SimpleSoft-style trip computer control on Raise

## Observed behavior of SimpleSoft RP5-MZ-002

User's vehicle observation:
- Long MODE enters INFO mode.
- Short PREV/NEXT select previous/next trip information.
- Long NEXT resets the selected information.
- Long MODE again or inactivity timeout exits INFO mode.

Actual hold and inactivity durations, short MODE behavior inside INFO, and exact resettable pages are not yet measured. These observations supersede the earlier single-click MODE-to-INFO scenario in the offline emulator. They do not establish the corresponding CAN payload.

## Android steering key path

AutoCAN 41.0.1.20260427:
- RZC_Old_MZD_Decoder.ParseData (832–875): UART 0x12, payload byte 0: zero release, otherwise press.
- handleSWCPress (1178–1249): raw 0x11 maps KEY_MODE; 0x12 maps 88, 0x13 maps 87. MODE has no scheduled long-press timer. handleSWCRelease (1252–1268) dispatches the stored key via PerformSWCKey.
- Mazda_RaiseDataDecorder (707–804): raw 0x11 also maps KEY_MODE with no long-press timer; 0x12 maps 87 and 0x13 maps 88, both schedule a 1200 ms long-press callback. The mappings differ between profiles; verify physical PREV/NEXT on the head unit.
- CanDataBaseDecorder (655–688): generic long-press MODE branch sends key 314; no INFO command. PerformSWCKey (715–731) applies key_map preference and injects a timed MCU key event.
- SimpleSoft Mazda14 decoder (312–369): handles transport keys and volume, has no explicit trip INFO state machine. User's observed behavior may be implemented by the adapter itself; actual configured decoder is unknown.

Recommended LSPosed design (not implemented): intercept verified raw steering key receive path before normal dispatch. Track first press with monotonic clock; duplicate press must not restart timer. Long MODE toggles mode once per hold. Suppress media keys only while INFO mode is active; preserve normal handling otherwise. Cancel pending state on release, timeout, decoder teardown/disable. Keep hold and inactivity durations configurable or determine from captures. Do not assume that a missing release can be inferred from the last key event.

## Firmware 0x06 handler: additional verification

Firmware MZD-RZ-05-0113-N12.upg, job 145308428072 FW_DUMP. Handler at flash 0x080055E0, file offset 0x2E60. Block masks 0x2E40=64, 0x2E80=49, 0x2F00=60, 0x2F40=62; middle block not fully resolved. Focus on verified end of function:

- 0x2F24 loads 0x200004A0 (literal at 0x2F68); 0x2F28 subtracts 0xEC -> state base 0x200003B4.
- 0x2F26 reads payload[1], 0x2F2C tests bit7 via LSLS #24. 0x2F2E reads RAM 0x200003CF into r0 (preserves condition flags).
- 0x2F36 reads RAM 0x200003CE. If pressed and not previously latched, increment byte 0x200003C1 if <4, else set zero. Set press latch to 1. Repeated presses leave counter unchanged.
- 0x2F58 clears press latch on release.
- 0x2F4C and 0x2F5A check 0x200003CF: only when nonzero does the handler set/clear bit3 at RAM 0x200004AF (CAN 0x28F structure at 0x200004A0).
- The CAN 0x401 handler at file 0x27E0 sets RAM 0x200003CF to 1 (prior verified block 0x27C0 mask 42). Semantic meaning beyond enabling the output bit is unverified.

No duration-dependent reset or decrement operation is visible in the verified INFO branch. Earlier offline emulator models only counter/latch behavior; it omits the output gate and is not a complete firmware model. Long hold alone cannot be claimed to reset the actual trip data. Other firmware paths or display behavior may provide this; not yet established.

## Decision

Research long MODE entry/exit and timeout independently of vehicle commands. NEXT can use one INFO pulse as an experimental forward candidate. Do not emulate PREV with four forward pulses until hardware verifies that the counter corresponds to display pages and repeated presses are accepted. Do not implement long NEXT reset with guessed payloads. No changes to MT8163 Tools, existing emulator, adapter firmware or vehicle. All findings are static except explicitly identified user observations.
