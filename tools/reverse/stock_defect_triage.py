"""Read-only triage of original application; candidates, not confirmed bugs."""
import json
from pathlib import Path
from capstone import Cs, CS_ARCH_ARM, CS_MODE_THUMB, CS_MODE_MCLASS
from capstone.arm import ARM_OP_IMM, ARM_INS_B, ARM_INS_CBZ, ARM_INS_CBNZ
root=Path("local/reverse")
out=root/"report"
image=(root/"code.bin").read_bytes()
inv=json.loads((root/"inventory.json").read_text())
analysis=json.loads((out/"analysis.json").read_text())
handlers=json.loads((out/"protocol-handlers.json").read_text())
base=inv["flashBase"]
md=Cs(CS_ARCH_ARM,CS_MODE_THUMB|CS_MODE_MCLASS)
md.detail=True
sites=[int(line.split()[0],16) for line in (out/"reachable-listing.txt").read_text().splitlines()]
loops=[]
for o in sites:
    x=next(md.disasm(image[o:o+4],base+o,count=1),None)
    if x and x.id in (ARM_INS_B,ARM_INS_CBZ,ARM_INS_CBNZ):
        for op in x.operands:
            if op.type==ARM_OP_IMM and base<=op.imm<=x.address:
                loops.append(dict(offset=o,target=op.imm-base,instruction=x.mnemonic+" "+x.op_str))
rows=[]
for h in handlers:
    reads=h["r0_load_candidates"]
    rows.append(dict(kind=h["kind"],id=h["id"],entry=h["target"],max_direct_r0_end=max((r["displacement"]+r["width"] for r in reads if not r["indexed"] and r["displacement"]>=0),default=0),indexed_reads=[r for r in reads if r["indexed"]],unknown_sites=h["unknown_sites"],reads=reads))
result=dict(source_sha256=analysis["source_sha256"],handler_candidates=rows,backward_branches=loops,limitations=["R0 may be reassigned; footprints are not proven input lengths","Backward branches are not proof of hangs","No complete IRQ, alias, IAP or stack analysis","Original application only; no modified image generated"])
assert len(rows)==27
(out/"stock-defect-triage.json").write_text(json.dumps(result,indent=2))
for r in rows:
    print("HANDLER_TRIAGE",r["kind"],hex(r["id"]),hex(r["entry"]),r["max_direct_r0_end"],"indexed",len(r["indexed_reads"]),"unknown",len(r["unknown_sites"]))
print("BACKWARD_BRANCHES",len(loops))
for r in loops:
    if r["offset"]==r["target"]: print("SELF_LOOP",hex(r["offset"]),r["instruction"])
