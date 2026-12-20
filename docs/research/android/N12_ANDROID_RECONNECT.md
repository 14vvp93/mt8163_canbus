# Reconnect isolation

Transport worker CI passed 50670475721 / 50670475563. Each bind now owns a distinct ServiceConnection and each registration a distinct callback with fixed generation. Late connection events and old callbacks are rejected; disconnect closes the binding rather than automatically restarting telemetry. Signature pinning and LCD remain pending. Device lifecycle behavior still needs testing.
