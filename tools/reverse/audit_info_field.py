"""Field INFO failure: inspect actual stock scheduler and queue ABI."""
from pathlib import Path
import json
from capstone import Cs, CS_ARCH_ARM, CS_MODE_THUMB, CS_MODE_MCLASS
root=Path("local/reverse")
assert json.loads((root/"inventory.json").read_text())["sha256"]=="263067f88b0d664c29e0dad2bf800a490ae7a124b64681f91180122512e99074"
code=(root/"code.bin").read_bytes()
base=0x08002780
md=Cs(CS_ARCH_ARM,CS_MODE_THUMB|CS_MODE_MCLASS)
lines=[]
for name,start,end in [("periodic selector",0x4e70,0x4ee4),("foreground flags",0x4ee4,0x4fac),("timer flags",0x48c8,0x49b8),("CAN enqueue",0x245c,0x246c),("queue insertion",0x2d04,0x2d6a),("stock INFO",0x2e60,0x2f6c),("ADC callback",0x47b4,0x4820),("CAN401",0x27e0,0x2820)]:
    lines.append(name)
    for i in md.disasm(code[start:end],base+start):
        lines.append(f"{i.address:08x} {i.bytes.hex():10} {i.mnemonic} {i.op_str}")
report="\n".join(lines)
print(report)
(root/"report"/"info-field.txt").write_text(report)
