# Ревізія Android CAN bridge, LCD та клімату
20 документів прочитано повністю; частина загальної ревізії.
- [Binder contract](AUTOCAN_CUSTOM_BINDER_CONTRACT.md): pinned public_worker 8794b5e, CanService DATA_CTRL_SERVICE, ICustomDataServices transactions1 String,2 byte[],3 register,4 unregister; callbacks1/2. Stock TX logging only. LSPosed bridge required, single UART owner.
- [Cabin temperature](BK_CABIN_TEMPERATURE.md): OEM actual cabin sensor distinct from setpoint; DTC B1251/B1253, ignition fault substitutes25C, running fault holds last. OEM MS chart lists ambient and AC but not cabin. 295/2A0 no verified actual cabin mapping. FORScan Lite EATC PID selection unavailable per owner; Autel coverage claims vs XTOOL absent live data, no validated diagnostic address/PID. Read-only validation needed.
- [Data render fix](BK_DATA_RENDER_FIX.md): overescaped regex and literal newline caused blank DATA candidate; fix delimiter, physical pending.
- [Stable dashboard](BK_STABLE_DASHBOARD.md): fixed26dp rows, two columns, unavailable dash, no new decoding.
- [Basic tester](N12_ANDROID_BASIC_TESTER.md): standalone APK, LSPosed com.hcn.autocan, bench firmware required for BK reports; raw groups, candidate door mask, engine/coolant/fuel, LCD and export.
- [Binder client](N12_ANDROID_BINDER_CLIENT.md): explicit binding, transactions2/3/4, generation guard, unregister/unbind, synchronous latency concern.
- [Bridge boundary](N12_ANDROID_BRIDGE_BOUNDARY.md): validate exact BK control, strip FD/checksum for stock packer, validate complete FC report; no arbitrary UART.
- [Bridge RX](N12_ANDROID_BRIDGE_RX.md): authorized callback separate from stock map, profile/update guard, one pending delivery, one-way transaction2, drops on backpressure.
- [Bridge TX](N12_ANDROID_BRIDGE_TX.md): exclusive UID/package, mixed packet type3, exact Mazda decoder, update guard, synchronized stock sendData; historical package-only authorization superseded.
- [LCD body](N12_ANDROID_LCD_BODY.md): LEN15 CMD07 12 printable ASCII padded spaces, stock packer adds FD/checksum.
- [LCD live](N12_ANDROID_LCD_LIVE.md): valid BK session and captured successful stock source required, one write, 5s restore attempt, next stock write wins; manual restore/STOP/unregister attempt restoration. Binder string1 BK_LCD_SET:/BK_LCD_RESTORE only, signed client. Host write not LCD ACK; link loss may prevent restoration.
- [LCD overlay](N12_ANDROID_LCD_OVERLAY.md): pure Java state, latest original, commit only successful writes; historical model not live hook.
- [Live UI](N12_ANDROID_LIVE_UI.md): explicit foreground session, connect/RX timeout3s, keepalive1s, manual HEX disabled.
- [Reconnect](N12_ANDROID_RECONNECT.md): distinct ServiceConnection/callback generation, reject late events, no auto restart.
- [Signature](N12_ANDROID_SIGNATURE.md): SHA256 single signer module archive path from LSPosed initZygote vs installed client, exclusive UID/package, fail closed; no fixed release cert, Android9 validation pending.
- [State wiring](N12_ANDROID_STATE_WIRING.md): same live/replay state, expiry500/2000ms, duplicates do not renew contact, reject counters, snapshot watchdog cannot cancel blocked Binder.
- [Stock RAW](N12_ANDROID_STOCK_RAW.md): private callback5, non-BK unpacked vendor buffers not raw CAN/wire UART,2..256 bytes,100ms throttle,64 cache, lossy; BK session required.
- [Tester handoff](N12_ANDROID_TESTER_HANDOFF.md): CI50683705185/50683705197 passed, history32KiB, diagnostics retained, raw500ms sampling may miss events.
- [Test markers](N12_ANDROID_TEST_MARKERS.md): manual HEX removed, timestamped user markers in bounded log, no new adapter commands.
- [Transport thread](N12_ANDROID_TRANSPORT_THREAD.md): HandlerThread single owner, immutable UI snapshot, queued STOP, no hard Binder timeout, firmware watchdog fallback.
## Conclusions
Distinguish stock unpacked data, raw CAN, host UART write and physical LCD response. No validated cabin temperature formula. All CI historical; no new physical tests or firmware changes. Full cross-repository review incomplete.
