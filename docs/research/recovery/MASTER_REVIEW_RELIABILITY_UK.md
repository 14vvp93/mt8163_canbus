# Надійність CAN runtime — 12 документів
- [Endurance](N12_BK_ENDURANCE.md): 256 sessions,512000 scheduler calls, invalid ADC>4095 cannot refresh, synthetic overflow and wrap.
- [Lifecycle loss](N12_BK_LIFECYCLE_LOSS.md): 86 combined fault cases; preflight all entries before retry, discard unpublished output, preserve published TX, invalidate snapshot and partial RX.
- [Long session](N12_BK_LONG_SESSION.md): half-range expiry prevents stale resurrection, climate2000 ticks, clock60000, CAN cursor2000; neutral rearm after gesture expiry; 512 masks,670767 integrated checks, BSS1408/text12002/step88 historical object.
- [Load](N12_CORE_LOAD_AUDIT.md):10000 steps,40000 CAN/160000 UART/20000 ADC synthetic, combined fault preflight; not throughput measurement.
- [Deferral](N12_SCHEDULER_DEFERRAL.md): RX proceeds under retained TX, one ADC/channel/tick, optional event timeout zero disabled, no catchup.
- [Freshness](N12_SCHEDULER_FRESHNESS.md): session generation resets cadence, base timestamp and ADC tick checks, half-range contract; later combined fault policy supersedes ordering.
- [Stock service](N12_STOCK_SERVICE_MODEL.md): initial selector2 at20000504, zero previous records, events4F56/4F68/4F8C; UART31/40/41/29/32/33; 3F0 request only, 105C branch unresolved, max7 messages.
- [Stock state](N12_STOCK_STATE_MODEL.md): shared UART40 for400/433/43E, 39E fallback before433, 400 D4 mask3F local/1F UART,393216 status cases; historical safe DLC restrictions.
- [Remaining state](N12_STOCK_STATE_REMAINING.md):15 dispatch IDs represented,086 modulo65536(7744-10*raw), selector1 subtract8192 only above threshold, physical units unknown;2A0 FE sentinel;131072 cases.
- [Batch stack](N12_UART_BATCH_STACK.md):98->14 byte scratch, validate capacity before single publish,65536 cases; no measured latency.
- [Root UART](N12_UART_TRANSPORT.md): TIOCEXCL, proc fd checks, termios restore normal EOF; historical unpackaged helper, timeout/SELinux pending.
- [Key silence](N12_RESOURCE_KEY_SILENCE.md): optional timeout zero disabled, global fault not guaranteed release, explicit rearm, no calibrated cadence.
Historical offline evidence only. No new firmware, physical tests or CI execution. Full audit incomplete.