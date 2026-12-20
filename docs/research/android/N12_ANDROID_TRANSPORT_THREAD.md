# Transport worker candidate

Live UI CI passed 50669367338 and 50669367252. Binder calls and session state moved to one HandlerThread; UI consumes immutable table snapshot. Foreground disconnect queues STOP/unbind. Callback delivery remains bounded. No hard Binder transaction timeout; blocked worker can delay STOP and firmware watchdog remains fallback. Reconnect race and device testing pending. LCD and certificate pinning deferred.
