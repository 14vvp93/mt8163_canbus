# MT8163 integration and archived UART replay

Read-only audit of public_worker main logs and CarServises sources, AutoCAN sources on research/raise-mzd05, and committed raise_uart_host_parser.mjs. No changes on main or MT8163 Tools.

## Real UART evidence

Extracted complete hexadecimal chunks from CanService rev: lines and replayed each log separately through each profile of the committed host parser, without transmitting anything.

| Log | Chunks | Bytes | Valid standard FD | Valid mixed | Final pending bytes |
|---|---:|---:|---:|---:|---:|
| mt8163_full_logca29.11.txt | 317 | 6650 | 155 | 0 | 0 |
| mt8163_full_logcat222.txt | 621 | 13339 | 307 | 0 | 0 |
| mt8163_logcat_dialog.txt | 722 | 15220 | 355 | 0 | 0 |
| Total | 1660 | 35209 | 817 | 0 | 0 |

All accepted frames identical FD090000000000000009; no positive semantic Raise vehicle evidence. Streams also include textual debug output. First log explicitly records hcnhw/can_type_settings = 1:SimpleSoft->Mazda/Opel->M3_XP02. Do not assume all logs are Raise or that currently installed adapter/profile is the same. Two other logs failed UTF-8 retrieval and were not used. Counts are for recorded log chunks, not proof of complete physical stream. Second log contains three Can_Service set serial port /dev/ttyS2 lines, independently corroborating Android port choice. Parser replay confirms correct framing for these repeated packets in noise, not full protocol compatibility.

## Vendor MCU interface

Main artifacts/CarServises/jadx/boot-carservices_classes/sources/android/carsource/McuManager.java lines 26 and 156–166: obtains IMcuManager via ServiceManager.getService("mcu_service"), forwards injectKeyEventTimeout(keycode, timeout). McuService.java 972–975 invokes getInjectedKeyButton(keycode).setPressedTimeout(timeout). Separate injectKeyEvent at 979 handles pressed/released state. No explicit permission check in these method bodies; this does NOT establish permission for a normal app because Binder service lookup, SELinux, hidden APIs and other layers may restrict access. McuService dump path checks android.permission.DUMP; not a general permission conclusion. No key injection performed. CarStatus accesses separate carstatus Binder service, no evidence that replacing it is necessary.

## Ambient temperature integration

AutoCAN com/hcn/util/Util.java 715–721 sends broadcast with action hcn.air.outdoor_temp and string extra hcn.air.extra.outdoor_temp (HCNConstants.java 71–72). getSystemTemp at 739 applies configured Celsius/Fahrenheit conversion. CanDataBaseDecorder.NotifyUI calls this path for OutdoorTempType. Receiver inventory still incomplete; MtkSystemUI README did not identify it. Preserve system integration contract after validating actual receiver, do not broadcast during current offline research. AutoCAN also announces action.hcn.initcan; consumers not established.

## Architecture recommendation

Keep transport separate from semantic decoder and state. Keep Android integration as separate adapter layer. For coexistence observation, use existing authorized receive path without opening a competing serial reader. For eventual independent implementation, validate exclusive UART ownership, device-node DAC and SELinux access, native ABI, Binder visibility and lifecycle on stationary bench. Ordinary APK feasibility not established. Do not weaken SELinux, remove AutoCAN, or alter permissions based on this audit. Need read-only device evidence (port metadata, active profile, service ownership, security context) and actual Raise capture. Existing logs cannot prove instantaneous speed, RPM or cabin temperature. No hardware operations, flashing, APK builds or changes to original firmware.
