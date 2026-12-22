# Ревізія runtime CAN, ADC, UART — 13 документів
- [Adapter](N12_ADAPTER_MODEL.md): qualified base A1, ordered CAN, loss clears protocol/ADC/display history retains text; ADC priority proposed not stock.
- [ADC model](N12_ADC_KEYS_MODEL.md): selectors4/10, 8192 classifications; marker1 tick5, phase2 tick15, marker2 tick115 repeat10; replacement next stable sample; callback not UART repeat.
- [ADC state](N12_ADC_KEY_STATE.md): nine tables, **39 callback pointers** (7*4+7+4), corrects earlier 43. Selector4 bins 3087..4095 idle,2464..3086 raw16,1823..2463 11,1219..1822 12,752..1218 13,380..751 14,112..379 15,0..111 idle. Selector10 bins3495..4095 idle,2813..3494 31,1932..2812 30,713..1931 08,0..712 idle. Assumed12bit; no voltage/pin proof. Nominal10ms sampling.
- [Key routing](N12_BK_KEY_ROUTING_REGRESSION.md): 470 raw00/30/31/08, ADC4 raw11..16, CF&&!D0 MODE route; old DLC4 restriction superseded by short401 audit. 240 conversions each, no duplicate press; level policy differs from stock.
- [Ring](N12_CAN_RING_COPY.md): SPSC direct unpublished slot, borrowed consumer, invalid IDE/RTR/DLC rejected,131072 combinations, stack56 vs144 B, BSS1232; not total stack.
- [FIFO](N12_FIFO_UART_COMPLETION.md): FOVR0 bit4 observed loss episode, FULL alone not loss; UART empty ring AND TC bit6, TXE insufficient; W1C physical unverified.
- [Scheduler](N12_FOREGROUND_SCHEDULER.md): 4 CAN/16 UART bytes, max1 request, one sample/channel and event, CAN backlog can starve LCD; coalescing no catchup, proposed.
- [Key policy](N12_KEY_SOURCE_POLICY.md): explicit CAN470/ADC4/ADC10 mask, merge duplicates, release then handoff, priority CAN/ADC4/ADC10; 2304 overlap cases; no inferred source, gate closure cancels held MODE until release.
- [Snapshot](N12_LCD_SNAPSHOT_STORAGE.md): direct output,6656 shared implementation comparisons, independent110000 tick regression; step176 vs256 B, text9006 vs9398 B historical.
- [Lifecycle](N12_LIFECYCLE.md): STOPPED/SYNC/RUN/FAULT or DRAIN/STOPPED; explicit boundary, TC drain, no forced truncation.
- [Events](N12_LIFECYCLE_EVENTS.md): RUN gates, UART gap LINK fault proposed, drain WAIT/IDLE/EXPIRED no reset authorization.
- [CAN model](N12_STOCK_CAN_MODEL.md): 445 UART33 then32,3F3 staging31,482/48B preserve bits;65536/327680 cases, not binary differential.
- [UART model](N12_STOCK_UART_MODEL.md): mode1 2E complement, mode2 FC/FD, special28 fixed; explicit profile, <=60 payload,62464 cases, zero length model only.
Historical offline models, no new physical tests or firmware changes. Full audit incomplete.