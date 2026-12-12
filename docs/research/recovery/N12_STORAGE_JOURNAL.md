# Persistent storage and application reset evidence

Full analysis #10 (48894568157) and regression #35 (48894567065) passed. Artifact 16579813082. Source exact original fixture. Run10 disassembly of storage routines archived separately. No device operations.

## Record journal

3744 compares four bytes with RAM 20001175; on difference copies them to that address and increments byte at 20001174. If incremented index >=64 it resets to zero and calls range erase with base 0801F000 and length 1000h. Range erase 37A4 advances in 800h units. Therefore software erase range is [0801F000,08020000), not proof of physical page size independent of chip documentation. 3780 forms base + index*64. 3792 passes 13 words (52 bytes) to write routine. The slot stride is 64 bytes, not 64 bytes of programmed data. RAM record at 20001170 has start marker 5A5A5A5A at +0, index +4, four compared bytes +5..8, end marker A5A5A5A5 at +2C, sum of first 48 bytes at +30. Other fields unknown. 36E0 sums unsigned bytes into a word. 37DC scans from index64 down to1, reading from literal 0801EFC0 + index*64, i.e. slots63..0. Validates both markers and sum. Returns first valid record in descending address order; not a timestamp-based scan. 36F8 initializes RAM record if scan fails; initializes index64, then routes through save-if-changed. Whether first save occurs depends on comparison.

## Overlap and recovery gate

0801F800 is within the journal erase range and equals slot32 base. Application reset path 0F58 and service 3D1C refer to this address. Do not assume it is an independent partition. Preserve entire [0801F000,08020000) and existing loader. Actual storage contents, boot flag lifecycle, power-loss behavior and loader acceptance not demonstrated. The application references at least the upper part of a 128KiB flash address window; exact capacity remains unconfirmed. No deployment permitted from this evidence alone.

Next CI exports all candidate high-flash literal references, storage call sites and selected reset/initialization excerpts, with exact assertions on the recovered literal values. No runtime changes.
