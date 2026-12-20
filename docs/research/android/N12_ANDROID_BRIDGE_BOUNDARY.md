# Android bridge boundary

Android development resumed by owner. First implementation isolates exact BK control validation and stock packer body conversion (strip FD and checksum), and validates complete FC reports before forwarding. JVM regression covers all operations and slots, malformed frames and lengths. No arbitrary UART writes. This is a portable boundary only; LSPosed hook, Binder authorization, profile/update guards and device validation remain pending. Firmware and production MT8163 Tools unchanged.
