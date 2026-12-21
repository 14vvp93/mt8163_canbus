# N12 host compatibility follow-up

Host source: public_worker commit f97479efd79bbff3c031a8cb16b32eb7fc16bf1a, artifacts/AutoCanUpgrade/jadx/sources/com/hcn/manager/CanRaiseUpdate.java. Loader evidence: N12_STOCK_IAP_REVERSE.md. Candidate artifact run 50666110623, ID 17381399227, available at review.

## Resolved host selector discrepancy
Current APK parseData accepts RX type 0x69, command 0x02, length at byte 4 and unsigned 24-bit BE file offset at bytes 5..7. SendCanBlockData sends 2E D9 (n+4) 83 offset[3] raw UPG bytes[n] complement-sum. This matches the pinned loader request selector 02 and maximum 64 bytes; earlier host 08 finding concerns a different archived audit and must not be applied to this APK. No live exchange verified. Signed Java byte length is safe for the reference 64-byte requests, but malformed requests and out-of-range offsets are not checked before arraycopy. Host does not validate UPG identity; loader checks header sum, masked identity, length and decoded payload sum. Existing candidate codec tests do not establish physical acceptance.

## Read-only field diagnosis
Use USB drive raise/ with only the intended UPG, avoiding startup deletion of /mnt/sdcard/raise/. Do not confirm upgrade until physical port and baud are verified. Open updater and leave it foreground (onPause finishes it). From ADB shell or Termux before opening:
```sh
su
settings get system hcnhw/can_type_settings
settings get system car_serial_baud
getprop ro.build.product
ls -l /dev/ttyS2 /dev/ttyMT1
logcat -v time | grep -E 'CanBoxUpgrade_|AndroidRuntime'
```
Prefer ADB for live logs. Look for OpenSerialPort, mPortPath, mBaudrate, version responses, deleteCache. Handler msg 4 is idle, not success. Stock app UART 19200 and reference IAP UART 38400 differ; actual handoff/baud switching not established. Do not change settings blindly.

After explicit approval and qualified bench conditions, expected milestones: startCanUpdate, start Raise IAP update OK, SendCanBlockData len/shifting, sendProgress2UI, m_enCanState --> 7, UI state 3. Success alone is insufficient: reference loader final write failure may fall through to success; verify post-reboot functionality. No deliberate erase/recovery test authorized. No firmware or production app changes. This is a static source comparison, not a new binary test.
