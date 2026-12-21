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


# Cross-reference complete TX records and literal references.
import struct
out=[]
for off in range(0,len(ram)-20,4):
    ident=struct.unpack_from("<I",ram,off)[0]
    if ident in (0x28f,0x290,0x291,0x292,0x400,0x401) and ram[off+8] in range(1,9) and ram[off+9:off+11]==b"\0\0":
        out.append(f"RAM {0x20000000+off:08x} ID {ident:03x} {ram[off:off+20].hex(' ')}")
        needle=struct.pack("<I",0x20000000+off)
        out.append("literal locations "+", ".join(hex(base+i) for i in range(0,len(code)-3,4) if code[i:i+4]==needle))
for name,start,end in [("TX conversion",0x246c,0x24c0),("mailbox",0x2324,0x23c8),("full 26 handler",0x2ff4,0x30c0),("display scheduler",0x4e90,0x4ee4),("LCD UART handler",0x2f6c,0x2ff4)]:
    out.append(name)
    for i in md.disasm(code[start:end],base+start):
        out.append(f"{i.address:08x} {i.bytes.hex():10} {i.mnemonic} {i.op_str}")
# Decode AVR initialized SRAM directly from supplied HEX.
flash={}
for line in Path("research/avr/mazda3-drive.hex").read_text().splitlines():
    b=bytes.fromhex(line[1:])
    assert sum(b)%256==0
    if b[3]==0:
        addr=int.from_bytes(b[1:3],"big")
        flash.update({addr+i:v for i,v in enumerate(b[4:-1])})
for addr in (0x100,0x108,0x110,0x1ee,0x1f6):
    if addr >= 0x1d8:
        out.append(f"AVR SRAM {addr:04x}: runtime buffer, not initialized flash data")
        continue
    data=bytes(flash[0xf54+addr-0x100+i] for i in range(8))
    out.append(f"AVR SRAM {addr:04x}: {data.hex(' ')}")
report="\n".join(out)
print(report)
(root/"report"/"info-crosscheck.txt").write_text(report)

# Owner APK can send a one-byte 06 payload. Inspect the actual persistent
# UART output record and dispatch, not the unrelated CAN DLC padding.
out=[]
for name,start,end in [("UART dispatch",0x0cb0,0x0cf0),("UART enqueue from checksum",0x0d7c,0x0dc0),("UART consumer",0x0dd0,0x0dfc),("Queue dequeue",0x2d7a,0x2ddc)]:
    out.append(name)
    for i in md.disasm(code[start:end],base+start):
        out.append(f"{i.address:08x} {i.bytes.hex():10} {i.mnemonic} {i.op_str}")
report="\n".join(out)
print(report)
(root/"report"/"info-uart-short-body.txt").write_text(report)
