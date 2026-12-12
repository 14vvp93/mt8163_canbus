# UART batch staging and compiler stack baseline

Baseline 5aad98f, offline #100 run 48965037944 job 150602765016 passed. Target object BSS 1232 bytes, scheduler text 9382 bytes. Stack report (static frame sizes, bytes): step 256, life_rx 32, life_adc 128, life_event 288, rec_service 24, stock_batch_enqueue 144, climate_a1 0, stock_445 28. These are not measured high-water or WCET; external calls and interrupt nesting are excluded.

Replace 98-byte temporary batch buffer with 14-byte single-frame scratch. Validate mode, all lengths and aggregate ring capacity before writing unpublished free slots, then publish one release-store and enable TXE once. Preserve framing encoder and caller IRQ ownership. No queue publication or TXE change on rejected batch. Expected local array reduction 84 bytes, not a measured compiler stack reduction yet. Expanded tests cover 65,536 combinations of mode/flag, ring start and occupancy, with mixed special/regular/zero-length frames, compare exact bytes with old encoder, and verify failure preserves published bytes and head. Existing full batch, invalid length and RX gap tests retained.

No measured interrupt latency improvement: two validation/encoding passes remain bounded; physical critical-section duration must be measured. No hardware activity or deployment. New CI pending; compare compiler stack and object sizes after success.
