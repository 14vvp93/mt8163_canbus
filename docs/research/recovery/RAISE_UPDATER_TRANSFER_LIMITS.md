# Raise updater transfer limits and failure boundary

Baseline 0b03a93; offline regression 50176573004 passed. Reopened the original AutoCanUpgrade APK 886091 bytes, SHA256 86ab50bd0752ed3b19ffa65d2afb809b4fc5305e0b5e2dd91ecd26e590cd40da. Actual DEX inspection repeated, extending prior flow audit with length arithmetic and failure paths. No APK execution or adapter traffic.

## Host address capacity

- CanUpdateData.EnterUpdateMode at 37B14 units 3A..41: File.length() returns long, cast to Java int, allocate byte array. Units 43..45 allocate separate 4096-byte read buffer. No 16-bit file-size cap in this path. Memory allocation, file errors and signed-int conversion still constrain it; not a practical guarantee of any maximum.
- CanRaiseUpdate.parseData at 35678 units 148..15A reads unsigned count and unsigned three-byte big-endian source-file offset; no 16-bit narrowing. The offset field can represent starts 0..FFFFFF (16 MiB address window, not loader application size).
- Both genuine original Mazda (21916 byte container) and VW (95996 byte container) fit this host arithmetic. A request offset above FFFF is representable without truncation, corroborating the earlier cross-image comparison. This is not a real transfer test or proof that Mazda loader requests those addresses.
- The response at 3557C units 22..24 allocates N+8 bytes; units 30..34 convert N+4 to a byte. Therefore N in 252..255 wraps the length field. 251 is only the maximum without arithmetic overflow, not a proven device-supported block size. Actual loader-selected count remains unknown. The receiver constructor 381E8 sets MaxFRAMECOUNT=200 for incoming decoding; do not confuse that with an outgoing block limit. No new frame bytes or raw commands generated.

## Failure behavior

- In the reviewed outgoing method, the direct path at units 51..58 uses System.arraycopy with requested source offset and count. No explicit range check or error response before copying in that method. Java array bounds can still throw; exact caller-level exception handling not established. 
- startCanUpdate 35CA8 units C..11 invokes EnterUpdateMode and immediately reads the handler without move-result or a conditional success check. Thus the returned boolean is ignored there; a failed load does not itself stop scheduling the initial exchange. An exception escaping the call may behave differently. This is an additional reason not to use the update confirmation to test discovery, even with a missing or malformed file.
- The 64 KiB issue is not a demonstrated Android-host limit. Actual Mazda bootloader address checks, tag semantics, physical flash and recovery remain unresolved. Do not try foreign firmware or a deliberately malformed transfer.

## Reproducibility

`python3 tools/reverse/audit_updater_limits.py --self-test original.apk` verifies nine SHA-bound DEX instruction anchors, reports arithmetic only, and checks all 256 count values plus nine synthetic single-anchor mutation cases. Exact APK pass completed locally. CI runs --self-test without distributing the original APK. No production Android implementation, new firmware, hardware operation or installation image.

## Next device evidence

Offline analysis has exhausted this host-side prerequisite. From existing root Termux shell, getprop ro.build.product, settings get system hcnhw/can_type_settings, ls -l /dev/ttyMT1 /dev/ttyS2 and filtered existing logcat output can establish actual selected manufacturer and serial initialization before considering further recovery work. Do not open either device node, confirm an update, modify system settings, or claim these observations alone qualify restoration. Full backup/independent recovery remain required.
