 # Mazda BK trip core

Portable C11 core extracted from 0.1.6. Zero-initialize mtf_service; call mtf_service_input between groups and mtf_service_step frequently with monotonic milliseconds. TX callback returns true only after acknowledged transmission. The caller owns mailbox cancellation after abandoned groups, and must schedule 0x50C (11 02 00, 620 ms, 20 ms retry) between groups, as in minimal_trip/runtime.c. Do not duplicate radio frames in integration. ADC, UART, IAP and watchdog are outside this core. DIS startup and all command timings retained. Existing tests compile against this same implementation. Vehicle validation pending.

MODE entry threshold: 1500 ms (0.1.8); NEXT/PREV: 700 ms.
