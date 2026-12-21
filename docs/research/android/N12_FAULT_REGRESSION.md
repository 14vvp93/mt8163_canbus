# N12 fault regression
Add corrupted checksum followed by valid identity (NACK required), no identity, silence after start, out-of-range 24-bit offset, and loader error after first block. Existing normal, resume, wrong identity, early success, invalid block size and SHA tests retained. Fake transport only; no hardware or Android lifecycle coverage.
