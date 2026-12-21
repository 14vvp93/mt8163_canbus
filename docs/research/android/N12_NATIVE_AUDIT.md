# Native audit
Handle nonblocking UART partial writes and EAGAIN with POLLOUT and existing signal watchdog; preserve tcdrain before baud switch. Do not clear TIOCEXCL if acquisition failed. CI tests non-root rejection. Kernel uninterruptible tcdrain and physical UART ownership remain unverified. Full normal session parity passed CI #52.
