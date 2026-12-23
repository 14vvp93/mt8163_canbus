# Replay qualification

Status: not integrated; not approved for vehicle use.

| Finding | Acceptance criterion |
|---|---|
| Existing host test checks command acceptance, not TX lifecycle | Simulated completion and failure tests must pass before hardware qualification. |
| Abort completion may never arrive | Demonstrate bounded failure handling on an isolated bench. |
| Release failure is not reported | Distinguish successful restoration from failed restoration. |
| Main loop does not integrate replay | No claim of firmware 0.0.7 availability. |
| Stack headroom is unverified | Establish worst-case stack usage and margin. |
| RX visibility is unverified | Verify stock filter acceptance and capture loss accounting on a bench. |

Keep stock recovery and existing updater unchanged. Do not publish an experimental image as qualified. Existing host test success does not establish physical behavior.
