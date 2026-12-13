# Long INFO pulse model and additional store provenance

Baseline f1d3545; offline 49112265363 passed, public replay not triggered. Additional original-byte checks exclude 221E (RX record byte13, r2 record pointer), 16A0 (r6 segment buffer from literal 16B0), and 2F78/2F86 (r4/r5 adjacent text records via 2FEC). These are not writes to 200003C1. Narrow scan still not complete dataflow; no native PREV found.

Reuse existing pulse state machine for isolated long hold option: 1500 ticks high, 1800 release deadline, same 400 start deadline and 100 neutral gap. These are proposed engineering settings only; short request API still selects 200/400. Busy requests cannot change hold kind; cancel/expire/gap clear kind. No change to recovery gesture dispatch: RESET stays abstract. 300 tests cover wrap, delayed high/low, busy isolation, subsequent short request and long deadline. No physical reset proof or page qualification. CI pending. No Android changes or hardware output.
