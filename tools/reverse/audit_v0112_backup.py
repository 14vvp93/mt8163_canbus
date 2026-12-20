"""Inspect the owner's N12 backup ZIP against an independently obtained reference.

Offline only. Does not distribute firmware, create an installation image or
perform target I/O. All addresses are full flash-relative unless stated.
"""
import collections
import difflib
import hashlib
import json
import re
import struct
import sys
import zipfile
import zlib
from pathlib import Path

BASE = 0x08000000
SIZE = 0x20000
APP = 0x2800
BLOCK = 1024
TARGET_SHA = "e04e37d908134553b905fc105344be117a23f454343e9d4c8a9415711b9bd9c0"
REFERENCE_SHA = "7bcba9bae9c3d0adfd806d4c6a104c510f9179e56b891ad8d7e08fcd4e92bc0a"
IDs = (0x86, 0x285, 0x2a0, 0x39e, 0x3f3, 0x400, 0x401, 0x433,
       0x43e, 0x445, 0x470, 0x482, 0x48b, 0x79d, 0x7ff)
IDENTITY = {
    "DPIDR": 0x2ba01477, "CPUID": 0x410fc241,
    "CANDIDATE_DBG_ID": 0x31244317, "VTOR": BASE + APP,
    "CANDIDATE_RDP1": 1, "CANDIDATE_RDP2": 0,
    "N32_CANDIDATE_FLASH_OB": 0x03fffc1e,
    "CTRL_STAT_FINAL": 0xf0000040,
}


def check(condition, message):
    if not condition:
        raise ValueError(message)


def sha(data):
    return hashlib.sha256(data).hexdigest()


