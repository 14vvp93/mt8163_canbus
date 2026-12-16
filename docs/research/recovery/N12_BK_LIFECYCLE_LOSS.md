# Lifecycle-wide discontinuity preflight

Baseline `4094ea3`: offline regression [#146](https://github.com/14vvp93/mt8163_canbus/actions/runs/49474387524) and public BK replay [#27](https://github.com/14vvp93/mt8163_canbus/actions/runs/49474387532) passed.

## Audit and policy

The previous scheduler checked simultaneous CAN drops and UART errors/drops before service. Direct lifecycle service, CAN, ADC and LCD calls only inherited the recovery CAN check; the RX entry could retry a retained UART message before discovering a UART gap. Direct LCD entry also checked a missing base after service. These are candidate software ordering defects, not new stock-firmware evidence.

- Centralize the combined transport-loss mask in lifecycle; scheduler uses the same mask and combines its own freshness/deadline faults before reset.
- Every direct RUN entry checks the mask before model service or output. An absent LCD base is combined with transport loss before retry.
- Link faults reset partial RX parsing and discard queued RX bytes of unknown continuity. The direct RX entry still returns GAP when UART loss is detected; independent lower-level recovery RX behavior is unchanged.
- A read-only vehicle snapshot rejects any known transport discontinuity without mutating state.
- Retained unpublished output is discarded; published TX is not truncated; CAN queue and typed state are invalidated. Existing external stop/rearm boundary remains required.

## Regression

The lifecycle test adds 86 cases: seven nonempty combinations of CAN loss, UART errors and UART drops across five ordinary entry paths, with/without an already published byte (70 cases), plus missing LCD base with all eight combinations and both TX states (16 cases). Each starts from a valid session, fresh vehicle sample, partial RX frame and publishable retained UART batch. Assertions cover combined fault bits, no additional TX publication, preservation of existing TX bytes, snapshot refusal, CAN flush, UART gap reset and stop completion.

Local GCC builds with C11, O2, Wall, Wextra and Werror passed lifecycle, scheduler, endurance, recovery, scheduler INFO and scheduler local LCD tests. Full remote CI and ARM resource measurements pending. No hardware interface, actual transmission, protocol semantics, or stock recovery behavior qualified by these tests.
