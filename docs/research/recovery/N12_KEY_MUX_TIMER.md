# CAN/ADC key convergence and timer reachability

Baseline 74ed19a. Reconstructed all 21916 encoded archive bytes and 1524 initialized RAM bytes (433 compressed bytes consumed) using repository popcount/permutation and decompression. Locally assembled exact reconstructed excerpts and ran LLVM Thumb disassembly for 101C, 2DDC, 3DF4, 4324/437C and 47B4. Prior SHA-gated original anchors source; no new digest computed. All addresses below are file offsets unless stated otherwise.

## Independent inputs, shared output

CAN470 -> 29F4 -> 127C -> UART12 length1. Current/previous bytes 200003CB/CC. ADC selectors 4/10 -> 3DF4 -> 3D64 -> 47B4. Both ADC channels share current pair D1/D2 and previous pair D3/D4 at 200003D1..D4. Normal 101C path samples selector4 before selector10 (1036/103C); then 1046 tail calls 4324 with elapsed1. Mode bit7 skips ADC sampling but still calls 4324. Per-selector phase/countdown remain independent.

No source tag is present in UART12 length1. A CAN event with the same raw code as ADC still emits if CAN history changed. ADC selector10 can overwrite the shared pair after selector4. Release from one ADC channel clears the global pair even if the other is still held; second release can be suppressed as unchanged. These are static model consequences, not measured vehicle traces. The stock callback does not implement source ownership.

401/433 presence controls the conditional MODE route only when a changed ADC pair reaches 47B4. The pair comparison precedes gate checks. When gate is open, raw11 sets 28F data[4] bit3; release clears it only if previous raw11 and current raw0. If another ADC event replaces previous raw11 first, subsequent release may leave the bit set. This describes the isolated callback and its writes, not all other writers of the CAN record. Gate changes alone do not reset pair or replay event inside this routine. Our existing adapter's gate reset and host INFO priority are separate policies, not stock parity.

## Timer

4324 snapshots slot0 halfword at 200000F0. With nonzero count <= elapsed, clears count, loads callback pointer at F4 and invokes it; otherwise subtracts elapsed. Zero skips. Index loop branches on equality after increment from zero, so only one slot is processed. Reconstructed initial RAM F0..F7 = 00 00 00 00 FD 6A 00 08, confirming zero countdown and callback pointer 08006AFD -> 437C.

437C tests current D2; if zero returns. Otherwise writes D2=2, sends UART12 length2 [D1,02] at 4390, then tail branches 2DDC with index0. It does not update D3/D4 and does not consult INFO gate or CAN history. 2DDC reads halfword table 08007B38 (file 53B8 = 14 00) and writes indexed halfword to 200000F0. Reload is 20 ticks (nominal 200 ms if serviced every 10 ms).

Fresh halfword-aligned scan of decoded offsets 0080..53C7 for direct BL/B.W and narrow unconditional B to 2DDC,4324,437C gives only 1046 -> 4324 and 439A -> 2DDC. Aligned pointer scan of code and initialized RAM gives only F4 -> 437C. Aligned literals referring to F0..F8: 2DF0 and 4378 = F0, 49B0 = F8. No direct arming path recovered, and initial slot is zero. Computed/indirect accesses, aliasing and runtime mutation are not excluded. The timer must not be automatically started by a key press in our model. Explicit nonzero fixture state tests expiry/rearm only. ADC marker2 repeats are independent of this timer.

## Model and tests

n12_key_mux.h implements an isolated semantic composition with independent CAN history, shared ADC current/previous pair, per-selector ADC state, control byte and dormant timer. Caller supplies gate/inhibit and elapsed; calls must be ordered as in stock for normal scheduler parity. Tests cover simultaneous ADC presses, shared release, same raw CAN+ADC, unchanged pair across gate changes, isolated sticky bit, timer expiry/rearm, current versus previous marker, and no automatic arming. Existing adapter and host policies unchanged; no physical I/O. Check new CI. Next: resolve any derived F0 writer with the full-analysis reference ledger and decide explicit source arbitration policy for our firmware rather than silently copying stock collisions.
