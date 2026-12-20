# V0113 package 7 checkpoint

Baseline `3ea74c89c54a4b4750961e59d57a75c3c230c450`; integration run [50645063099](https://github.com/14vvp93/mt8163_canbus/actions/runs/50645063099) PASS. Previous offline regression and public replay passed at `7f59ad2`.

- Six candidate hooks, two Flash segments (4064 + 16 bytes), 4051 changed bytes, six candidate 2048-byte pages restored exactly in simulation.
- Simulated full image SHA256 `f0aba2caa639d4a0018d6b57e8c6ff0704194d126f2e238899c4053bf11959c9`.
- One self-consistent UPG header candidate; independent IAP decoder validates transformed checksum, masked identity, payload length, sum and every 64-byte payload chunk. Unused normalized header bytes contribute zero. No export.
- UART session and autonomous INFO remain deliberately disabled; reduced linked size is not proof of full active feature fit. Telemetry candidate interval 100 ticks, stock queue priority. INFO pending capacity one, neutral interval 200 ticks; physical timing unqualified.

## Remaining gates

1. Confirm RAM ownership, stack and timing with active features, physical key mapping and CAN TX delivery.
2. Confirm MCU UART transport and live qualification, stock command compatibility, loader selector 02 versus host 08.
3. Qualify physical recovery from owner V0112 backup before first update; simulated page rollback is not physical recovery. Stock IAP erases the application and has known failure-propagation limitations.
4. Diagnostics/Termux deferred at owner's request.

Deployment remains blocked. No flashable BIN/UPG or hardware commands. All current work through GitHub and Actions.
