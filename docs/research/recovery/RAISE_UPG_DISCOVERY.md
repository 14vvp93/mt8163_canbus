# Raise stock updater UPG file discovery

2026-12-17. Recovered the original user-supplied AutoCanUpgrade.apk (886091 bytes, SHA256 86ab50bd0752ed3b19ffa65d2afb809b4fc5305e0b5e2dd91ecd26e590cd40da) and independently parsed its classes.dex, method tables and instruction widths locally. No APK execution or hardware traffic.

## Local file discovery

CanUpGradeManager.<clinit> code_item 0x37228, units 0x1b–0x2b initialize FILE_FLASH_PATH in this exact order:
- /storage/emulated/0
- /storage/udisk1
- /storage/udisk2
- /storage/udisk3
- /storage/udiskdev1
- /storage/udiskdev2

initData (0x374fc, units 0x0e–0x2a) reads Settings.System "hcnhw/can_type_settings", splits at ':' and parses the first part as CarCompany (0 if null). Company 2 selects CanRaiseUpdate (0x98–0xa1 path); car_serial_baud is read separately with 38400 default at units 0x30–0x39.

findUpdateFile (0x36d9c): company 2 branch units 0x2a–0x2d -> 0x6a. Calls findfile(path, "/raise/", ".upg"), sets selected path on parser, returns whether non-null. findfile (0x37008): null path at units 0x2c–0x2d goes to ordered root scan 0xe1–0xf3. Non-null path appends vendor subdirectory, File.list() at 0x45 and loops over immediate entries. Non-SimpleSoft filename lowercased then contains(".upg") at 0x8b–0x95; returns first match, not a sorted or exact suffix check. No discovered model-name, version or checksum validation here, no recursive descent beneath raise/. Never leave multiple candidate UPGs in searched folders. File selection is not compatibility proof.

## Confirmation dialog and entry

AutoCanUpgradeActivity.UpdateCanBoxDialog 0x32344 wires positive action to $6.onClick 0x3209c. Units 0x00–0x09 call findUpdateFile(null); if found, units 0x0b–0x17 call updateReady(true) then startCanUpdate immediately. If not found, 0x1b–0x2c call updateReady(false) and toast. There is no intervening file chooser or second confirmation in this path. Do not press OK to explore when files might exist.

The onCreate method 0x32764 requests AutoCAN serial-port handoff via com.hcn.request.serialport at units 0x40–0x45 and schedules init after 2000ms. initData 0x324ac initializes manager/serial, sets UI handler, invokes RequestSomeInfo (0x14); CanRaiseUpdate.RequestSomeInfo 0x35534 schedules the version request path. UI fields mUpgrade_version and mUpgrade_iapversion are bound by initView and populated by updateUI. Actual version response and current device permission/port behavior unverified. USB MEDIA_MOUNTED handler 0x321fc searches with null path and requests info on discovery, not the positive-click startCanUpdate sequence. Separate wireless handler can trigger update after download; do not use it for version discovery.

RaiseCanBox.getCanBoxSavePath 0x33654 uses /mnt/sdcard/raise/ plus getCanBoxName 0x335cc; wireless filename is derived from cached hcn_can_version by substring through RZ and ".upg", empty string when unavailable. This is not the local first-match naming rule.

## User observation and next gate

User reported 38400 setting, no installed com.hcn.canupgrade initially, empty hcn_can_version and matching log search, then installed updater and observed automatic-restart confirmation. No update confirmed in reported dialogue. Verify current manufacturer key via settings get system hcnhw/can_type_settings (expected company prefix 2 for this APK), and inspect existing logs for CanUpGradeManager/CanRaiseUpdate. No need to create a test UPG merely to enumerate files. File search discovery closes host placement ambiguity, not adapter acceptance, actual serial routing, backup or rollback. No modified firmware artifact, live transmission or flash authorized.
