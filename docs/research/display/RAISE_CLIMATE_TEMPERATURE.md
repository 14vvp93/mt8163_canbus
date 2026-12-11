# Raise Mazda climate and cabin temperature investigation

Source: AutoCAN 41.0.1.20260427 and MZD-RZ-05-0113-N12.upg firmware dump, job 145308428072. Static analysis, hardware not tested.

## RZC_Old_MZD_Decoder (FD standard)

ParseData lines 832–875, readOutDoorTemp 1040–1050, ReadAirInfo 1052–1174.
UART frame header/length/ID precede payload; pData[3] = payload[0].

0x21 climate payload:
- byte 0: bit7 power, bit6 AC, bit5 recirculation (1 inner, 0 outer), bit4 AC max, bit3 AUTO, bit2 dual, bit1 rear defog, bit0 front defog.
- byte 1: airflow mode, raw 0..7 mapped to AIR mode [0,2,3,1,5,4,6,7].
- byte 2: fan level (configured maximum 8).
- bytes 3,4: left/right temperature setpoints.
- byte 5: low/high nibble left/right seat heating/ventilation.
- byte 6: bit7 Fahrenheit flag, bit6 rear climate power.
- byte 7: upper nibble rear airflow, lower nibble rear fan.
- byte 8: rear temperature setpoint.
Setpoint: raw*0.5+15 Celsius or raw+60 Fahrenheit; 0xFF displayed as "--". These fields are not measured cabin air temperatures. The decoder is generic and not all fields apply to Mazda 3 BK.

0x27 outdoor temperature: payload[0]*0.5-40 Celsius; optionally converts to Fahrenheit. This decoder has no explicit invalid-byte guard in that method.

## Mazda_RaiseDataDecorder (FD/FC)

ReadAirInfo lines 564–618. FD fixed-size climate message: pData[3] bit7 AMB. If AMB=1, outdoor temperature = signed Java pData[1]-100 + pData[4]/10.0 (as decompiled); exact unsigned semantics require DEX validation. If AMB=0, pData[1] is setpoint, special values 0 LO, 255 HI, 254 unavailable; pData[4] supplies decimal component. pData[2] climate flags, pData[3] lower nibble fan. Not actual cabin temperature.

## RaisePortAirCtrlDecoder (optional second serial port)

updateData lines 142–169, ReadAirInfo 172–230, ReadAirInfo_Rear 233–251, dealTemp 254–278.
Normalized packet starts at ID, LEN, payload.
0x21 contains front and rear climate settings and outdoor temperature.
Outdoor: pData[6] unsigned, valid 1..254; Celsius raw/2-40; Fahrenheit raw-48 (as implemented).
Setpoint: six-bit value, 0 unavailable, 1..15 LOW, 16..48 numeric (raw/2+8 Celsius or raw+48 Fahrenheit), 49..63 HI.
No measured cabin temperature found. Applicability of second serial port to this head unit is not confirmed. Generic AIR.getTemp() exists but the examined Mazda climate handlers do not call setTemp(int).

## Firmware candidate: CAN 0x2A0

Dispatch handler 0x08004CCC (file 0x254C); block mask 49 at file 0x2540. Literal loads at 0x2550 and 0x2554 resolve to 0x200003FC and 0x20001164 respectively (literal pool file offsets 0x2704 and 0x2700, mask 30). Handler updates flag bits and writes state bytes. Additional references to 0x200003FC found in other candidate blocks. This is a candidate climate-related data path; full decoding and linkage to UART not yet established. Direct-call search for 0x21/0x27 to known UART send helpers did not establish a confirmed call; alternate format and indirect paths remain possible.

## Result

Outdoor temperature and climate setpoints are confirmed in AutoCAN software. Actual in-cabin sensor temperature not identified in the examined protocols. Do not substitute setpoint or outdoor temperature. Need further firmware decoding or passive capture; no changes to vehicle, adapter firmware or MT8163 Tools.
