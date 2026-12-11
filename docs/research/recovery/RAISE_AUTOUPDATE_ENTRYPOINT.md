# AutoUpdate APK: CANBOX updater entry point

Source: user-supplied AutoUpdate.apk, SHA256 0d5ca550d764fa3c8f5c502b39737834df5f9c3762ec7a1309408650dfa2041e. Actual ZIP inspection and local Python DEX table/code_item inspection performed. One classes.dex (5826452 bytes), no lib/ entries.

## Confirmed delegation

MainActivity.onClick (Lcom/hcn/autoupdate/MainActivity;, DEX code_item 0x207424):
- instruction code-unit 0xC9: invoke-static Utils.getInstance
- 0xCD: const-string v0, "com.hcn.canupgrade"
- 0xCF: const-string v1, "com.hcn.canupgrade.AutoCanUpgradeActivity"
- 0xD1: invoke-virtual Utils.startActivityByName

LocalUpdateActivity.onClick (code_item 0x206118):
- 0x23: invoke-static Utils.getInstance
- 0x27: const-string v0, "com.hcn.canupgrade"
- 0x29: const-string v1, "com.hcn.canupgrade.AutoCanUpgradeActivity"
- 0x2B: invoke-virtual Utils.startActivityByName
- 0x34: error string "open can box update activiy failed".

The package is distinct from com.hcn.mcuupgrade, referenced by Utils.updateMcu at code_item 0x21BFF0. Do not confuse MCU update with CANBOX update.

## Next source

Retrieve com.hcn.canupgrade from the actual head unit (read-only):
```sh
adb shell pm path com.hcn.canupgrade
```
Pull each returned APK path using adb pull; actual directory and filename are not established. Analyze the dedicated APK for UPG file parser, firmware checks, framing and transport. AutoUpdate delegates this UI operation; no Raise codec or bootloader algorithm was established from this pass. Original APK and adapter firmware unmodified; no updater launched, no device communication. This report contains only analysis, not the uploaded APK.
