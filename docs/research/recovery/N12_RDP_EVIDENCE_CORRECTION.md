# RDP evidence correction

Supersedes any blanket DMA restriction inference in N12_RDP_VENDOR_REVIEW.md. Vendor SRAM-boot restrictions do not establish identical behavior in every boot mode.

The pinned third-party README and FLASHING.md report a complete backup before protection removal: https://github.com/razziedazzel/mazda6-canbox-firmware/blob/17233a1e073b1f7e9e05caedfaeb0fd2ec31d441/docs/FLASHING.md

This is a reported result, not an independent reproduction on our V0112 unit. Existing SHA-pinned V0113 backup is not an exact V0112 backup. Probe v9 remains installed. No hardware tests, protection changes, flash writes or new CI qualification were performed. Recovery gate remains closed pending supported backup and restore qualification. CI cannot access the user's physical COM8.
