# Raise IAP host state machine

Source: reuploaded AutoCanUpgrade.apk, 886091 bytes, SHA256 86ab50bd0752ed3b19ffa65d2afb809b4fc5305e0b5e2dd91ecd26e590cd40da. Actual DEX instruction-width-aware parse and resources.arsc string table extraction. No APK execution, hardware traffic or flash operations.

## Receive commands

CanRaiseUpdate.parseData code_item 0x35678 checks byte1=0x69 at units 0x000–0x005, byte3 selector at 0x02c. Selector 1 is initial response; selector 8 requests a file block. Other recognized selectors are packed switch 0x81–0x87 (payload at 0x254). Unknown selectors return without action.

| Selector | Units | Host effect |
|---|---|---|
| 01 | 197–253 | Checks four fixed bytes at indices 4–7, reports initial response, branches on mIsReady |
| 08 | 13a–196 | State 5 then 3, resets times, reads unsigned count byte4 and BE24 file offset bytes5–7, sends requested data, schedules 5000 ms timeout |
| 81 | 121–138 | Cancels timers, state 2, readiness UI |
| 82 | 0fd–120 | State 9, rejection resource 0x7f060028 |
| 83 | 0c5–0fc | Cancels timers, UI state 2, progress byte4 |
| 84 | 0a0–0c4 | State 8, UI state 4, error byte4 mapped to resource |
| 85 | 072–09f | Cancels timers, state 7, UI state 3, progress 100 |
| 86 | 05a–071 | IAP version string |
| 87 | 042–059 | App version string |

ReadVersionInfo code_item 0x353b0 reads byte2 minus 1 as string length, copies bytes starting at index4, ISO-8859-1. No generic returned memory blocks handled.

## Transmit and timers

SendCanCommand 0x35220 copies caller bytes and appends complemented sum of indices 1 onward. Command D9 is host-to-adapter. Handler code_item 0x34ef8 has four-byte templates for selectors 06 (IAP version), 07 (app version), and 01 (initial request); initial sendStartCommonDate 0x35ba4 builds eight bytes before checksum, selector 01 and four fixed bytes. parseData selector 01 verifies the same four bytes and uses selector 81 or 82 in a subsequent outgoing command depending on mIsReady. SendCanBlockData 0x3557c sets selector 83, writes BE24 source-file offset then copies exactly requested bytes. No read-address request constructed. Constructor 0x354c4 sets init timeout 400 ms and normal timeout 5000 ms; initial handler retry count limit 40, initial start scheduling 1000 ms; version query scheduling 100 ms/1000 ms. These are host timer settings, not measured adapter timings. No full adapter-side state machine available.

## Error mapping

getStringRid code_item 0x352cc packed switch 0..15 maps to 0x7f060018 + code; default resource 0. Extracted original simplified Chinese resources (translations below):

| Code | Meaning |
|---|---|
| 0 | None |
| 1 | Request data timeout (5 s) |
| 2 | Frame format error 1 (insufficient length) |
| 3,4 | File data error 1,2 |
| 5 | Version mismatch |
| 6,7,8,9,A | File data error 3,4,5,6,7 |
| B,C | Internal programming failure 1,2 |
| D | File data error 8 |
| E | Address out of range |
| F | None |

Code E does not establish a memory-read command; the protocol uses file offsets and internal programming addresses. Exact eight file validation conditions and version comparison remain unknown because bootloader is absent. The host does not show a general readback operation. A complete original dump remains unverified; retain SWD read-only route and search factory images. No firmware modifications.
