"""Read-only IAP entry instruction evidence, original SHA gated by preparation."""
from pathlib import Path
import json
from capstone import Cs, CS_ARCH_ARM, CS_MODE_THUMB, CS_MODE_MCLASS
root = Path("local/reverse")
inv = json.loads((root / "inventory.json").read_text())
assert inv["sha256"] == "263067f88b0d664c29e0dad2bf800a490ae7a124b64681f91180122512e99074"
code = (root / "code.bin").read_bytes()
assert len(code) == 21916
md = Cs(CS_ARCH_ARM, CS_MODE_THUMB | CS_MODE_MCLASS)
base = 0x08002780
lines = []
for start, end in [(0x52fc,0x5338),(0x0cf0,0x0dc0),(0x35f0,0x3624),(0x0f58,0x0f98),(0x38a8,0x38e4),(0x0c10,0x0cf0)]:
    lines.append(f"\nRange {start:04x}..{end:04x}")
    for i in md.disasm(code[start:end],base+start):
        lines.append(f"{i.address-base:04x} {i.bytes.hex():10} {i.mnemonic} {i.op_str}")
    lines.append("raw: "+code[start:end].hex())
report = "\n".join(lines)
print(report)
(root / "report" / "iap-entry.txt").write_text(report)
