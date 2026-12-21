# N12 root transport
Native helper and Java RPC adapter added but not wired into UI or packaged. Uses TIOCEXCL, proc fd checks, raw termios and restoration on normal EOF. Remaining: bounded RPC/write timeout, signal cleanup, Android NDK packaging, root/SELinux validation, lifecycle ownership and hardware tests. Do not enable flashing yet.
