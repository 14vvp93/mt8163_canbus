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

## Follow-up: live data availability
- Owner observation: FORScan Lite detects EATC in the module and fault lists, but tapping EATC in the PID selector does not select it. This is consistent with no live-data PIDs defined for the identified module in that FORScan installation, although a UI/profile issue is not excluded. It is not evidence of a missing MS-CAN connection or of an unsupported sensor on the ECU.
- Autel MaxiDAS DS708 Mazda V9.00 coverage and MaxiCheck Pro Mazda V2.22 claim EATC live data for Mazda3 Euro/general 1.3L ZJ 2003–2006, and North America/general 2.3L L3 2004–2009; 1.3L ZJ is the same 1349cc engine designation referred to as 1.4L in some markets. This is vendor-declared support, not a verified cabin temperature value or confirmed coverage of this specific 2007 EATC.
- Counterevidence: XTOOL Mazda V13.50 explicitly lists EATC ECU info, read/clear DTC but leaves Live Data blank for European ZJ 2003 MY and 2006 MY. This suggests scanner capabilities differ; do not assume every scanner exposes these values.
- iCarsoft Mazda V01.15 generic list claims EATC live data and Mazda3 2003–2017 coverage, but is not a model/module-specific mapping.
- Exact 2007 Mazda3 repair procedure for EATC documents Self Test, not an EATC PID list. Mazda5 CR 2008 workshop manual separately documents EATC DataLogger, and Mazda5 2005 training states diagnostics are similar to BK but WDS simulation was added. This is a lead, not proof that BK implements identical PIDs.
- Public searches for raw EATC diagnostic addresses, CAN requests, response scaling, and BK interior-temperature PIDs across FORScan, GitHub and English/Russian/Polish/German service sources did not yield a validated BK mapping. Newer Mazda or Ford-based BT-50 IDs must not be copied into BK.
- Next best evidence: obtain EATC part number/software via FORScan vehicle module info, plus optionally a privately shared debug log from a fresh connection/read DTC (no clearing, no actuation). It may expose diagnostic request/response addresses, but does not identify a temperature PID on its own. Ask FORScan support about this specific EATC. If Autel or genuine Mazda IDS is available, inspect read-only sensor live data while parked. If successful, capture and validate the request/response, then assess Raise transport. No purchase or hardware modification required to continue offline research.

Sources:
- https://auteltech.ru/data/coverage-tables/autel-maxidas-ds708-coverage/autel-maxidas708-mazda-v9.00-coverage-table.pdf (pp. 32, 34)
- https://www.autoscaners.ru/data/autel/autel-coverage/autel-maxicheck-pro-coverage/autel-maxicheck-pro-mazda-v2.22.pdf (pp. 27, 29)
- https://www.xtooltech.com/official/pack_pdf/PS_MAZDA/PS_MAZDA_V13_50_EN.PDF (2003/2006 ZJ EATC entries; column header Live Data)
- https://www.elekma.com/storage/editor_files/Kattavuuslistat/iCarsoft_V2.0/MAZDA/Mazda_V01.15_Diagnostic_Function_List_ALL.pdf (generic coverage only)
- https://charm.li/Mazda/2007/3%20L4-2.0L/Repair%20and%20Diagnosis/Heating%20and%20Air%20Conditioning/Testing%20and%20Inspection/Reading%20and%20Clearing%20Diagnostic%20Trouble%20Codes/Reading%20Diagnostic%20Trouble%20Codes/
- https://charm.li/Mazda/2008/5%20L4-2.3L/Repair%20and%20Diagnosis/Heating%20and%20Air%20Conditioning/Testing%20and%20Inspection/Reading%20and%20Clearing%20Diagnostic%20Trouble%20Codes/
- https://manuale.clubmazda.ro/5/mazda_5_premacy_training_manual.pdf (07-12)
- https://forum.forscan.org/viewtopic.php?p=3678 (FORScan Lite debug-log export)
