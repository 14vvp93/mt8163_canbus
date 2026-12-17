# N12 cross-image application extent and physical backup gap

Baseline b2f14e7; offline regression 50168893370 and public replay 50168893410 passed. This batch examines whether existing original media supports a larger application layout. It does not test or approve a modified image.

## Independent original source

Reopened pinned evidence archive [run 47556849192](https://github.com/14vvp93/public_worker/actions/runs/47556849192), job 145788972790. Reconstructed all 250 consecutive SAMPLE records for VW-RZ-08-0040.212.04-HSE-N12-Speak.upg (384 bytes per record except final record). Exact 95996-byte SHA256 dd1622dc1cbaa2acb2b552d3b377ae5a1f88fdfad498b64e764661ba4c8d074d was verified locally. No new media published; only a JSON analysis report is committed. The Mazda fixture remains the exact existing archived 21916-byte UPG. Both pass original header length/additive sum/codec roundtrip and candidate vector checks.

| Item | Mazda N12 | VW N12 |
|---|---:|---:|
| Application bytes | 21788 | 95868 |
| Application base (vector literal corroborated) | 08002800 | 08002800 |
| Application exclusive end | 08007D1C | 08019E7C |
| Reset vector | 0800295D | 0800295D |
| Initial SP | 200026A8 | 200030D8 |
| Scatter initialized RAM size | 1524 | 3720 |
| Scatter zero-init size | 8372 | 8784 |
| Application marker literal | 0801F800 | 0801F800 |

The VW payload is 74080 bytes larger and its initial SP offset is 2608 bytes higher, evidence of a larger original application format in another N12 product. The VW scatter table at file 17058 independently confirms its exclusive end from the second descriptor, and both scatter destinations are contiguous from 20000000 to their own vector SP. Mazda equivalent is at 53C8. These are linked layout observations, not actual RAM capacity. The VW numerical gap to the Mazda journal start is 20868 bytes, not a transferable allocation.

The reset-tail instruction bytes at Mazda F70..F95 and VW EE88..EEAD are identical except two PC-relative LDR immediates. Both loads resolve to their local E000ED08 and 05FA0004 literals; the adjoining marker is 0801F800. The application vector-base literal is at 3D54 and EEFC, respectively. Mask only the two immediate bytes and verify their destinations; all remaining instruction bytes match. 63 of 82 vector words also match in local comparison, but identical addresses can denote different handlers. This strengthens the shared application-side lineage, **not** a verified common bootloader or larger-update support on this Mazda PCB. Aligned high-flash word scan is included in the report, not interpreted as complete xrefs or unused-memory proof. Foreign media must never be installed on the Mazda adapter.

## Backup placement evidence

Existing exact-reference two-read backup audit now also classifies the gap using the original app exclusive end, intended 2 KiB page granularity and known journal start. 740 bytes of partial tail to 08008000; 46 whole candidate pages [08008000,0801F000). Per-page two-read classifications: all FF, all zero, or mixed, with equality. Zero bytes are explicitly distinct from FF, and discrepancies cannot count as matching erased-looking pages. The journal/marker page is excluded. These are file observations, not erase verification or an allocation decision. Even all-FF matching pages cannot establish updater limit, reserved meaning, silicon identity or recovery. No approval flag can become true.

## Reproduction and regression

- `node tools/reverse/audit_n12_layout.mjs archived-vw-job.log` reads the exact old VW SAMPLE log and the pinned Mazda fixture, checks SHA/layout/tail, emits report to stdout only.
- `N12_VW_LOG=archived-vw-job.log node tools/reverse/test_audit_n12_layout.mjs` runs both original comparisons locally. Default CI runs Mazda checks and synthetic sequence rejection without depending on historical download availability.
- Backup regression tests 46 all-FF pages, zero/mixed distinctions, read mismatch and boundaries; no physical dump was acquired. Original layout and previous comparison/observer tests passed locally.

Conclusion: larger N12 application packaging is supported by a genuine foreign original. Do not treat this as acceptance of an extended Mazda image; exact target bootloader, independent restoration and compatible UART reporting remain unqualified. Continue actual board evidence acquisition rather than guessing an injection address. No executable patch, flashable media generated, or hardware action.
