# Basic tester handoff

Baseline APK build 50683705185 and offline regression 50683705197 passed. Final polish preserves diagnostics on disconnect, records binding/start/timeout failures and increases bounded history to 32 KiB. No new controls or protocol changes. Install APK, enable LSPosed scope com.hcn.autocan, reboot, connect with bench firmware, test parked, export logs. Individual door and climate mapping remains unverified; RAW changes sampled every 500 ms may miss brief events. Do not treat this as a production release. No MT8163 Tools changes.