def verify_session(image, log):
    records = log.splitlines()
    chunks = []
    current = None
    for line in records:
        if line.startswith("> DUMP "):
            check(current is None, "Incomplete previous block")
            offset = int(line.split()[-1], 16)
            expected = len(chunks) % (SIZE // BLOCK) * BLOCK
            check(offset == expected and len(chunks) < 2 * SIZE // BLOCK, "Block order")
            current = collections.defaultdict(list)
            current["offset"] = offset
        elif line == "DUMP DONE; pins high impedance":
            check(current is not None, "Unexpected DONE")
            offset = current["offset"]
            for key, expected in IDENTITY.items():
                check(current[key] == [expected], "Identity/status " + key)
            check(current["BACKUP_BLOCK"] == [BASE + offset], "Block address")
            words = current["BACKUP_WORD"]
            check(len(words) == BLOCK // 4, "Block word count")
            data = struct.pack("<256I", *words)
            check(current["BACKUP_CRC"] == [zlib.crc32(data)], "Block CRC")
            check(data == image[offset:offset + BLOCK], "Block/file mismatch")
            check(current["RCC_AHB_BEFORE"] == [0x1014, 0x1015] and
                  current["RCC_AHB_AFTER"] == [0x1015, 0x1014], "Clock restore evidence")
            chunks.append(offset)
            current = None
        elif line.startswith(("ERROR", "DUMP STOP", "BACKUP_CLEANUP", "BACKUP_DMA_")):
            raise ValueError("Probe reported failure: " + line)
        else:
            match = re.fullmatch(r"([A-Z0-9_]+)=0x([0-9A-Fa-f]{8})", line)
            check(match is not None and current is not None, "Unexpected log line")
            current[match[1]].append(int(match[2], 16))
    check(current is None and len(chunks) == 2 * SIZE // BLOCK, "Incomplete session")
    return len(chunks)


def read_backup(path):
    with zipfile.ZipFile(path) as z:
        check(z.testzip() is None, "ZIP CRC failure")
        files = {}
        for entry in z.infolist():
            if not entry.is_dir():
                name = Path(entry.filename).name
                check(name not in files, "Duplicate file " + name)
                files[name] = z.read(entry)
    image = files["full-flash-128k.bin"]
    check(len(image) == SIZE and image == files["pass1.bin"] == files["pass2.bin"],
          "Passes differ or wrong size")
    check(files["SHA256SUMS.txt"].decode("ascii").split() ==
          [sha(image), "full-flash-128k.bin"], "SHA manifest")
    blocks = verify_session(image, files["session.log"].decode("ascii"))
    return image, blocks, sha(files["session.log"])


def decompress_ram(data, size):
    out = bytearray()
    p = 0

    def read():
        nonlocal p
        check(p < len(data), "Truncated initialization stream")
        value = data[p]
        p += 1
        return value

    while len(out) < size:
        c = read()
        count = ((c & 7) or read()) - 1
        n = (c >> 4) or read()
        check(count >= 0, "Invalid literal length")
        out.extend(read() for _ in range(count))
        if c & 8:
            delta = read()
            check(0 < delta <= len(out), "Invalid backreference")
            for _ in range(n + 2):
                out.append(out[-delta])
        else:
            out.extend(bytes(n))
        check(len(out) <= size, "Initialization overflow")
    check(len(data) - p <= 3 and not any(data[p:]), "Unexpected initialization tail")
    return bytes(out), p


def describe(image, descriptor):
    src, dst, size, fn, end, zdst, zsize, zfn = struct.unpack_from("<8I", image, descriptor)
    check((dst, size, zdst, zsize) == (0x20000000, 1524, 0x200005f4, 0x20b4),
          "Unexpected RAM layout")
    check(BASE + APP < src < end <= BASE + SIZE, "Scatter extent")
    check(not any(v != 0xff for v in image[end - BASE:]), "Used bytes after app")
    ram, consumed = decompress_ram(image[src - BASE:end - BASE], size)
    pairs = [struct.unpack_from("<II", ram, i) for i in range(0x574, 0x5f4, 8)]
    check(tuple(i for i, _ in pairs[:-1]) == IDs and pairs[-1] == (0, 0), "CAN table")
    check(all(p & 1 and BASE + APP <= p < end for _, p in pairs[:-1]), "CAN pointer")
    return {"application_bytes": end - BASE - APP, "application_sha256": sha(image[APP:end-BASE]),
            "erased_tail_bytes": BASE + SIZE - end, "app_end_exclusive": end,
            "ram_sha256": sha(ram), "ram_stream_bytes": consumed,
            "ram_init_source": src, "ram_end_exclusive": zdst + zsize,
            "handlers": pairs[:-1]}, ram


def bl_target(data, offset):
    a, b = struct.unpack_from("<HH", data, offset)
    if a >> 11 != 0b11110 or b & 0xd000 != 0xd000:
        return None
    s = (a >> 10) & 1
    i1 = 1 ^ s ^ ((b >> 13) & 1)
    i2 = 1 ^ s ^ ((b >> 11) & 1)
    delta = (s << 24) | (i1 << 23) | (i2 << 22) | ((a & 1023) << 12) | ((b & 2047) << 1)
    if delta & (1 << 24):
        delta -= 1 << 25
    return offset + 4 + delta


def compare(target, reference):
    check(sha(target) == TARGET_SHA and sha(reference) == REFERENCE_SHA, "Unpinned inputs")
    check(target[:APP] == reference[:APP], "Loader differs")
    a, aram = describe(target, 0x7b5c)
    b, bram = describe(reference, 0x7b48)
    check(target[0x2cac:0x2ce0] == reference[0x2cac:0x2ce0], "Dispatcher bytes")
    check(struct.unpack_from("<I", target, 0x2cdc)[0] == 0x20000574, "Dispatcher table base")
    for image, caller in [(target, 0x7724), (reference, 0x7710)]:
        check(bl_target(image, 0x2d26) == 0x2cac, "Dispatch edge")
        check(bl_target(image, caller) == 0x2ce0, "Consumer edge")
    same_handlers = sum(x == y for x, y in zip(a["handlers"], b["handlers"]))
    check(same_handlers == 14, "Handler map changed")
    check(a["handlers"][-1][1] == b["handlers"][-1][1] - 4, "7FF pointer shift")
    equal_intervals = []
    for (can_id, ptr), (_, following) in zip(a["handlers"][:13], a["handlers"][1:14]):
        start, end = (ptr & ~1) - BASE, (following & ~1) - BASE
        if target[start:end] == reference[start:end]:
            equal_intervals.append(can_id)
    aa = target[APP:a["app_end_exclusive"] - BASE]
    bb = reference[APP:b["app_end_exclusive"] - BASE]
    # Halfword sequence match is descriptive, not a semantic-equivalence metric.
    u = struct.unpack("<%dH" % (len(aa)//2), aa)
    v = struct.unpack("<%dH" % (len(bb)//2), bb)
    aligned_bytes = 2 * sum(x.size for x in difflib.SequenceMatcher(None, v, u, autojunk=False).get_matching_blocks())
    return {"loader_bytes": APP, "loader_sha256": sha(target[:APP]),
            "target": a, "reference": b, "same_handler_addresses": same_handlers,
            "equal_bounded_handler_intervals": equal_intervals,
            "initialized_ram_differing_bytes": sum(x != y for x, y in zip(aram, bram)),
            "aligned_equal_application_bytes": aligned_bytes,
            "observer_call_address": BASE + 0x2d26, "restoration_verified": False}


def main():
    check(len(sys.argv) == 3, "Usage: audit_v0112_backup.py raise-backup.zip V0113-full.bin")
    image, blocks, log_sha = read_backup(sys.argv[1])
    result = compare(image, Path(sys.argv[2]).read_bytes())
    result.update({"target_sha256": sha(image), "session_log_sha256": log_sha,
                   "verified_log_blocks": blocks})
    print(json.dumps(result, indent=2))


if __name__ == "__main__":
    main()
