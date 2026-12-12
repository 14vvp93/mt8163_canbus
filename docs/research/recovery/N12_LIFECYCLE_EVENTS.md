# Lifecycle event gates and drain diagnostics

Baseline a4436b0; offline #91 passed. Added lifecycle wrappers for CAN, ADC, periodic LCD candidate events and parsed UART RX. All gate on RUN and propagate recovery faults immediately, including faults discovered inside a handler. RX parsing is deferred during retained TX backpressure; observed UART gaps become LINK faults in this stricter optional policy (not stock behavior). No command dispatch. Direct legacy/recovery APIs still exist; integration callers must exclusively use lifecycle wrappers, so this is an API contract rather than enforced private storage.

Drain reports WAIT, IDLE or EXPIRED using existing max_wait and runtime tick, including timestamp wrap. Expiry does not truncate bytes or authorize peripheral reset. Late completion still allows finish. Timer must keep advancing and be qualified by platform. No hardware TX or flashing.

Expanded ten restart scenarios alternate CAN loss, UART gap and missing LCD base; verify blocked events before sync and after fault, wraparound expiry, and eventual idle. New CI pending. Next: full composed foreground scheduler with bounded event ordering and combined faults, then board recovery qualification.
