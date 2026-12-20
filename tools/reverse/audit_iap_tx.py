"""Offline N12 IAP direct Thumb branch audit. No target I/O."""
import hashlib
import sys
from struct import unpack_from
from pathlib import Path

SHA = "8857c668574ec68f1119850e5e3514eb5727a54f7f114fb7793fa81abf52dd50"
# Offset and instruction bytes from the pinned loader. Sparse CI fixture.
SITES = """
0768 fff71cff
078e fff709ff
07b8 fff7f4fe
07de fff7e1fe
0804 fff7cefe
0830 fff7b8be
1980 fef710fe
19b2 fef7f7fd
1b1a fef743fd
1b2c fef73afd
1b36 fef735fd
1b82 fef70ffd
1d06 fef74dfc
1ff0 fef7d8fa
218c fef70aba
21bc fef7f2f9
21f2 fef7d7b9
222c fef7baf9
"""
TAIL = {0x830, 0x218c, 0x21f2}


def signed(x, bits):
    sign = 1 << (bits - 1)
    return (x ^ sign) - sign


def branches(data, target):
    hits = {}
    for pc in range(0, len(data) - 1, 2):
        a, = unpack_from("<H", data, pc)
        kind = "B"
        if a >> 11 == 0b11100:
            delta = signed(a & 2047, 11) * 2
        elif a >> 11 == 0b11110 and pc + 4 <= len(data):
            b, = unpack_from("<H", data, pc + 2)
            if b & 0x9000 != 0x9000:
                continue
            kind = "BL" if b & 0x4000 else "B.W"
            s = (a >> 10) & 1
            i1 = 1 ^ s ^ ((b >> 13) & 1)
            i2 = 1 ^ s ^ ((b >> 11) & 1)
            high = (s << 2) | (i1 << 1) | i2
            delta = signed((high << 21) | ((a & 1023) << 11) | (b & 2047), 24) * 2
        else:
            continue
        if pc + 4 + delta == target:
            hits[pc] = kind
    return hits


# Two paths converge on MOVS r0,#0x7d and the same BL.
SHARED = {0x73a: "3f4905221b3111e0", 0x760: "354903220d317d20", 0x838: "38000020"}


def check(data):
    for pc, raw in SHARED.items():
        if not data.startswith(bytes.fromhex(raw), pc):
            raise ValueError(f"shared sender changed at {pc:x}")
    if branches(data, 0x766).get(0x740) != "B":
        raise ValueError("missing five-byte send path")
    expected = {}
    for row in SITES.strip().splitlines():
        offset, raw = row.split()
        pc = int(offset, 16)
        expected[pc] = "B.W" if pc in TAIL else "BL"
        if data[pc:pc+4] != bytes.fromhex(raw):
            raise ValueError(f"site changed at {offset}")
    if len(expected) != 18 or branches(data, 0x5a4) != expected:
        raise ValueError("frame builder references changed")
    if branches(data, 0x880) != {0x54e: "BL", 0x5e4: "BL"}:
        raise ValueError("queue references changed")


def regression():
    sample = bytearray(10240)
    for row in (SITES + "054e 00f097f9\n05e4 00f04cf9").strip().splitlines():
        offset, raw = row.split()
        pc = int(offset, 16)
        sample[pc:pc+4] = bytes.fromhex(raw)
    for pc, raw in SHARED.items():
        chunk = bytes.fromhex(raw)
        sample[pc:pc+len(chunk)] = chunk
    check(sample)
    for pc, replacement in [(0x740, b"\0\0"), (0x218c, b"\0\0"), (0x5a0, b"\0\xe0")]:
        changed = sample.copy()
        changed[pc:pc+2] = replacement
        try:
            check(changed)
        except ValueError:
            continue
        raise AssertionError("missed changed branch")
    print("N12 sparse fixture: 15 BL, 3 B.W, 2 queue calls, three mutations rejected")


# Decimal (offset, length) relative to 0x20000038, in comparison order.
FIELDS = ((13, 3), (27, 5), (1, 2), (37, 12), (5, 2), (9, 2), (19, 4))
INITIAL = bytes.fromhex(
    "0001000100050005000600060008000008000009000000090000000300000000"
    "0300000000040000000000000000000000040000000000000000000000"
)


def report(buf):
    # Model a single visit with stable inputs and a successful output queue.
    phase = buf[0]
    buf[0] ^= 1
    sent = []
    for i in (phase, 2, 3, 4, 5, 6):
        start, size = FIELDS[i]
        end = start + size
        value = buf[start:end]
        if value != buf[end:end+size]:
            buf[end:end+size] = value
            sent.append(i)
    return sent


def check_fields(data):
    src, dst, length, copy = unpack_from("<4I", data, 0x2414)
    base, = unpack_from("<I", data, 0x838)
    offset = src - 0x08000000 + base - dst
    if (offset, length, copy) != (0x246c, 196, 0x08001788):
        raise ValueError("startup mapping changed")
    if data[offset:offset+61] != INITIAL:
        raise ValueError("initial pairs changed")
    for target, pc, kind in [(0x1848, 0x228c, "BL"), (0x674, 0x18ca, "BL"),
                             (0x714, 0x680, "B.W"), (0x1a14, 0x19fa, "B.W")]:
        if branches(data, target).get(pc) != kind:
            raise ValueError(f"dispatch changed at {pc:x}")


def test_fields():
    if len(INITIAL) != 61 or INITIAL[0] or report(bytearray(INITIAL)):
        raise AssertionError("unexpected initial report")
    for phase in range(2):
        for mask in range(128):
            buf = bytearray(INITIAL)
            buf[0] = phase
            for i, (start, size) in enumerate(FIELDS):
                if mask & (1 << i):
                    buf[start+size-1] ^= 1
            first = report(buf)
            second = report(buf)
            wanted = [i for i in range(7) if mask & (1 << i)]
            if first != [i for i in wanted if i != 1-phase] or second != [i for i in wanted if i != phase and i < 2]:
                raise AssertionError((phase, mask, first, second))
            if report(buf) or report(buf):
                raise AssertionError("repeated unchanged report")
    for pos in range(1, 61):
        buf = bytearray(INITIAL)
        buf[pos] ^= 1
        expected, = [i for i, (start, n) in enumerate(FIELDS) if start <= pos < start+2*n]
        if report(buf) + report(buf) != [expected]:
            raise AssertionError(pos)
    print("7D model: 256 phase/mask cases and 60 single-byte changes passed")


if __name__ == "__main__":
    regression()
    test_fields()
    if len(sys.argv) == 2:
        image = Path(sys.argv[1]).read_bytes()
        if len(image) != 10240 or hashlib.sha256(image).hexdigest() != SHA:
            raise ValueError("wrong reference loader")
        check(image)
        check_fields(image)
        print("Full pinned IAP scan passed")
