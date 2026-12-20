# N12 revision evidence

[Reference](https://github.com/razziedazzel/mazda6-canbox-firmware/tree/17233a1e073b1f7e9e05caedfaeb0fd2ec31d441/stock-backup)
and [hardware notes](https://github.com/razziedazzel/mazda6-canbox-firmware/blob/17233a1e073b1f7e9e05caedfaeb0fd2ec31d441/docs/HARDWARE.md).

Local comparison of the full 131072-byte image (SHA-256
7bcba9bae9c3d0adfd806d4c6a104c510f9179e56b891ad8d7e08fcd4e92bc0a)
confirmed exact equality to the separate loader and app followed by
99044 FF bytes. The loader version starts at file offset 0x1001.
The application identifier MZD-RZ-05-0113-N12 appears twice:

| Full image offset | Application offset | Following byte |
|---|---|---|
| 0x4001 | 0x1801 | 00 |
| 0x7B74 | 0x5374 | F2 |

The offline test independently checks both positions in the archived UPG
payload, including the count of all matching numeric revision tags.
These offsets describe the pinned V0113 only. No plain ASCII 0112 occurs
in this full image. A matching tag alone cannot establish compatibility.

The reference reports DBG_ID 0x31244317 and DPIDR 0x2BA01477.
Our historical DPIDR matches, but the same SWD identifier can occur on
other devices. No raw target DBG_ID was available in the reviewed log.
The installed V0112 remains a historical report. Neither an identical
loader nor PCB revision has been verified. No installation is qualified.
