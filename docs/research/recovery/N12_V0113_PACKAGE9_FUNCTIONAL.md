# V0113 functional integration — package 9

Baseline `de010cdf58280daea8598adbec440f28433cd0e2` — [CI 50654810958](https://github.com/14vvp93/mt8163_canbus/actions/runs/50654810958) passed; prior `793734c` [CI 50654602840](https://github.com/14vvp93/mt8163_canbus/actions/runs/50654602840) passed. No repeat of MCU, flash-layout or codec discovery.

## UART activation and coexistence

The existing stock UART receive audit shows FD checksum validation in the IRQ parser, followed by queue insertion of LEN/CMD/payload **without** SUM. The exact V0113 CI listing confirms 08003566 dequeue, 0800356A load record size, 0800356C pointer and 08003572 tail-dispatch. BK control on that boundary accepts exactly six bytes `07 B0 42 4B 01 OP` (START=1, KEEPALIVE=2, STOP=3). The existing seven-byte validator belongs only to host tests. Unknown or malformed decoded records do not activate a session; stock dispatch still receives its original arguments. The active trial uses a real profile switch and checks stock mode 2, alternate selector at 200003B6 and descriptor identity/capacity/ranges; the blocked regression profile remains the default. No production command allocation or physical UART interoperability claim. Reports are throttled, preserve sequence on failed enqueue, send expiration and stop on lost qualification/timeout/context. CI includes the actual observer, scheduler and encoder with a mock stock queue, not just mocked session calls.

## Autonomous INFO

Public BK replay contains both 401 and 433; stock 433 latches D0 and suppresses the legacy ADC MODE branch. The new trial gate deliberately follows the separate stock UART06 INFO eligibility (CF) instead of the legacy ADC D0 inhibit, and requires a valid standard 401 seen within 2000 nominal ticks, observed independently of UART negotiation. This is a **candidate policy**, not proof of LCD behavior. Only the three existing ADC4 callback slots are redirected and only when the stock marker is neutral. Long MODE toggles; short NEXT and long PREV are the only INFO actions; short PREV, long NEXT, short MODE in INFO are ignored. No automatic idle exit in this target profile; loss/stuck cancellation remains. Stock callback for other media keys is preserved. Outside INFO the intercepted short MODE follows the stock command-12 serializer instead of the stock MODE-to-INFO branch: a single bounded pending press/release pair, mode 2, alternate flag clear, stock ring room for both records. This is a candidate media-restoration decision.

High and neutral timing start on successful enqueue of the eligible 28F record, not on the gesture. No changes to the underlying stock record. A missing first high is discarded after 400 ticks; a missing neutral clears pending work and waits for an accepted neutral before rearming. Existing 200-tick NEXT, 1500-tick RESET, 200-tick gap; one pending request. Queue acceptance is not CAN ACK or proven BC reset. Physical PREV/RESET semantics still unresolved.

## Build modes and evidence

`N12_FUNCTIONAL_TRIAL=1` genuinely binds activation to RX/foreground/ADC/TX runtime conditions, not volatile zero placeholders. Default profile remains blocked. The functional ARM ELF is linked and used for temporary placement/UPG codec simulation inside Actions only; never exported. Verify both profiles, actual session/INFO tests, resource fit, six preserved branch edges and UPG independent decode with the current CI. Recovery V0112, RAM ownership, complete stack, physical timing, actual UART compatibility, INFO bit meaning and loader acceptance remain mandatory physical gates.

## Additional reference repository

- [razziedazzel/mazda6-canbox-firmware](https://github.com/razziedazzel/mazda6-canbox-firmware) (Mazda 6 GH, NOT Mazda 3 BK). [Protocol](https://github.com/razziedazzel/mazda6-canbox-firmware/blob/main/docs/PROTOCOL.md) describes command 12 key press/release and MODE 11; [steering classification](https://github.com/razziedazzel/mazda6-canbox-firmware/blob/main/src/core/swc.c) supports the raw key numbering as corroboration. Its CAN meanings/ADC boundaries are not transplanted into BK. The V0113 full image still uses the previously SHA-pinned stock-backup commit 17233a1e073b1f7e9e05caedfaeb0fd2ec31d441.

No hardware operations, no installation images, no new Android implementation. Physical restore remains deferred by owner.

## CI result and actual-wrapper regression

Implementation commit `edd409d9`: [integration](https://github.com/14vvp93/mt8163_canbus/actions/runs/50656414626), [offline](https://github.com/14vvp93/mt8163_canbus/actions/runs/50656414650), [public BK replay](https://github.com/14vvp93/mt8163_canbus/actions/runs/50656414712) passed. Active linked profile: 5612 B Flash, 232 BSS, 532/1816 B reserve; selected C frame sums CAN observer 64, UART report 144, callback 32, key TX 48 bytes (not full stack). Both UPG codec variants had one valid header candidate. Follow-up host tests compile the actual target wrapper in both blocked and active profiles using RAM / stock-function substitution with zero target runtime overhead. Verify UART RX admission and loss, active actual report, autonomous startup without UART, INFO high/neutral enqueue, short MODE blocked/retried with stock ring capacity, CAN qualification expiry and stock fallback. This remains a mocked software execution, not physical activation. New CI pending.
