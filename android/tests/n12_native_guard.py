# Native helper must fail closed without root or target UART.
import subprocess, os
assert os.geteuid()!=0, "Run as ordinary CI user"
p=subprocess.run(["/tmp/n12_uart"],input=b"\x04\x00\x00",capture_output=True,timeout=5)
assert p.returncode!=0
assert p.stdout==b"\x01\x00\x0dRoot required",p.stdout
print("Native helper non-root rejection PASS")
