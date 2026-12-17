"""Read-only, SHA-pinned inspection of the original AutoCanUpgrade DEX.
No APK execution, serial access, request/response frame generation or image output.
"""
import argparse
import hashlib
import io
import json
import struct
import zipfile
from pathlib import Path

APK_SHA = "86ab50bd0752ed3b19ffa65d2afb809b4fc5305e0b5e2dd91ecd26e590cd40da"

# Exact DEX instruction units from the archived APK. Offsets are code_item
# locations plus 16-byte header and 2*unit; not physical device addresses.
ANCHORS = [
    ("file_length_to_int_and_array", 0x37B14, 0x3A,
     "106e 0644 0002 010b 1184 1223 02dc a25b 04f6"),
    ("file_read_buffer", 0x37B14, 0x43, "0213 1000 2223 02dc"),
    ("request_unsigned_count_and_be24", 0x35678, 0x148,
     "0048 090d 0148 070d 11d5 00ff 01e0 1001 0248 030d 22d5 00ff b2b8 21b0 0d48 040d ddd5 00ff d1b0"),
    ("response_array_size", 0x3557C, 0x22, "00d8 0806 0123 02dc"),
    ("response_length_n_plus_four_to_byte", 0x3557C, 0x30,
     "02d8 0406 228d 2412 024f 0401"),
    ("response_offset_be24", 0x3557C, 0x3B,
     "02e1 1007 22d5 00ff 228d 4412 024f 0401 02e1 0807 22d5 00ff 228d 5412 024f 0401 72d5 00ff 228d 6412 024f 0401"),
    ("arraycopy_to_response", 0x3557C, 0x51,
     "5254 0498 2254 04f6 7412 5671 0723 4172"),
    ("start_ignores_file_load_result", 0x35CA8, 0xC,
     "4054 0498 106e 0589 0000 4054 049e"),
    ("incoming_receiver_limit", 0x381E8, 0x12, "0013 00c8 2059 04fc"),
]


def check_anchors(dex):
    for name, method, unit, words in ANCHORS:
        expected = [int(w, 16) for w in words.split()]
        count = struct.unpack_from("<I", dex, method + 12)[0]
        if unit + len(expected) > count:
            raise ValueError(f"Outside code_item: {name}")
        got = struct.unpack_from(f"<{len(expected)}H", dex, method + 16 + 2 * unit)
        if list(got) != expected:
            raise ValueError(f"Instruction mismatch: {name}")


def length_field(count):
    if not 0 <= count <= 255:
        raise ValueError("Not an unsigned count byte")
    return (count + 4) & 255


def summarize():
    # Theoretical address/length arithmetic only, not loader support.
    return {
        "offset_field_bits": 24,
        "largest_request_start": 0xFFFFFF,
        "file_read_chunk_bytes": 4096,
        "host_file_length_type": "signed Java int after long-to-int",
        "response_length_field_overflow_counts": [
            n for n in range(256) if length_field(n) != n + 4
        ],
        "max_count_without_length_wrap": 251,
        "incoming_receiver_count_limit": 200,
        "outgoing_response_size_overhead_bytes": 8,
        "actual_adapter_request_count_unknown": True,
        "loader_limit_verified": False,
        "deployment_approved": False,
    }


def self_test():
    for n in range(256):
        assert length_field(n) == (n + 4) % 256
        assert (length_field(n) == n + 4) == (n <= 251)
    assert summarize()["response_length_field_overflow_counts"] == [252, 253, 254, 255]
    # The existing original Mazda and VW sizes are both representable.
    for size in (21916, 95996):
        assert size - 1 <= summarize()["largest_request_start"]
        assert size < (1 << 31)
    # Exercise the anchor check itself without distributing the APK.
    fixture = bytearray(0x40000)
    for _, method, unit, words in ANCHORS:
        expected = [int(w, 16) for w in words.split()]
        old = struct.unpack_from("<I", fixture, method + 12)[0]
        struct.pack_into("<I", fixture, method + 12, max(old, unit + len(expected)))
        struct.pack_into(f"<{len(expected)}H", fixture, method + 16 + 2 * unit, *expected)
    check_anchors(fixture)
    for name, method, unit, _ in ANCHORS:
        index = method + 16 + 2 * unit
        fixture[index] ^= 1
        try:
            check_anchors(fixture)
        except ValueError as err:
            assert name in str(err)
        else:
            raise AssertionError(f"Accepted changed anchor: {name}")
        fixture[index] ^= 1
    print("Updater length arithmetic: all 256 count values; nine anchor mutation checks")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("apk", nargs="?")
    parser.add_argument("--self-test", action="store_true")
    args = parser.parse_args()
    if args.self_test:
        self_test()
    if not args.apk:
        if not args.self_test:
            parser.error("Provide original APK or --self-test")
        return
    apk = Path(args.apk).read_bytes()
    if hashlib.sha256(apk).hexdigest() != APK_SHA:
        raise ValueError("Expected exact archived AutoCanUpgrade APK")
    with zipfile.ZipFile(io.BytesIO(apk)) as archive:
        check_anchors(archive.read("classes.dex"))
    print(json.dumps({"apk_sha256": APK_SHA, "verified_anchors": [a[0] for a in ANCHORS],
                      **summarize()}, indent=2))


if __name__ == "__main__":
    main()
