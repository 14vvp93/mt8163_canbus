"""Convert the SHA-pinned public capture into session-tagged offline records."""
import hashlib
import re
import sys
from collections import Counter
from pathlib import Path

raw = Path(sys.argv[1]).read_bytes()
assert hashlib.sha256(raw).hexdigest() == "3a6f10964c2c6b4917e55f68ebae2179921946ea6669605f7d960b635ddee448"
bus = None
session = 0
counts = Counter()
sessions = Counter()
with Path(sys.argv[2]).open("w") as out:
    for line in raw.decode("utf-8", errors="replace").splitlines():
        s = line.strip()
        cmd = s.upper()
        if cmd.startswith(">STP51") or "MS CAN (ISO" in cmd:
            bus = "MS"
        elif cmd.startswith(">STP31") or "HS CAN (ISO" in cmd:
            bus = "HS"
        if cmd == ">STMA":
            session += 1
        m = re.fullmatch(r"([0-9A-Fa-f]{3})\s+([0-8])(?:\s+((?:[0-9A-Fa-f]{2}\s*)+))?", s)
        if not m or bus != "MS":
            continue
        ident, dlc, data = m.groups()
        d = bytes.fromhex(data or "")
        if len(d) != int(dlc):
            continue
        ident = int(ident, 16)
        assert ident <= 0x7ff
        counts[ident] += 1
        sessions[session] += 1
        # Do not retain or print identifying VIN fragments. They are not
        # consumed by either model; preserve ID, DLC and record position.
        if ident in (0x4f3, 0x4f4):
            d = bytes(len(d))
        print(session, f"{ident:03x}", dlc, *(f"{v:02x}" for v in d), file=out)
assert sum(counts.values()) == 14292
assert sorted(sessions.values()) == sorted([4441,1453,1331,1665,748,3469,1185])
print("MS frames:", sum(counts.values()), "sessions:", len(sessions), "ID count:", len(counts))
