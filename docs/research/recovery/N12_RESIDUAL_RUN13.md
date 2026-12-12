# Run 13 residual closure evidence

Full #13 48934542181 and offline #38 48934542211 passed; artifact 16599708112. Candidate code bytes 19272; literal-referenced gap bytes 1208; remaining 240; denominator20720. Combined 98.84% is classification coverage only, not behavioral coverage. Nine indirect sites have reviewed edges or cold RAM table evidence; all 27 dispatch records match inventory. Mutable RAM callback destinations are not proven immutable.

## Serial service
AC8 reads selector 20000504: mode1 routes AE4, mode2 routes B94, other values return. B94 dequeues from descriptor 20000CFC into 64-byte stack buffer, length at stack+40h; sends bytes through USART1 helper F30. Queue length enforcement is not established here. AE4 uses state base2000004D: +1 pending single-byte flag, +10 retry phase, +F elapsed counter, +11 saved length. When retry phase1..3 and base byte zero, adds service argument to elapsed byte; at >=100 resends saved buffer 20000C70 and advances phase, resets after phase3. Otherwise phase clears and regular queue descriptor 20000CFC is checked; dequeues to saved buffer and sends, clears base byte, starts retry phase1 unless byte at saved buffer+1 equals7D. Physical time unit and acknowledgement source require caller review. The 64-byte stack buffer is an observed allocation, not proof of validated input size. Prior DFC framing evidence retained.

## Next evidence
Export exact residual spans, distinguish zero fill and repeated self-loop candidates without automatically declaring code, extract serial service callers and interrupt excerpts. No runtime changes. New CI pending.
