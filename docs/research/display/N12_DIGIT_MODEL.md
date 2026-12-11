# N12 logical digit model

Source: [RAISE_DISPLAY_DIGITS.md](RAISE_DISPLAY_DIGITS.md), original MZD-RZ-05-0113-N12.upg, file offsets 16B8/176C/1C00/1C7C. These four recovered routines are distinct from the temperature renderer at 1570.

| Logical selector | SPI base | Destination positions for glyph bits 0 through 6 (byte.bit) |
| --- | --- | --- |
| 16B8 | 20001148 | 1.4, 4.4, 6.4, 5.4, 2.4, 0.4, 3.4 |
| 176C | 20001148 | 1.3, 4.3, 6.3, 5.3, 2.3, 0.3, 3.3 |
| 1C00 | 20001156 | 2.0, 3.3, 0.4, 0.3, 2.2, 2.1, 2.3 |
| 1C7C | 20001156 | 1.0, 2.4, 0.1, 0.0, 1.2, 1.1, 1.3 |

Selectors 0..9 use the recovered digit table, 10 selects only glyph bit 6, 11..255 blank the seven owned bits. The isolated helper n12_display_digit preserves all unrelated bits and the other buffer, rejects invalid slot/null pointers, and has no hardware access. Caller supplies distinct 14-byte buffers.

Regression: 4 x 256 selectors x 256 initial byte patterns = 262144 cases, with a separate per-byte oracle derived from the documented mapping. Additional coexistence and invalid-input cases. Cortex-M4 compile checks now include the digit helper, LCD snapshot and scheduler.

Evidence limit: source offsets and mappings are previously recovered local mask candidates, not fresh verification against original bytes in this batch. The semantic role of each digit is unresolved; no assumption that these are temperature digits. Do not connect to temperature input or native output until the 1570 path is reconstructed. This is a partial offline model, not a physical LCD test.
