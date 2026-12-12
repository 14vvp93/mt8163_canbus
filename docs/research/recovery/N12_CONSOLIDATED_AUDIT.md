# Consolidated remaining original application audit

Baseline: full #11 48904234964 and regression #36 48904234963 passed; artifact 16585765610. No loader bytes in source. Run11 reset evidence 0F58: protection-state check, flash word write 0x61 at 0801F800, flash lock, interrupt disable, VTOR=08000000, DSB, AIRCR reset request, DSB and loop. 3D1C reads service word and conditionally erases page; overlap with journal remains a real recovery concern. No physical operation.

One combined CI package covers per-entry CFGs, byte coverage gaps, shared entry starts, indirect transfers with reviewed edges, all unknown-only memory operands with context, IT block inventory, UART receive/parser and remaining startup/interrupt/ADC excerpts with literal provenance. The byte coverage is candidate static coverage, not semantic completion. IT inventory explicitly identifies where singleton decoding loses predication; does not correct the abstract interpreter yet. Unknown register values are not silently invented. No claims of full reverse until residual findings are reviewed. No production code, flash image or loader changes.

Acceptance: both workflows pass, retain 27 incoming and 39 outgoing sites, inspect residual graph/memory evidence, document known versus inferred semantics and remaining hardware-only blockers. 
