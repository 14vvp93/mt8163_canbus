# Minimal Trip V002 hardware alignment

V001 accepted by IAP, but LCD remained blank and buttons produced no visible reaction after ACC cycle. Root cause not established.

Reference audit: https://github.com/14vvp93/mt8163_canbus/actions/runs/51155970487

- CAN init 0x08004724: flags from caller 0x08002DCC yield MCTRL mask FC/value 14; handshake bound 65535. Commit 8cbfb602.
- PLLHSIPRE RCC+40 low two bits cleared per 0x08006E04. Commit c4cf2ee.
- APB2 enable mask 5 per 0x08002DD4; direct active CAN init; ADC failure no longer stops LCD service. Commit 689d4cf. ADC failure handling is a deliberate divergence from stock.

Remaining: exact GPIO init helper, CAN reset and interrupt/filter dependencies, startup and clock reset sequence, physical validation. Existing SysTick retained; not an exact stock TIM4 port. Do not treat this partial alignment as a qualified release. No new vehicle test requested until remaining audit and CI complete.
