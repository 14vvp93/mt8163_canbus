# AutoCAN replacement feasibility audit

Scope: MT8163 head unit, Mazda 3 BK, Raise RZ-MZD05. User expressed future preference to remove AutoCAN; no removal or deployment authorized. Reopened actual JADX Java files on research/raise-mzd05 using GitHub file retrieval; paths below relative to artifacts/AutoCan/jadx/sources. Decompiled Java may contain errors, not a substitute for live verification.

## Transport ownership
- com/hcn/autocan/service/CanService.java lines 820–849: MT8163 and AC8257 select /dev/ttyS2. SerialPort.openSerialPort(File, PacketManager.getBaudrate()) provides input/output streams. Not a transport through McuManager for this path.
- com/auto/serialport/SerialPort.java: System.loadLibrary("serialport"), native open(String,int) returning FileDescriptor, native close(), FileInputStream/FileOutputStream. Skips open in update/test modes and when persist.sys.filter.canSerialPort=1. Native library implementation, device-node permissions, SELinux policy and actual installed port not yet examined.
- CanService lines 675–705, 767–801, 5890–5917: primary receive ring 3072 bytes, read buffer 2048 bytes, read/analyze threads, PacketManager callback sends successful frames to worker Handler, then selected decoder.ParseData. Secondary SerialPortDataManager has different buffers (1024/256); do not confuse with primary path. CanService.sendData at 5946 packs and writes to serial stream, suppresses writes during update.
- CanService lines 6171 onward: com.hcn.request.serialport marks update mode and closes port; com.hcn.release.serialport clears mode and reopens. This is existing updater coordination, not proof of safe handoff: stream/thread lifecycle and native close semantics need validation. Do not open a second reader concurrently.
- com/hcn/autocan/CanApp.java starts CanService on application creation; BootCompletedReceiver.java also starts service for MT8163 on boot. A replacement must account for service restart and exclusive ownership.

## Protocol selection and critical ambiguity
CanService 2767–2797: several models including 1873/1874/1891/1921/1979/1980/6481/6482/6756 select Mazda_RaiseDataDecorder and packet type 3 (FD_AND_FC), 19200. Models 1876/1877 select RZC_Old_MZD_Decoder and packet type 1 (FD_STANDARD), 19200. Installed model ID is not yet verified.

PacketManager.java unpackHead_FD_AND_FC at 602 onward: FC is length-based, FD is always a fixed six-byte packet including header and checksum, regardless of its second byte. Sum is over bytes between header and checksum. This means a newly invented standard FD length-based telemetry message is not automatically compatible with stock mixed-profile parser. It can desynchronize parsing; no new command chosen. Old FD profile is separate. Need identify active model and capture real frames; retain profile-aware parser rather than guessing from ambiguous prefix.

## Functional dependencies
Mazda_RaiseDataDecorder.java ParseData 451 onward: FC 12 keys, 29 angle, 32 radar, 40 trip and doors. FD path 29 angle, 31 EQ, otherwise climate in decompiled logic (switch fall-through warning warrants checking DEX). Trip parser lines 521–549 average speed, consumption, range; not instantaneous speed. Door parser 550–563 four door flags. Climate 564 onward setpoint and AMB branch. Key handling 707–805 press/release and delayed actions, mode/volume/track/mute/phone. Clock update 1087 onward, media source callbacks 862–879, radio info and USB metadata paths. Old decoder ParseData at 832 onward: FD 12 keys, 21 climate, 27 outdoor temperature, 29 angle, 40 doors (including front/rear flags), 41 settings. Key mappings differ between old/mixed profiles.

com/hcn/base/CanDataBaseDecorder.java: onCreate at 448 registers lifecycle/system/media/camera/ACC/reverse receivers and listeners; onDestroy 504 unregisters. NotifyUI 564 calls Util.sendOutdoorTemp for temperature and writes CAN version setting for version event; PerformSWCKey 715 calls McuManager.getsInstance().injectKeyEventTimeout after mapping. These effects must be retained if needed; direct serial access does not reproduce system integration by itself. CanService.onBind 898 exposes ICustomDataServices for com.hcn.autocan.action.DATA_CTRL_SERVICE and IAirCtrlServices otherwise; clients and actual use unknown.

## Proposed migration (not implementation)
1. Read-only audit of installed model setting, exact UART owner, native library and SELinux permissions, actual byte captures and system consumers. Existing AutoCAN remains unchanged; passive observation only, no concurrent port opening.
2. Build independent host parser and typed state model from captured fixtures for the active profile. Preserve door/climate/trip distinctions and invalid/unknown data; no fabricated speed or RPM.
3. Inventory Android side effects and dependent packages, then validate independent service lifecycle and system integration. Exclusive UART ownership and rollback required before controlled stationary bench test.
4. Only after feature parity and safe handoff are demonstrated consider disabling AutoCAN; not uninstalling it first. Future custom firmware transport should be designed for independent service, while preserving compatibility during development.

No APK build, live port access, CAN transmission, firmware changes or MT8163 Tools changes. Native permissions, live traffic, installed model and bootloader remain blockers. No claim that an ordinary Android application has permission to open ttyS2 or replace privileged MCU operations.
