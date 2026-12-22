# Ревізія HVAC та композиції LCD
12 повністю прочитаних документів; RAISE_DISPLAY_TX_XREF.md отримано з обрізаним виводом, не зараховано.
- [HVAC source](RAISE_BK_HVAC_SOURCE_FOLLOWUP.md): OEM MS ambient/PJB, RPM/speed/coolant/IC, no cabin broadcast listed; 295 clutch BK report vs BL defrost, unresolved.
- [2A0 full](RAISE_CAN_2A0_CLIMATE_FULL.md): A=200003FC B=20001164; D0 bit6 A1.7/inverse B0.5, bit4 A1.2/B0.3, bit2 A1.0/B0.6; fan max(0,((D3>>3)&15)-1); AMB D0 bit1 selects C2; airflow ((D2&5)<<4)|((D3>>4)&8), codes10/18/08/48/40 -> B1 1..5, unmatched retain; B3/B4 t>=60?t-60:2*t-30+!!(D2&38), modulo256; later climate source closes BA.
- [Climate temperature](RAISE_CLIMATE_TEMPERATURE.md): generic old FD21 flags, setpoint raw/2+15 C or raw+60 F, FF unavailable; FD27 raw/2-40. Mixed AMB signedness provisional. Optional second port not confirmed. No actual cabin.
- [TX callers](RAISE_CLIMATE_TX_CALLERS.md): fixed FD28 helper real, no established caller after direct/cross-block/pointer scans; not proof of dead code. A->A+4 change candidate maps A1 flags to C7, no UART call.
- [SPI](RAISE_DISPLAY_SPI.md): TXE/RXNE polling no timeout, command+14 bytes, GPIO masks04/10/40, raw delay counts not microseconds; later clock report supersedes unknown frequency.
- [Host hook](RAISE_DISPLAY_UART_HOST_HOOK.md): LEN15 ID07 12 ASCII padded20; MAZDA 3 BK example FD0F074D415A4441203320424B2020C3; synchronized existing service update guard; old decoder array17 differs.
- [HVAC audit](RAISE_HVAC_SENSOR_AND_DISPLAY_AUDIT.md): EATC local cabin/evap/solar/actuator inputs; no validated PID. AMB renderer (2*C2-200)&255 vs BA setpoint; FE/00/FF special; no UART forwarding proven.
- [Gestures](RAISE_VEHICLE_STATE_AND_GESTURES.md): historical host model independent snapshots age, no expiry;1200/10000/5000ms proposed, release classification,1042 assertions; long NEXT historical not current desired PREV.
- [Config keys](N12_CONFIGURABLE_KEYS.md): opaque IDs<=128, release-confirmed media action, defaults1200/5000/5000, cancellation on missing release/gate loss,20008 boundary cases; historical INFO NEXT reset.
- [Digit model](N12_DIGIT_MODEL.md): four slots,262144 cases, preserve unrelated bits, selector10 bit6,11..255 blank, distinct temperature renderer.
- [Composition](N12_LCD_COMPOSITION.md): ordered2A0 DLC4/433 DLC8, independent inclusive2000ms freshness policy, seed A1 invalidated on expiry, missing AMB independent, qualified fresh base, no TX.
- [LCD service](N12_LCD_SERVICE.md): event EA bit2, EC bit7 alternate inhibits, nominal CAN100ms phases20/40/60/80 for290/291/292/28F; SPI50ms event550ms cycle, joint1100ms; one snapshot per due call, loss resets phases/history, no catchup,110000 ticks4400 CAN/2000 SPI candidates. Historical offline model.
No firmware changes or new physical tests. Full review incomplete. TX_XREF needs separate paginated reading.
