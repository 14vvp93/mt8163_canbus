# Raise mixed FC decoder: original DEX branch verification

Source APK supplied by owner, SHA256 b8418178df96b92877ed060030e77971c136ebbf63e4c819148cdc6c29c2d775, identical to artifacts/AutoCan/SHA256SUMS.txt. Parsed original DEX class/method tables and switch payloads directly using Python struct and ULEB128; no JADX control-flow assumptions.

classes9.dex, Lcom/hcn/autocan/raise/Mazda/Mazda_RaiseDataDecorder;, ParseData code_item offset 0x7EA54, 132 code units. All method offsets below are 16-bit code-unit indices.

- 0x04 packed-switch on signed header byte: -4 (FC) -> 0x40; -3 (FD) -> 0x08; default 0x07 goto 0x68.
- 0x42 sparse-switch on signed FC command byte, payload at 0x72:
  - 0x12 -> 0x55
  - 0x29 -> 0x51
  - 0x32 -> 0x4D
  - 0x40 -> 0x46
- Default at 0x45 is 0x2328 (goto +0x23 code units), target 0x68, opcode 0x000F return-void.
- Therefore unknown FC commands do not fall through into FD or other semantic handling in this specific decoder method. This corrects the uncertainty in RAISE_FC_EXTENSION_HOST_BOUNDARY.md. No extension command allocated.

This is not proof that unknown FC commands are ignored by the whole AutoCAN application: optional atmosphere and AVM decoders still require inspection; active model and version on the head unit are not verified. Existing parser length/checksum restrictions still apply.

Recovered workflow artifact 15948293418 (run 47557614197), contains application.asm (410029 bytes), direct-branches.json and decoded.bin (21916 bytes; SHA256 7a91324f31453bcef792087fb2b73a723400eda16280fc9fa8cfd28cd17f943d). It is available, not lost. CAN 0x400 handler at 0x08004EEC and UART send calls at 0x08003820 and 0x0800398A independently rechecked against disassembly.

FYT atlas (DUDU7, com.syu.canbus build 2126013012) supplied by owner: profile 79 MAZDA3 2003-2013 and 589903 MAZDA3 2005.overseas share Callback_0079_RZC1_MZD3_5 and decoder j0/w1. Atlas lists zero named signals for that protocol, not proof of absent functionality. Profile 65827 (38400 baud) uses different protocol 291. Neither FYT profile proves actual RZ-MZD05 capabilities or MT8163 AutoCAN compatibility.

Next: inspect real DEX of optional auxiliary dispatch/decoder selection, verify no collisions on selected profile, then continue firmware TX queue and framing research. No changes to APK, adapter firmware, MT8163 Tools or vehicle. No ESP32 or custom scanner.
