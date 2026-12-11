# Clock tree, nominal CAN timing and TIM4 tick

Source: original MZD-RZ-05-0113-N12.upg reconstructed from Actions job 145308428072 using recover.mjs and whole_image_codec.mjs. Actual clang ARMv7-M / llvm-objdump disassembly of source-derived byte excerpts at 0x4824, 0x4634, 0x4474, 0x6C0, 0x700, 0x79C, 0x1FA4, 0xA30 and 0x4B04 was performed locally. Reopened matching N32G43x SDK RCC implementation and RCC/CAN headers in RT-Thread. All addresses are file offsets. No hardware observations.

## Normal startup clock tree

0x4FE6 calls initialization 0x4824, which resets clock configuration fields and calls 0x4634 at 0x4896. In 0x4634:
- enable HSE and check ready, with bounded initial wait; on HSE failure a separate fallback stores 4000000 in RAM 0x20000000.
- 0x4676 OR RCC_CFG with 0x400 (APB1 divide by 2).
- 0x467E mask 0xF7C0FFFF clears PLL source/multiplier fields.
- 0x4686 clears PLLHSIPRE bits 0..1.
- 0x468E..0x4698 set RCC_CFG bits 0x70000: HSE selected, HSE divide by 2, PLL multiplier encoding 1 = x3.
- enable PLL, wait ready, select SYSCLK source 3, wait for source status 3.
- 0x4474 clock calculation matches RCC_GetClocksFreqValue in N32 SDK, including PLL multiplier, prescaler tables and literal HSE half/full rates at 0x4550 (12000000) and 0x455C (24000000). Initial RCC_CFG mask 0xF8FFC000 at 0x48B0 clears AHB and APB prescaler fields before APB1 divide by 2 is applied.

Normal configured HSE 24 MHz /2 *3 = SYSCLK/HCLK 36 MHz; PCLK1 18 MHz, PCLK2 36 MHz. These are expected rates under successful normal initialization, not physical oscillator measurements or exact chip identification. Fallback behavior not fully traced.

## CAN nominal configuration (125 selector)

0x6F8 sets r1=5, 0x6FA r0=3. For default 125 selector, 0x718 sets r1=12 and 0x720 branches to 0x75E, stores BS1 encoding 12, BS2 encoding 3, SJW encoding 0, then prescaler 8 at 0x79C. Mode byte +2 zero. 0x2024..0x2040 constructs and writes CAN_BTR from these fields: expected BTR=0x003C0007.
BS1=13 TQ; BS2=4 TQ; SJW=1 TQ; total 18 TQ. 18 MHz/(8*18)=125000 bit/s. Sample point=(1+13)/18=77.777...%. Other selector branches not validated for their nominal bitrates.

0x7B0..0x7D6 sets filter structure using r5=0, r6=1 established at entry and preserved by ABI: ID/mask words all zero, bank0, mask mode, FIFO0, scale32 and enabled. N32G43x header confirms mask-mode 0 and 32-bit scale 1. Hardware filter thus accepts all identifiers under initial configuration, subject to later runtime reconfiguration and hardware state. Existing software dispatcher still restricts application processing. Physical MS-CAN availability of speed/RPM/cabin temperature remains unknown.

## Timer

0xA30 initializes peripheral 0x40000800 (TIM4), prescaler=359 and period=99. 0x4B5E..0x4B64 writes period to ARR (+0x2C) and prescaler to PSC (+0x28). With APB1 prescaler /2 and standard doubled timer clock, TIM4 input =36 MHz. Expected tick=36MHz/(360*100)=1000Hz (1ms). Prior eight divided thresholds 2,5,10,50,100,200,500,1000 correspond to ms under this normal clock configuration. Base event separate. Physical timing not measured and flags may coalesce. 200ms is an appropriate proposed interval for optional telemetry, not a guaranteed scheduler deadline.

USART1 uses PCLK2=36MHz in matching SDK. Initial baud 19200 8N1 implies ideal BRR=1875=0x753 (oversampling16); this is a calculated cross-check, not a readback of a live register.

## Limits and next steps

Reference: https://github.com/RT-Thread/rt-thread/tree/master/bsp/n32/n32gxx_lxx/libraries/N32G43x_Firmware_Library/n32g43x_std_periph_driver (src/n32g43x_rcc.c, inc/n32g43x_rcc.h, inc/n32g43x_can.h).
No modified firmware, no vehicle transmission, no flashing. No evidence of access to other physical buses. No bootloader or loader acceptance proof. Need actual passive captures and installed hardware identification before assigning vehicle signal semantics. Maintain stock UART traffic priority, do not equate timer tick to measured scheduler latency.
