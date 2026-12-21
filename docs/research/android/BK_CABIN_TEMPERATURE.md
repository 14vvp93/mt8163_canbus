# Mazda3 BK (2007) cabin temperature research

## Confirmed for BK full-auto HVAC
- The original sensor measures actual interior temperature (not the selected HVAC setpoint). It is a resistive sensor with an aspirator fan.
- 2007 factory workshop sensor inspection B3E074061758W02: resistance between sensor B and D; fan terminals A and C.
- European full-auto HVAC inspection B3E074061190W07: climate controller R = cabin sensor input (sensor D), U = sensor ground (sensor B). The inspection provides a voltage/temperature graph. Do not load or alter this circuit; any physical tap needs high impedance and electrical validation.
- B3E070261190T03: sensor DTC B1251 (open), B1253 (short); an existing sensor fault at ignition ON substitutes 25 C. A fault occurring while running holds the last value. Therefore, diagnostic readings must not be trusted blindly.
- B3E094055430T04 MS-CAN signal chart documents ambient temperature (from PJB), AC request, AC status, and other signals but does not list actual cabin temperature. Mazda3 facelift service training 09-42 likewise does not list actual cabin temperature. Absence from documentation is not proof that no undocumented broadcast exists.
- Community BK 2006 reports 0x295 DLC7 and 0x2A0 DLC4 as HVAC related. No verified cabin-temperature byte or formula. Do not interpret setpoint as measured cabin temperature.

## Next non-invasive validation
1. With vehicle parked, ignition ON, connect FORScan with MS-CAN support. Select EATC/HVAC and inspect available live-data PIDs (not only DTCs). Look for cabin/interior/in-car temperature, potentially INC_TMP_SEN or similar; this name is known on newer Mazda models only and is not validated for BK.
2. Keep the setpoint constant, observe actual cabin temperature using a reference thermometer as the cabin warms naturally; compare candidate PID and existing raw 0x2A0/0x295 logs. Repeat with setpoint changed while actual temperature is stable.
3. If a valid BK diagnostic PID exists, capture its read-only request/response and derive its CAN address and scaling from evidence, then evaluate whether the existing Raise transport can support that request/response without firmware changes. Until then no active CAN probing or fabricated decoder.
4. If no diagnostic PID is exposed, investigate passive capture coverage and consider a high-impedance analog measurement only as a separate hardware option.
5. APK display: distinguish setpoint, ambient temperature, and measured cabin temperature; unavailable until validated. No changes to installed Raise V0113 or MT8163 Tools in this research.

## Sources
- https://www.mazdausa.com/siteassets/global-resources/vehicle-resources/owner-manuals/2007/mazda3/2007-mazda3-owners-manual.pdf (6-15)
- https://www.mazdaspeedguide.com/i/manuals/mazda3/mazda3/b3e074061758w02
- https://www.mazdaspeedguide.com/i/manuals/mazda3/mazda3/b3e074061190w07
- https://www.mazdaspeedguide.com/i/manuals/mazda3/mazda3/b3e070261190t03
- https://www.mazdaspeedguide.com/i/manuals/mazda3/mazda3/b3e094055430t04
- https://pliki.elektroda.pl/1059664,mazda3_fl_english.html (service training 09-42)
- https://support.starline.ru/communities/10/topics/127122-mazda-3-2006 (community observation, not factory mapping)
- https://mazda3.neocities.org/esicont/srvc/html/id0702c1801900 (newer Mazda, PID naming lead only)
