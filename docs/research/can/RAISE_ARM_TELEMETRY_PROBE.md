# Standalone ARM telemetry probe

Inputs reopened: RAISE_MS_CAN_TELEMETRY_CROSSCHECK.md, RAISE_CAN_RX_PIPELINE.md, RAISE_UART_QUEUE_CAPACITY.md. New isolated C code in firmware/arm_probe/telemetry_probe.c and test_probe.c. No original application modification or device interfaces.

Uses recovered 20-byte RX record: standard ID little-endian +0, IDE +8, RTR +9, DLC +10, data +11. Candidate IDs 201/420/265 with exact assumed DLC 8/8/2 from community research. Rejects extended/remote, malformed lengths and all other IDs. Three separate latest-raw-data samples, each eight bytes plus presence flag; 27-byte state. 201 raw accessor exposes BE words at data offsets 0 and 4, no scaling or physical semantics asserted. The DLC and field layouts are candidate assumptions, not confirmed on target. Presence flag means received since reset, NOT freshness; expiration and timestamp policy not implemented here.

## Executed build and tests

Local Clang 17.0.0. In firmware/arm_probe:
```sh
clang -std=c11 -Wall -Wextra -Werror -O2 -fsanitize=address,undefined test_probe.c -o test_probe
./test_probe
clang -target armv7m-none-eabi -mcpu=cortex-m3 -mthumb -mno-unaligned-access -Oz -ffreestanding -fno-builtin -fstack-usage -Wall -Wextra -Werror -c telemetry_probe.c -o telemetry_probe.o
llvm-objdump -d --triple=thumbv7m-none-eabi telemetry_probe.o
readelf -SW telemetry_probe.o
readelf -sW telemetry_probe.o
cat telemetry_probe.su
```

Result: checks=262252 accepted=3 state_bytes=27. Exhaustive 2048 IDs x16 DLC x4 IDE/RTR combinations =131072 synthetic records, only three expected configurations accepted. Checks also cover rejection without state modification, separate slot updates, zero padding, short/oversize records, nonzero high standard-ID bytes, raw extraction and reset. No ASan/UBSan diagnostics.

Initial ARM object .text=198 bytes but compiler emitted halfword loads from byte arrays. Recompiled with -mno-unaligned-access: final .text=210 bytes (reset 42, observe 136, raw accessor 32); .ARM.exidx=24 bytes; stack usage 16/24/0 bytes respectively. No undefined external function symbol, no external call in disassembly. Caller-provided state 27 bytes and typed output array requires normal uint16_t alignment. Actual code uses byte loads for input/cache. Final local source SHA256 ab594920bebf90855e3fe34d8f8ed59a844b9a6a4f24540186e8da80e6e5fec0; test SHA256 a7f997a0b8760e1033b8614d78ae211eed9ced4b44c6bf4a9b1dbc693ad36c5b; final ARM object SHA256 c431b18d38d0c62dbe5ad8645c9f0d6bfd4f16afb18bc015a11db21d191fa401. Object is relocatable, not linked or a flashable image. Stack figures exclude caller/interrupt context. Cortex-M3 is a conservative ARMv7-M compilation target, not exact chip identification.

## Limitations

Host C code executed, ARM object only cross-compiled/disassembled, not executed: no QEMU/Unicorn available locally. No firmware hook, UART transport, linker layout, timer integration, bootloader validation, or flash/RAM allocation attempted. Not a production telemetry service. No live CAN, no flashing, no AutoCAN or MT8163 Tools changes. Next validate ARM execution and actual capture before integrating any target code. 
