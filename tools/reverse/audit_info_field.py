"""Field INFO failure: inspect actual stock scheduler and queue ABI."""
from pathlib import Path
import json
from capstone import Cs, CS_ARCH_ARM, CS_MODE_THUMB, CS_MODE_MCLASS
root=Path("local/reverse")
assert json.loads((root/"inventory.json").read_text())["sha256"]=="263067f88b0d664c29e0dad2bf800a490ae7a124b64681f91180122512e99074"
code=(root/"code.bin").read_bytes()
base=0x08002780
md=Cs(CS_ARCH_ARM,CS_MODE_THUMB|CS_MODE_MCLASS)
ram=(root/"ram.bin").read_bytes()
record=ram[0x4a0:0x4b4]
lines=["Initial 28F record: "+record.hex(" "), "Initial predicate: "+str(record[:11]==bytes([0x8f,2,0,0,0,0,0,0,8,0,0]) and not record[15]&8)]
for name,start,end in [("periodic selector",0x4e70,0x4ee4),("foreground flags",0x4ee4,0x4fac),("timer flags",0x48c8,0x49b8),("CAN enqueue",0x245c,0x246c),("queue insertion",0x2d04,0x2d6a),("stock INFO",0x2e60,0x2f6c),("other 28F writer",0x2ff4,0x3050),("scheduler caller",0x101c,0x1050),("ADC callback",0x47b4,0x4820),("CAN401",0x27e0,0x2820)]:
    lines.append(name)
    for i in md.disasm(code[start:end],base+start):
        lines.append(f"{i.address:08x} {i.bytes.hex():10} {i.mnemonic} {i.op_str}")
report="\n".join(lines)
print(report)
(root/"report"/"info-field.txt").write_text(report)
