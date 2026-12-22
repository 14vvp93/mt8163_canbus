# V101 DIS startup experiment

Restore V100 protocol baseline, except SimpleSoft idle outside menu A0 and cold-start 28F 80 00 00 00 20 00 00 00 followed by A0 after 212 ms, before LCD groups. Both frames require TX success. No DIS ON text or unknown IDs. The 212 ms delay is an experimental choice, not established OEM timing. Hardware and bootloader unchanged. Physical efficacy unverified.
