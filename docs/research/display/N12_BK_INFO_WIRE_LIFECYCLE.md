# BK short INFO: owner APK, stock LCD writer and 401 lifecycle

2026-12-21. Research only; no APK, firmware, CAN/UART transmission or deployment. Baseline e5c0404e51c8e7b3b6caf4579c545fd1327f12fb: both [offline regression](https://github.com/14vvp93/mt8163_canbus/actions/runs/50838752859) and [AVR analysis](https://github.com/14vvp93/mt8163_canbus/actions/runs/50838753066) succeeded. [Global LCD reference](MAZDA3_BK_LCD_GLOBAL_RESEARCH.md) corrected the interpretation of the owner's 2000 ms clock rounding. This pass checks the **owner's actual AutoCan APK**, not a new decoder or opcode.

## 1. Exact original owner AutoCan INFO bytes

Pinned owner APK 1.0.1.20260206 SHA256 2cbf0c096d4d93d12d2adb45bf39032c4bd0ff1a64a141b238d9d20d38f85f82, archived commit [3fffa8c0](https://github.com/14vvp93/public_worker/tree/3fffa8c04c57ece5e46fdacd65f1ab88a3a540c4/artifacts/OwnerAutoCan/jadx/autocan). Reopened [Mazda_RaiseDataDecorder.java lines 408–440](https://github.com/14vvp93/public_worker/blob/3fffa8c04c57ece5e46fdacd65f1ab88a3a540c4/artifacts/OwnerAutoCan/jadx/autocan/raise/Mazda/Mazda_RaiseDataDecorder.java#L408-L440). This is the same decoder class accepted by the existing test hook, not just the old Mazda decoder. Stock virtual button is explicitly named INFO. Its touch handler produces body LEN=05 CMD=06 P0=00 P1=80 on ACTION_DOWN, P1=00 on ACTION_UP. No repeat loop in this class, and no explicit ACTION_CANCEL there. Original two-edge body matches our first trial exactly.

| Untimed source observation | Body prior to PacketManager |
|---|---|
| Native INFO touch down | 05 06 00 80 |
| Native INFO touch up | 05 06 00 00 |
| Rejected MD IN trial | 05 06 02 80 |

The original user observation of hour rounding on long hold independently matches factory INFO/SET behavior. Native button command identity is now source-verified on the active decoder class, not a guess from an external CAN map. Current test implementation [AutoCanInfo.java](../../../android/app/src/main/java/n12/mazda/canbus/AutoCanInfo.java) still contains the rejected MD IN payload; do not recommend testing it again. No source or APK change authorized in this batch.

[Owner CanService.java lines 2753–2784](https://github.com/14vvp93/public_worker/blob/3fffa8c04c57ece5e46fdacd65f1ab88a3a540c4/artifacts/OwnerAutoCan/jadx/autocan/service/CanService.java#L2753-L2784) selects Mazda_RaiseDataDecorder, packet type 3, 19200 for multiple model IDs, including 1874. The decoder's lines 803–817 use Menu_Ctrl specifically for model 1874, and 897–916 route control-car menu to VirtualButtonFragment. This suggests a native INFO UI may be available; do not change selected model to access it. The actual installed model ID remains unconfirmed. A native direct short tap in ON would provide an independent discriminating test if that menu is already present.

## 2. What 401 does and does not do

Reopened [full reverse CI 50821334577 logs](https://github.com/14vvp93/mt8163_canbus/actions/runs/50821334577) (SHA-pinned V0113). CAN 401 callback 08004F60 writes 1 at 200003CF before reading any data field; independently maps zero-based byte3 bit1 to 200000ED bit6. Short classic CAN records are zero-padded in the foreground dispatcher before callback. The archived 2005 hatchback raw captures contain 3535 DLC1 records with constant payload 10 hex (see [capture audit](../can/RAISE_BK_FULL_PUBLIC_CAPTURE_AUDIT.md) and [direct raw file](https://she-devel.com/Mazda3_raw_CAN_monitor.txt)). That is a normal periodic presence source in that log, not evidence of an INFO acknowledgment. It also demonstrates why comparing only BL values 00/04/20/24 is unsound for BK. The BL sheet reports 30 ms and page/press-state interpretations only for BL; no timestamped BK cadence in the 2005 log. No injected 401 response is warranted.

[Owner V0112 backup audit](../recovery/N12_OWNER_V0112_BACKUP.md) confirms the 401 dispatch address and byte-identical 401 callback interval in the original owner V0112 and reference V0113. User subsequently reported an updated firmware trial; current installed build is not assumed to be byte-identical to either. Stock 401 sets a presence latch, not a freshness timer; fresh-401 timeout is candidate policy. Its DLC1 payload value is not tested to authorize UART06 INFO. Absence of 401 at startup can prevent the gated path; arrival after a press does not by itself set D4 bit3. No evidence that 401 is a mandatory per-press reply.

## 3. Writer truth table and nominal visibility

Stock UART06 at 080055E0 first sets/clears D4 bit3 from P0 bit6 and D7 bit4 from the same bit; at 080056A4..080056E6 P1 bit7 overrides D4 bit3 only if seen401. P1 also updates local five-mode counter once per new press, regardless of the gate; that local counter is used by the separate SPI segment renderer, not proof of vehicle receiver movement. For ordinary two-payload-byte body the final specific bit equation is:

D4.bit3 = seen401 ? (P1 & 80)!=0 : (P0 & 40)!=0.

The other unrelated D4 bits are preserved except bit4 (P0 bit5); P0 bit1 controls D0 MD IN. Thus 00 80 is the original native press, but with no 401 presence its output bit3 is clear. 40 00 is not a universal alternate (overridden when gate set and adds D7 bit4). 02 80 lights an unrelated MD IN icon. The 26 writer independently changes D4 bits3/4 from P0; the ADC route also writes D4 bit3 but is gated by seen401 and NOT seen433. The public log has both 401 and 433, supporting why the native analog MODE route is disabled by design on that sample. The host and ADC routes are different.

The 28F stock cold D4=00 versus 20/A0 in external working examples is a genuine discrepancy in initial templates. Stock 06/26 recoverable writers do not set 20 or 80; exact runtime full state and other potential writers remain open. Do not conclude these bits are a required enable or add them blindly; native commands in current app do not directly address them. 28F nominal cycle 100 ms, 200 ms hold should span two opportunities absent jitter/interference; a 100 ms hold has little boundary margin. Actual enqueue, CAN arbitration and receiver observations are unmeasured. Press enqueue success in AutoCAN is not CAN delivery.

## 4. Competing host writes, and a new bounded audit

The owner decoder's lines 920–948 generate 4-byte LEN05 CMD06 clock-adjustment bodies with P1=00. These can clear INFO when they arrive during a pulse. Its lines 951–974,1015–1032,1069–1076 show radio/media callbacks call send0x06 on stereo state change only, with three-byte body LEN04 CMD06 P0=(stereo<<2), *no P1*. Actual handler reads payload[1] without checking length. The RX queue consumer supplies a persistent output record; the original CAN short-record zero-padding cannot be assumed for UART. Need inspect UART dequeue and dispatch to determine what absent P1 means; do not assume the frame zero-extends, or claim this is the physical failure. Decoder text updates are CMD07 and not proven to overwrite bit3; competing text and INFO control still require time correlation. No generic periodic 06 cadence established. Existing test AutoCanInfo.capture ignores LEN04 due to length<4, caches full bodies and never reads that cache in pulse; logs press accepted/release scheduled rather than actual CAN state. Its fixed release (all zeroes) can clear unrelated flag fields. Preserve unknown baseline only when qualified; do not merge stale, active or invalid stock values.

Extended existing CI reverse report only with targeted UART RX dispatcher/queue/output-record disassembly and 06 caller context. No new firmware behavior, no new command. Report must distinguish bytes absent, retained, zero, or unproven. Use previous tested scheduler/queue evidence instead of redoing global audits.

## 5. Discriminating diagnosis, no blind repeats

1. Verify whether earlier short taps were ON or only ACC. Factory manual requires ON for trip page change; clock can round without proving ON/DIS state. Owner's SimpleSoft works with installed LCD, so support is established in that configuration.
2. If native AutoCAN INFO menu exists already: one normal short tap with ignition ON, parked, media/source stable. Do not change vehicle profile or repeat long hold. Compare present display page. If native works then use original sender/lifecycle, not new CAN constants.
3. If native also fails or is absent: passive host timeline of CMD06 (including LEN04), CMD26, CMD07 and actual elapsed press/release. If no competing host write, prioritize downstream 28F high/low plus 401, 285,400,290/291/292, matched to display observations. No fake 401.
4. Only with separate authorization, correct test-only APK back to native INFO and record timing/competing frames; no firmware change. Native tap finding removes reason to try other icon bytes. If actual observed 28F high-low correct on ON and still no movement, compare working SimpleSoft complete control/text state and DIS readiness. Retain unknown receiver state instead of assuming a local counter equals page.

This pass does not identify a guaranteed short switching fix; the missing evidence is a known-good/failed physical timeline and ignition condition.
