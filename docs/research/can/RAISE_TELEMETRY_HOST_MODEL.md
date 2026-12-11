# Passive telemetry host model

Source constraints: RAISE_CAN_RX_PIPELINE.md, RAISE_UART_QUEUE_CAPACITY.md, RAISE_SCHEDULER_AND_QUEUE_AUDIT.md, RAISE_CLOCK_CAN_TIMING_VERIFIED.md, reopened before implementation. The model runs on a host only and does not access devices or emit UART/CAN frames.

## Prototype
firmware/telemetry_host_model.mjs: parses the documented 20-byte receive record, rejects extended/remote frames and invalid lengths, caches three synthetic 16-bit values, aggregates eight payload bytes (validity bitmap, sequence, three big-endian values). Synthetic IDs 0x700..702 are test fixtures only, not Mazda signal assignments. 200ms minimum interval, 1000ms freshness cutoff, skip when modeled UART queue nonempty or stock work pending, no retry burst. Assumes 12-byte eventual wire frame, 13-byte ring record, but no command ID or wire encoder implemented. No CAN transmission.

## Executed tests
Initial model commit 94a740e: 10178 assertions passed. Found theoretical stale-cache revival after a full 32-bit millisecond timer wrap; revised model clears expired samples even during congestion. Added five regression assertions; commit 2f49146 passes 10183 assertions. The fix assumes the model receives offer calls regularly (not a full 2^32ms absence). A production timebase and suspend/resume semantics remain to be designed.

One-hour deterministic load: 18000 opportunities, 9600 accepted, 8400 skipped, 115200 assumed on-wire bytes. No measured bus traffic. Additional randomized comparison against a separate reference state model, 100000 synthetic inputs, 300000 assertions, seed 0x4d5a4435, 4669 successful offers; executed on both original and revised implementation. The randomized harness was executed in the tool session, not checked in. Deterministic test harness included in source; run with Node as noted in file.

## Limits
No physical signal decoding confirmed, no actual UART queue or interrupt timing emulated, no target binary or firmware patch. Model checks stockPending and empty queue at offer time; cannot establish that a new stock frame arriving later is not delayed by an optional in-flight frame. Worst nominal serialization of proposed frame is 6.25ms, additional processing overhead unknown. Need validate this delay, command allocation in AutoCAN, actual timebase and RAM budget, physical signals, and bootloader behavior before selecting any firmware modifications. No original firmware or MT8163 Tools changes.
