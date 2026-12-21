#!/usr/bin/env python3
"""Experimental N12 updater; Python 3 on rooted Android, isolated bench only."""
import argparse
import glob
import hashlib
import os
import select
import termios
import time
from pathlib import Path

PORT = "/dev/ttyS2"
MAGIC = bytes.fromhex("5e 6a ea 87")
VERSION = b"IAP-RZ-00-0002-N12"

def frame(payload):
    body = bytes([0xd9, len(payload)]) + payload
    return b"\x2e" + body + bytes([~sum(body) & 255])

def packets(buf):
    while buf:
        if buf[0] != 0x2e:
            del buf[0]
            continue
        if len(buf) < 3:
            return
        n = buf[2]
        if buf[1] != 0x69 or not 1 <= n <= 200:
            del buf[0]
            continue
        if len(buf) < n + 4:
            return
        p = bytes(buf[:n+4])
        if (sum(p[1:]) & 255) != 255:
            del buf[0]
            continue
        del buf[:n+4]
        yield p[3:-1]

def configure(fd, baud):
    a = termios.tcgetattr(fd)
    a[0] = a[1] = a[3] = 0
    a[2] = termios.CS8 | termios.CREAD | termios.CLOCAL
    a[4] = a[5] = baud
    a[6][termios.VMIN] = 0
    a[6][termios.VTIME] = 0
    termios.tcsetattr(fd, termios.TCSANOW, a)
    termios.tcflush(fd, termios.TCIFLUSH)

def run(fd, image, write):
    buf = bytearray()
    def send(data):
        print("TX", data.hex(" "), flush=True)
        while data:
            n = os.write(fd, data)
            if n <= 0:
                raise RuntimeError("UART write failed")
            data = data[n:]
        termios.tcdrain(fd)
    def receive():
        if select.select([fd], [], [], .05)[0]:
            data = os.read(fd, 4096)
            if data:
                print("RX", data.hex(" "), flush=True)
                buf.extend(data)
        return list(packets(buf))
    configure(fd, termios.B19200)
    print("Listening at 19200", flush=True)
    until = time.monotonic() + 7
    while time.monotonic() < until:
        receive()
    buf.clear()
    send(bytes.fromhex("d9 46 8c ee"))
    configure(fd, termios.B38400)
    buf.clear()
    print("Listening at 38400", flush=True)
    deadline = time.monotonic() + 5
    next_query = 0
    verified = False
    while time.monotonic() < deadline:
        if time.monotonic() >= next_query:
            send(frame(b"\x06"))
            next_query = time.monotonic() + 1
        for p in receive():
            if p[0] == 0x86 and p[1:].rstrip(b"\0") == VERSION:
                verified = True
                break
        if verified:
            break
    if not verified:
        raise RuntimeError("No verified live N12 IAP reply")
    print("Verified N12 IAP", flush=True)
    if not write:
        return
    deadline = time.monotonic() + 5
    next_query = 0
    ready = False
    covered = bytearray(len(image))
    while time.monotonic() < deadline:
        if not ready and time.monotonic() >= next_query:
            send(frame(b"\x01" + MAGIC))
            next_query = time.monotonic() + .2
        for p in receive():
            cmd = p[0]
            if cmd == 1 and p[1:] == MAGIC:
                if not ready:
                    send(frame(b"\x81"))
                    ready = True
                    deadline = time.monotonic() + 10
            elif cmd == 2:
                if not ready or len(p) != 5:
                    raise RuntimeError("Unexpected block request")
                n, off = p[1], int.from_bytes(p[2:5], "big")
                if not 1 <= n <= 64 or off+n > len(image):
                    raise RuntimeError("Invalid block range")
                send(frame(b"\x83" + p[2:5] + image[off:off+n]))
                covered[off:off+n] = b"\x01"*n
                deadline = time.monotonic() + 10
            elif cmd in (0x82, 0x84):
                raise RuntimeError("Loader error " + p.hex())
            elif cmd == 0x83 and len(p) >= 2:
                print("Loader progress", p[1], flush=True)
            elif cmd == 0x85:
                if not ready or not all(covered):
                    raise RuntimeError("Success reported without full request coverage")
                print("Loader reported success; flash readback not verified", flush=True)
                return
    raise RuntimeError("Timeout; do not power-cycle or retry blindly")

def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--upg", type=Path)
    ap.add_argument("--sha256")
    ap.add_argument("--write", action="store_true")
    args = ap.parse_args()
    if os.geteuid() != 0:
        raise SystemExit("Root required")
    image = b""
    if args.write:
        if not args.upg or not args.sha256:
            raise SystemExit("UPG and independently verified SHA256 required")
        image = args.upg.read_bytes()
        if len(image) != 27484 or hashlib.sha256(image).hexdigest() != args.sha256.lower():
            raise SystemExit("Candidate size/hash mismatch")
        if input("Experimental bench write; type FLASH-N12: ") != "FLASH-N12":
            return
    for path in glob.glob("/proc/[0-9]*/fd/*"):
        try:
            target = os.readlink(path)
        except OSError:
            continue
        if target == PORT:
            raise SystemExit("UART busy: " + path)
    fd = os.open(PORT, os.O_RDWR | os.O_NOCTTY)
    old = termios.tcgetattr(fd)
    try:
        run(fd, image, args.write)
    finally:
        termios.tcsetattr(fd, termios.TCSANOW, old)
        os.close(fd)

if __name__ == "__main__":
    main()
