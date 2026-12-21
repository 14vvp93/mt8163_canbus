# Native UART probe
TEST UART extracts the matching ARM helper and requests RPC 4 through su. The helper checks root, existing owners, exclusive open and termios access. No baud change or UART write. AutoCan is not stopped automatically. Physical SELinux/root compatibility and RPC timeout remain unverified; update stays disabled.
