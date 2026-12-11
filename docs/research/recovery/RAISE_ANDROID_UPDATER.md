# Raise Android updater: UPG data flow

Source: user-supplied AutoCanUpgrade.apk (886091 bytes), SHA256 86ab50bd0752ed3b19ffa65d2afb809b4fc5305e0b5e2dd91ecd26e590cd40da. ZIP contains classes.dex (633216 bytes) and no bundled native libraries. Actual local Python DEX table and instruction-width-aware code_item inspection performed, no APK execution. Offsets below are DEX code_item byte offsets and instruction offsets are 16-bit code units.

## File to UART path

- CanRaiseUpdate.startCanUpdate (0x35CA8) calls CanUpdateData.ExitUpdateMode then EnterUpdateMode, schedules initial exchange.
- CanUpdateData.EnterUpdateMode (0x37B14) opens the selected FileInputStream, reads in 4096-byte chunks, accumulates mCanData and mDataLenth. Allocation and copying at units 0x3A–0xAC. No bit transformation or decompression in this method.
- CanRaiseUpdate.SendCanBlockData (0x3557C): allocate N+8, populate header, command, length, subcommand and 24-bit big-endian file offset, copy exactly N bytes from mCanUpdateData.mCanData at requested offset using System.arraycopy (units 0x51–0x58), calculate frame checksum using Utility.CanCRC, enqueue to CanUpGradeManager.SendCanDataCommand.
- CanUpGradeManager.SendCanDataCommand (0x37360) stores same byte array and length into queued McuPackageData. sendToCan (0x37848) writes the array to serial OutputStream at units 0x0B–0x16. No intermediate codec in this traced path.
- Utility.CanCRC (0x3A6F0) loops over selected byte range and returns bitwise complement of sum modulo 256. This is a transport checksum, not firmware authentication. SendCanBlockData computes it over bytes 1 through N+6 inclusive (end-exclusive N+7). SendCanCommand (0x35220) similarly excludes initial header.
- CanUpdateData.getmCrcResult (0x37E9C) exists but direct invocation found in CanSimpleSoftUpdate, not CanRaiseUpdate, in inspected manager code. Do not transplant that algorithm to Raise. No host-side whole-image validation identified in traced Raise flow; validation may still occur on adapter.

## Adapter-directed transfer and status

CanRaiseUpdate.parseData (0x35678) checks response command 0x69 at byte index1. At code units 0x148–0x17D it reads requested N from byte4 and assembles 24-bit big-endian file offset from bytes5..7, then invokes SendCanBlockData. This is adapter-directed offset/length transfer, not host-decoded fixed 64-byte blocks. Packed-switch at 0x254 resolves response subtypes 0x81..0x87 to readiness, rejection, progress, error, completion and two version responses (version types 0x86 IAP, 0x87 application). Separate branches handle initial exchange and data requests. Exact state-dependent meanings and all error resource labels need further verification. No physical request sizes, bootloader readback facility, authentication or recovery method established.

CanUpdateUnPack.UnpackRasie (0x38384; original misspelling) implements a streaming 0x2E frame decoder with length/count tracking and checksum check. This aligns with the existing application UART mode1, but update protocol is distinct. Do not confuse standard runtime FD/FC packets and IAP framing.

## MT8163 transport

CanUpGradeManager constructor defaults to 38400 baud. init reads Settings.System car_serial_baud with default 38400. OpenSerialPort (0x36BDC) includes an MT8163 branch selecting /dev/ttyMT1. Actual selected baud on user's unit not verified, and not necessarily the runtime baud inferred for Raise (19200). Serial implementation is external to this APK.

## Implication and next work

The original UPG bytes reach the adapter unchanged as payload. This substantially narrows the missing codec/validation investigation to adapter-side code and update metadata. It does not establish that arbitrary modified bytes are accepted or that the full decode mask schedule has been recovered. Prioritize offline UPG header/trailer analysis across multiple genuine Raise firmware files and mapping IAP status/error resources; obtain an original bootloader dump only through authorized non-destructive bench readback if possible. No live commands, flashing, modified image or device tests. Uploaded APK itself not committed; this report records findings only.
