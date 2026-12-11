# Mixed FC extension host boundary

Static audit of AutoCAN JADX sources at 32e04318ae38b1c4191b2de2ddf3459a92d03cf3, following RAISE_TELEMETRY_UART_FRAMING_AUDIT.md. No hardware operations.

## Actual path

On MT8163 AutoCAN opens /dev/ttyS2 directly, not via McuService (CanService.openSerialPort). AnalyzeThread lines 5857–5884 sends unsigned bytes to PacketManager.unpack. PacketManager.unpackHead_FD_AND_FC lines 602–690 checks FC length or fixed FD length and SUM8; success calls onUnpackData(0,0,frame,length) for either prefix. CanService 5890–5904 forwards successful frames to worker message 1. Worker 770–788 invokes base decoder and conditionally atmosphere/AVM decoders. No command allowlist here. Mixed Mazda models 1870/1871/1873/1874/1891/1921/1979/1980/6481/6482/6756 select type 3 and 19200; 1876/1877 use old standard FD type 1. Actual installed model not verified.

ACK: PacketManager.NEED_ACK defaults true, but callback ack is zero for mixed frames and CanService.sendACK(byte) lines 5984–5987 returns immediately for zero. Therefore normal accepted mixed frames do not themselves generate ACK bytes through this path, irrespective of the flag. Other decoder effects are not excluded.

## FC framing enumeration

Reimplemented the exact decompiled five-state receive logic in isolated JavaScript. Tested FC for all 256 command bytes and payload sizes 1..60, 15,360 synthetic frames, zero framing failures. The 64-byte cap is from the Raise TX consumer, not the Android 255-byte frame array. Payload size zero (length byte 3) is a counterexample: case 2 reduces remaining to 1 without checking; case 3 decrements past 1. A valid key frame appended after the zero-payload frame was not delivered. This is an inference from JADX state logic, not execution of the installed app. Independent host parser accepts zero-payload frames; do not confuse its behavior with stock parser. Test-only ID DE with 8 bytes produces valid FC 0B DE DE 03 28 4D 72 97 BC E1 E5; appended key frame FC 04 12 12 28 also accepted. DE is not an allocated command. No transmitted frames.

## Semantic isolation remains unproven

Mazda_RaiseDataDecorder.ParseData 451–492 handles FC commands 12,29,32,40 hex. JADX explicitly warns about switch ordering and shows fall-through to FD handling; unknown FC therefore cannot be certified ignored. Util.checkDiff 320–335 compares from offset 2 to actual array length, ignoring its length parameter. Changing payloads can pass that guard. Optional additional decoders also receive packets. Verify DEX control flow and active auxiliary decoders before claiming stock compatibility.

## Proposed boundary

For coexistence, a host-side interception of a fully validated extension at CanService.onUnpackData before worker dispatch could prevent stock semantic handling. Require matching profile, prefix, command, length, version/signature, checksum and explicit negotiated mode; do not suppress any existing packet based on ID alone. This is a candidate architecture, not a patch or hook. The firmware stock TX helper routes only nine known codes to FC; arbitrary new ID does not automatically yield FC. Dedicated extension framing and exclusive ownership of the TX staging/queue must be verified before implementation. If AutoCAN is replaced later, independent service still needs exclusive ttyS2 access and rollback.

Example 8-byte payload: 12 wire bytes, 13 queue bytes, 60 wire bytes/s at 5 Hz (3.125% theoretical line budget at 19200 8N1). Actual spare capacity unmeasured. No ID allocated, no firmware/APK edits, no flashing or CAN transmission. Next: inspect actual DEX branch targets and auxiliary decoder selection, then prove RAM/queue placement and scheduler safety.
