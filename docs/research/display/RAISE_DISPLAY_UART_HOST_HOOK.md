# Raise display UART and host hook boundary

Reopened original decompiled AutoCan Java files on research/raise-mzd05.

- Mazda_RaiseDataDecorder.java lines 1035–1072: getSourceBytes overloads allocate/use a 14-byte body: length 15, ID 7, 12 ASCII bytes, padded with FiatDecorder.CAR_INFO.
- Actual import com.hcn.autocan.raise.fiat.FiatDecorder; file com/hcn/autocan/raise/fiat/FiatDecorder.java line 49 defines public static final byte CAR_INFO = 32 (0x20).
- com/auto/serialport/PacketManager.java lines 488–499: FD standard packer prepends FD and appends sum of body bytes modulo 256.
- com/hcn/base/CanDataBaseDecorder.java line 553: synchronized sendCmdToCan(byte[], int) delegates to mServiceContext.sendData(data,len) if non-null.
- com/hcn/autocan/service/CanService.java line 5946: synchronized boolean sendData(byte[],int) checks is_updating_can_box, packs with active PacketManager, and writes via existing output stream; preserves updater guard if invoked normally.

Offline example for 12-character padded MAZDA 3 BK: FD 0F 07 4D 41 5A 44 41 20 33 20 42 4B 20 20 C3.

Candidate hook: restrict to verified Mazda decoder instance, body length 14, LEN=15, CMD=7 and module enabled; clone body before substitution, preserve all other calls. Use existing service path rather than opening another UART. Do not bypass update guard. Cache original text for eventual restoration; no periodic polling required for replacement of existing text messages. Explicit apply when no original message is pending requires active service lifecycle/thread verification. Old decoder uses a 17-byte array with length field 15, so do not generalize the 14-byte predicate to that profile without investigating actual packing behavior. Physical display, actual selected decoder, mixed-profile TX packing and hook deployment remain unverified. No firmware or MT8163 Tools changes, no physical transmission. 
