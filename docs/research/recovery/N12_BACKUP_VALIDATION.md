# Read-only full backup validation

Baseline a0ddbb1; offline #94 passed. New CLI reads two 128 KiB binary dumps and the exact SHA256-pinned original Mazda UPG. Compares decoded application payload at offsets 2800..7D1C (exclusive), compares both entire reads, hashes all four regions, flags uniform zero/FF regions, and checks 64 journal slots using recovered markers and additive sum. Highest valid slot follows recovered descending scan; not a chronological guarantee. Slot32 overlaps service marker address. No output image, no serial access, no write operations.

A candidate report requires identical reads, exact original application match, and nonblank pre-application region. This is deliberately strict for this reference revision; a legitimate different installed revision may fail. Matching reads do not prove independent acquisition, correct address mapping, bootloader validity, MCU capacity or restoration. Journal validity is diagnostic, not a gate. The CLI cannot confirm backup provenance or unlock/restore capability. Store dumps locally, not in Git. Tests use synthetic bytes only; real full dump absent. New CI pending.

Usage: node tools/reverse/verify_backup.mjs local/read1.bin local/read2.bin local/original.upg

Next: qualify physical board and read-only acquisition; no firmware deployment.
