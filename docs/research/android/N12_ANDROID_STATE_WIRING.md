# Standalone APK state wiring

Previous vehicle state CI: 50677029524 and 50677029511 passed. Live session and offline replay now use the same state implementation, separately owned by worker and UI respectively. Host expiry is 500/2000 ms, duplicates do not renew contact, stream rejects are counted separately, export includes counters. UI watchdog checks worker snapshot age. No MT8163 Tools integration, firmware change, stock-source fusion or physical scaling. Snapshot watchdog does not cancel a blocked Binder call; firmware timeout remains fallback.
