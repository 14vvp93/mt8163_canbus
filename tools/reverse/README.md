# Offline reverse engineering

Original UPG files, APKs, logs and reconstructed sparse bytes are intentionally not duplicated. Refer to [the pinned evidence archive](https://github.com/14vvp93/public_worker/tree/8794b5ec1453aa452e69715e7d7fa41903d7782c/artifacts/AutoCan/research) and [the migration manifest](../../docs/MIGRATION.md) for source paths. Store any downloaded fixtures in ignored `local/`, not in Git.

- `audit_upg.mjs`: read-only audit of an original UPG file.
- `whole_image_codec.mjs`, `verify_header.mjs`, `recover.mjs`: recovered codec and header checks.
- `disassemble_sparse.py`: offline disassembly, given the original sparse-image JSON and ranges.
- `test_*.mjs`: research checks, some require archival input logs; they are not part of the fixture-free regression script.

Example: `node tools/reverse/audit_upg.mjs local/original.upg`.

No loader acceptance, flashability or recovery is implied by a codec roundtrip. No installation images may be generated without the recovery gate and explicit authorization.

- `inventory_image.mjs`: SHA256-gated original image inventory, conservative recursive control-flow pattern walker and linear branch candidates. `node tools/reverse/inventory_image.mjs local/original.upg` (or `local/dump.log`). Not a complete ISA disassembler; see docs/research/recovery/N12_FULL_REVERSE_PLAN.md.

- `verify_backup.mjs`: read-only comparison of two 128 KiB dumps against the SHA-pinned Mazda original; see [backup validation](../../docs/research/recovery/N12_BACKUP_VALIDATION.md).
