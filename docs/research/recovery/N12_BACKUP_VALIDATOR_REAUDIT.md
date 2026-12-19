# Backup validator re-audit

Reviewed tools/reverse/verify_backup.mjs on main. Existing validator requires two 131072-byte reads, a SHA-pinned original UPG, a 21788-byte reference application at offset 0x2800, exact reference equality and nonblank pre-application bytes. It hashes regions, reports journal structure and assumed 2048-byte page classifications, and explicitly denies allocation and restoration qualification.

## Finding

The candidate flag conflates acquisition consistency with V0113 reference equality. A legitimate V0112 backup can fail that flag even when two independent reads match. Conversely matching reads alone cannot establish provenance, physical address mapping or restoration. The current strict reference mode should be preserved, not silently relaxed.

Recommended separate report fields: exact size, full-read equality, nonuniform content, region hashes, reference revision and equality (optional), acquisition provenance (external), restoration verified (false unless separately established). A different revision is not automatically invalid. Fixed V0113 application end and journal interpretation must be labelled reference-specific. No allocation inference from FF bytes.

## SWD history and CI

V9 exposure 7d077bc failed run 50363338828. Subsequent test-only commit 7d43f8d updates expected early sticky-clear transactions and passed 50363574453. This is consistent with stale test expectations; failure log not inspected. V10 eeff650 passed 50371695695; DMA status tests f70e032 passed 50379593660; latest clock primitive 5ac5978 passed 50380251634. CANbus audit 3d42226 passed 50456610127. CI is not physical validation.

No new acquisition, device operations, validator implementation or tests in this documentation pass. Actual target dump remains absent.
