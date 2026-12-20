# Package 11 — LCD transport boundary

Integration run 50658791429 passed after correcting stack inventory and ELF disassembly paths. Flash remains 4828 bytes. Full stack bound is unresolved.

Do not duplicate the existing stock UART07 writer in the V0113 patch. The existing host decoder evidence (../display/RAISE_DISPLAY_UART_HOST_HOOK.md) establishes LEN=15, CMD=07, twelve ASCII bytes padded with 0x20, FD framing and additive checksum. Example: FD 0F 07 4D 41 5A 44 41 20 33 20 42 4B 20 20 C3. Use existing CanService.sendData path with updater guard. Do not open a competing UART.

Android overlay requirements: retain latest original stock text independently from replacement; clone payload; apply only to verified Mazda decoder and exact body shape; restore latest stock text on explicit disable when service is available. No claim of automatic restoration on physical disconnect: stock firmware has no demonstrated overlay lease. That feature requires separate target design and hardware qualification if requested. Do not modify INFO or climate fields. Existing stock LCD functionality remains unchanged.

No Android implementation, firmware LCD changes or physical verification in this checkpoint. No installation export. Next actionable task: implement and test the Android text codec and ownership policy in mt8163_tools development, then verify actual service hook on device.
