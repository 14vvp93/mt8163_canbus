"""Synthetic regression for the V0112 backup evidence inspector."""
import struct
import unittest
import zlib

from audit_v0112_backup import (
    BASE, SIZE, BLOCK, IDENTITY, verify_session, decompress_ram, bl_target,
)


class InspectorTest(unittest.TestCase):
    def test_two_passes_and_mutations(self):
        image = bytes(range(256)) * (SIZE // 256)
        words = struct.unpack("<256I", image[:BLOCK])
        payload = [f"BACKUP_WORD=0x{v:08X}" for v in words]
        records = []
        for offset in list(range(0, SIZE, BLOCK)) * 2:
            records.extend([f"> DUMP {offset:04x}",
                            *[f"{k}=0x{v:08X}" for k, v in IDENTITY.items()],
                            "RCC_AHB_BEFORE=0x00001014", "RCC_AHB_AFTER=0x00001015",
                            "RCC_AHB_BEFORE=0x00001015", "RCC_AHB_AFTER=0x00001014",
                            f"BACKUP_BLOCK=0x{BASE + offset:08X}",
                            *payload, f"BACKUP_CRC=0x{zlib.crc32(image[:BLOCK]):08X}",
                            "DUMP DONE; pins high impedance"])
        log = "\n".join(records)
        self.assertEqual(verify_session(image, log), 256)
        for bad in [
            log.rsplit("\n", 1)[0],
            log.replace("> DUMP 0400", "> DUMP 0000", 1),
            log.replace("CANDIDATE_RDP1=0x00000001", "CANDIDATE_RDP1=0x00000000", 1),
            log.replace("RCC_AHB_AFTER=0x00001014", "RCC_AHB_AFTER=0x00001015", 1),
            log.replace("BACKUP_BLOCK=0x08000000", "BACKUP_BLOCK=0x08000400", 1),
            log.replace(payload[0], "BACKUP_WORD=0x00000000", 1),
            log.replace("DUMP DONE; pins high impedance", "DUMP STOP; pins high impedance", 1),
        ]:
            with self.assertRaises(ValueError):
                verify_session(image, bad)

    def test_ram_decoder(self):
        # Two literals + one zero, then backreference of three bytes.
        self.assertEqual(decompress_ram(bytes([0x13, 0x12, 0x34, 0x19, 3]), 6),
                         (bytes([0x12, 0x34, 0, 0x12, 0x34, 0]), 5))
        for bad, n in [(b"\x13\x12", 3), (b"\x19\x00", 3),
                       (b"\x13\x12\x34", 2), (b"\x11\xff", 1)]:
            with self.assertRaises(ValueError):
                decompress_ram(bad, n)

    def test_call_decoding(self):
        # Isolated BL encoding confirmed at both revision's dispatch call.
        code = bytes.fromhex("fff7c1ff")
        self.assertEqual(bl_target(code, 0), -122)
        self.assertIsNone(bl_target(bytes(4), 0))


if __name__ == "__main__":
    unittest.main()
