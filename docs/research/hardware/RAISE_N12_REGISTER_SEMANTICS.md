# Candidate N32 register semantics audit

Source: RT-Thread/rt-thread master, bsp/n32/n32gxx_lxx/libraries/N32G43x_Firmware_Library/n32g43x_std_periph_driver/src/.

- CAN_OperatingModeReq clears SLPRQ and sets INIRQ when entering init; clears both when leaving. Candidate adapter must check sleep as well as init acknowledgment.
- CAN_FIFORelease uses RFF0 |= RFFOM0; CAN_ClearFlag writes the selected flag directly to RFF0. The existing runtime direct release write avoids replaying unrelated flag bits. Exact RFFOM0 mask and silicon W1C behavior still require header/manual verification.
- USART_ConfigInt is the reference for TXE enable register selection. Exact field mask and status/data error clearing still require verification.
- TIM_ClearFlag and TIM_ClrIntPendingBit are the reference for timer flag clearing; exact write expression still to be checked.

CI: passive startup run 47885753216 success; atomic counters and TXE tests runs 47885929890 and 47885929917 success. These are host mocks and Cortex-M4 runtime compilation, not physical verification.

No new concrete MMIO adapter in this pass. Keep board isolation and bounded startup policy. Exact MCU, pin mux, clock/reset and recovery remain unresolved.
