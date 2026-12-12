"""Whole original image analysis. Read-only; never emits installation images."""
import json, pathlib, collections, hashlib, functools
from capstone import Cs, CS_ARCH_ARM, CS_MODE_THUMB, CS_MODE_MCLASS
from capstone.arm import *
from capstone import CS_AC_READ, CS_AC_WRITE

root=pathlib.Path("local/reverse")
image=(root/"code.bin").read_bytes()
ram=(root/"ram.bin").read_bytes()
inv=json.loads((root/"inventory.json").read_text())
base=inv["flashBase"]
md=Cs(CS_ARCH_ARM, CS_MODE_THUMB|CS_MODE_MCLASS)
md.detail=True
out=root/"report"
out.mkdir(exist_ok=True)
def word(b,o): return int.from_bytes(b[o:o+4],"little")
def off(v): return (v&~1)-base
def valid(o): return 0x1c8<=o<0x5358 and not any(a<=o<b for a,b in inv["dataRanges"])
@functools.lru_cache(None)
def ins(o): return next(md.disasm(image[o:o+4],base+o,count=1),None)
# Exact RAM table evidence; add callback seeds, not speculative direct call edges.
tables=[]
for j,selector in enumerate([1,2,3,4,5,6,7,8,10]):
    a=word(image,0x3dd0+4*j)-0x20000000
    assert a==word(image,0x4790+4*j)-0x20000000
    records=[]
    for o in range(a,len(ram)-11,12):
        k,c,p=word(ram,o),ram[o+4],word(ram,o+8)
        records.append(dict(offset=o,key=k,raw=c,callback=off(p) if p else None))
        if not (k or c or p): break
    tables.append(dict(selector=selector,records=records))
assert [sum(r["callback"]==0x47b4 for r in t["records"]) for t in tables]==[4,4,4,7,4,4,4,4,4]
assert sum(r["callback"]==0x47b4 for t in tables for r in t["records"])==39
seeds={x["offset"] for x in inv["seeds"]}|set(inv["callTargets"])|{0x47b4,0x437c}
# Verified callback tail was excluded by the old range endpoint.
assert word(ram,0xf4)==base+0x437d
assert word(image,0x4378)==0x200000f0
edges=collections.defaultdict(list)
for e in inv["edges"]: edges[e["from"]].append(e)
# Decode every reachable candidate and identify direct memory operations.
# Per-function forward constant propagation with conservative join; unknown is omitted.
# Calls clobber caller-saved regs, no interprocedural pointer propagation claimed.
watch=[("key_timer",0x200000f0,0x200000f8),("key_callback",0x200003cb,0x200003d5),("aux",0x20000008,0x2000000b),("ambient",0x200003c2,0x200003c3),("second433",0x200003cd,0x200003ce),("climate",0x200003fc,0x20000404),("canLCD",0x200004a0,0x200004f0),("spi",0x2000113a,0x20001164),("settings",0x20000436,0x2000044e),("state",0x200003b4,0x200003fc),("ram_all",0x20000000,0x200026a8),("peripherals",0x40000000,0x60000000),("system",0xe0000000,0xe0100000)]
accesses=set(); unknown=set(); decoded={}; failures=set(); calls=set(); tx_tail=set()
def readreg(st,r): return st.get(r)
def value(op,st):
    if op.type==ARM_OP_IMM: return op.imm&0xffffffff
    if op.type==ARM_OP_REG:
        v=st.get(op.reg)
        if v is not None and op.shift.value:
            if op.shift.type==ARM_SFT_LSL: v=(v<<op.shift.value)&0xffffffff
            elif op.shift.type==ARM_SFT_LSR: v>>=op.shift.value
            else: return None
        return v
def memaddr(x,op,st):
    m=op.mem
    b=((x.address+4)&~3) if m.base==ARM_REG_PC else st.get(m.base)
    ix=st.get(m.index) if m.index else 0
    if b is None or ix is None: return None
    if op.shift.value:
        if op.shift.type!=ARM_SFT_LSL: return None
        ix <<= op.shift.value
    if op.subtracted: ix=-ix
    return (b+ix*(m.scale or 1)+m.disp)&0xffffffff
# Synthetic stack addresses are local to each analysis context, never real RAM.
STACK=0x71000000
def stackaddr(a): return a is not None and STACK-0x10000<=a<STACK+0x10000
argregs=(ARM_REG_R0,ARM_REG_R1,ARM_REG_R2,ARM_REG_R3)
stack_sites=set()
def width(name):
    if name in ("ldrb","strb","ldrsb"): return 1
    if name in ("ldrh","strh","ldrsh"): return 2
    if name in ("ldr","str"): return 4
    if name in ("ldrd","strd"): return 8
    return 0
def stack_load(st,a,n):
    if not all(("stack",a+i) in st for i in range(n)): return None
    return sum(st["stack",a+i]<<(8*i) for i in range(n))
def stack_store(st,a,n,v):
    for i in range(n):
        k=("stack",a+i)
        if v is None: st.pop(k,None)
        else: st[k]=(v>>(8*i))&255
def forget_stack(st):
    for k in list(st):
        if isinstance(k,tuple): st.pop(k)
# Small independent byte-overlap and unknown-store checks.
_t={}
stack_store(_t,STACK,4,0x12345678)
assert stack_load(_t,STACK+1,2)==0x3456
stack_store(_t,STACK+1,1,None)
assert stack_load(_t,STACK,4) is None
assert stack_load(_t,STACK+2,2)==0x1234
forget_stack(_t)
assert not _t
contexts=collections.deque((s,()) for s in sorted(seeds))
seen=set(contexts)
context_limit=32
context_counts=collections.Counter()
context_dropped=set()
resolved_sites=set()
def schedule(target,st,caller):
    if not valid(target): return
    args=tuple((r,st[r]) for r in argregs if r in st and not stackaddr(st[r]))
    if not args: return
    key=(target,args)
    if key in seen: return
    if context_counts[target]>=context_limit:
        context_dropped.add((caller,target));return
    context_counts[target]+=1;seen.add(key);contexts.append(key)
while contexts:
    seed,args=contexts.popleft()
    states={seed:{**dict(args),ARM_REG_SP:STACK}}; todo=collections.deque([seed])
    while todo:
        o=todo.popleft()
        if not valid(o): continue
        x=ins(o)
        if x is None: failures.add(o);continue
        decoded[o]=x.mnemonic+" "+x.op_str
        st=states[o].copy(); ops=x.operands; name=x.mnemonic.split(".")[0]
        # Always record memory operations before destination clobber.
        for op in ops:
            if op.type!=ARM_OP_MEM: continue
            a=memaddr(x,op,st)
            kind="write" if name.startswith("str") else "read" if name.startswith("ldr") else "other"
            if a is None: unknown.add((seed,o,kind));continue
            resolved_sites.add((seed,o,kind))
            if stackaddr(a): stack_sites.add((seed,o,kind))
            for label,lo,hi in watch:
                if lo<=a<hi: accesses.add((label,seed,o,kind,a))
        _,written=x.regs_access()
        new=st.copy()
        for reg in written: new.pop(reg,None)
        if ops and ops[0].type==ARM_OP_REG:
            dst=ops[0].reg; v=None
            if name in ("mov","movs","movw") and len(ops)==2: v=value(ops[1],st)
            elif name=="movt" and len(ops)==2 and dst in st: v=(st[dst]&65535)|(ops[1].imm<<16)
            elif name in ("add","adds","addw","sub","subs","subw") and len(ops) in (2,3):
                a=st.get(dst) if len(ops)==2 else value(ops[1],st)
                b=value(ops[-1],st)
                if a is not None and b is not None: v=a-b if name.startswith("sub") else a+b
            elif name in ("and","ands","orr","orrs","eor","eors","bic","bics","lsl","lsls","lsr","lsrs","mul","muls") and len(ops) in (2,3):
                a=st.get(dst) if len(ops)==2 else value(ops[1],st)
                b=value(ops[-1],st)
                if a is not None and b is not None:
                    opn=name.rstrip("s")
                    if opn=="and": v=a&b
                    elif opn=="orr": v=a|b
                    elif opn=="eor": v=a^b
                    elif opn=="bic": v=a&~b
                    elif opn=="mul": v=a*b
                    elif name.startswith("lsl"): v=a<<min(b,32)
                    elif name.startswith("lsr"): v=a>>min(b,32)
            elif name in ("uxtb","uxth") and len(ops)==2:
                a=value(ops[1],st)
                if a is not None: v=a&(255 if name=="uxtb" else 65535)
            elif name=="adr" and len(ops)==2:
                v=value(ops[1],st)
            elif name=="ldr" and len(ops)==2 and ops[1].type==ARM_OP_MEM:
                a=memaddr(x,ops[1],st)
                if a is not None and base<=a<=base+len(image)-4: v=word(image,a-base)
            if v is not None: new[dst]=v&0xffffffff
        # Track frame-local stack bytes. Unknown stores invalidate local memory.
        # Do not interpret synthetic pointers as physical RAM or propagate them to callees.
        sp=st.get(ARM_REG_SP)
        if name in ("push","pop") and sp is not None:
            regs=[op.reg for op in ops if op.type==ARM_OP_REG]
            if name=="push":
                start=sp-4*len(regs)
                for i,r in enumerate(regs): stack_store(new,start+4*i,4,st.get(r))
                new[ARM_REG_SP]=start
            else:
                for i,r in enumerate(regs):
                    v=stack_load(st,sp+4*i,4)
                    if v is not None: new[r]=v
                new[ARM_REG_SP]=sp+4*len(regs)
        elif name.startswith(("ldr","str")):
            mem=next((op for op in ops if op.type==ARM_OP_MEM),None)
            if mem is not None:
                a=memaddr(x,mem,st); n=width(name)
                # Writeback and post-index forms are not modeled here.
                if x.writeback: forget_stack(new)
                elif name.startswith("str"):
                    if a is None or (stackaddr(a) and not n): forget_stack(new)
                    elif stackaddr(a):
                        regs=[op.reg for op in ops if op.type==ARM_OP_REG]
                        if n==8:
                            for i,r in enumerate(regs[:2]): stack_store(new,a+4*i,4,st.get(r))
                        else: stack_store(new,a,n,st.get(regs[0]) if regs else None)
                elif stackaddr(a) and n:
                    regs=[op.reg for op in ops if op.type==ARM_OP_REG]
                    if n==8:
                        for i,r in enumerate(regs[:2]):
                            v=stack_load(st,a+4*i,4)
                            if v is not None: new[r]=v
                    elif regs:
                        v=stack_load(st,a,n)
                        if v is not None:
                            if name in ("ldrsb","ldrsh") and v>>(8*n-1): v-=1<<(8*n)
                            new[regs[0]]=v&0xffffffff
        elif name.startswith(("stm","ldm")): forget_stack(new)
        # Predication: retain only constants identical on both outcomes.
        if x.cc not in (ARM_CC_AL,ARM_CC_INVALID): new={r:v for r,v in new.items() if st.get(r)==v}
        if name in ("bl","blx"):
            calls.add((seed,o,x.op_str,tuple(st.get(r) for r in (ARM_REG_R0,ARM_REG_R1,ARM_REG_R2))))
            if ops and ops[0].type==ARM_OP_IMM: schedule(off(ops[0].imm),st,o)
            # Calls may mutate escaped frame pointers; invalidate all stack bytes.
            forget_stack(new)
            for reg in (ARM_REG_R0,ARM_REG_R1,ARM_REG_R2,ARM_REG_R3,ARM_REG_R12,ARM_REG_LR): new.pop(reg,None)
        if name=="b" and ops and ops[0].type==ARM_OP_IMM and off(ops[0].imm) in (0xdfc,0x05b8,0x245c):
            tx_tail.add((seed,o,tuple(st.get(r) for r in argregs)))
        es=edges[o]; nxt=o+x.size
        targets=[e["to"] for e in es if e["kind"] not in ("bl","reviewed-blx-literal","reviewed-scatter-call")]
        # Recover direct branch destinations even in callback bodies absent from
        # the earlier inventory walk. The immediate is an absolute Thumb address.
        if x.id in (ARM_INS_B,ARM_INS_CBZ,ARM_INS_CBNZ):
            targets.extend(off(op.imm) for op in ops if op.type==ARM_OP_IMM)
        stop=name in ("bx","tbb","tbh") or (name in ("pop","ldm","ldmia","ldmdb") and any(op.type==ARM_OP_REG and op.reg==ARM_REG_PC for op in ops))
        unconditional=x.id==ARM_INS_B and x.cc in (ARM_CC_AL,ARM_CC_INVALID)
        if not stop and not unconditional: targets.append(nxt)
        for t in targets:
            if not valid(t): continue
            if t in seeds and t!=seed:
                schedule(t,new,o);continue
            old=states.get(t)
            merged=new.copy() if old is None else {r:v for r,v in old.items() if new.get(r)==v}
            if old is None or merged!=old: states[t]=merged;todo.append(t)
# Complete linear listing, including data labeled as such; not a CFG proof.
with (out/"full-listing.txt").open("w") as f:
    o=0x1c8
    while o<0x53c8:
        if not valid(o): f.write(f"{o:04x} DATA {image[o:o+2].hex()}\n");o+=2;continue
        x=ins(o)
        if x: f.write(f"{o:04x} {bytes(x.bytes).hex():10} {x.mnemonic} {x.op_str}\n");o+=x.size
        else: f.write(f"{o:04x} UNKNOWN {image[o:o+2].hex()}\n");o+=2
report=dict(stack_sites=sorted(stack_sites),context_count=len(seen),context_limit_hits=sorted(context_dropped),unknown_only_sites=sorted(unknown-resolved_sites),source_sha256=inv["sha256"],seeds=sorted(seeds),decoded_count=len(decoded),decode_failures=sorted(failures),tables=tables,accesses=[dict(region=a,seed=s,offset=o,kind=k,address=v) for a,s,o,k,v in sorted(accesses)],unknown_memory_sites=[list(x) for x in sorted(unknown)],calls=[dict(seed=s,offset=o,operand=p,args=list(a)) for s,o,p,a in sorted(calls,key=lambda x:(x[0],x[1],x[2],str(x[3])))],templates=[dict(offset=o,record=ram[o:o+20].hex()) for o in range(0x4a0,0x4f0,20)],excerpt_hashes={f"{a:x}-{b:x}":hashlib.sha256(image[a:b]).hexdigest() for a,b in [(0x1480,0x1518),(0x1570,0x16b8)]},limitations=["Bounded argument-context and local stack propagation; no complete alias or return-value analysis","Unknown memory accesses retained; absence of resolved reference is not proof of absence","Function seeds and linear listing include candidates","No physical destination or loader acceptance"])
(out/"analysis.json").write_text(json.dumps(report,indent=2))
(out/"reachable-listing.txt").write_text("\n".join(f"{o:04x} {v}" for o,v in sorted(decoded.items())))
for label,lo,hi in watch:
    rows=[r for r in report["accesses"] if r["region"]==label]
    print("REGION",label,"resolved",len(rows))
    if label not in ("ram_all","peripherals","system","state"):
        for r in rows: print(f"  {r['seed']:04x} {r['offset']:04x} {r['kind']} {r['address']:08x}")
print("SUMMARY",json.dumps({k:report[k] for k in ("decoded_count","decode_failures","excerpt_hashes")}))
print("UNKNOWN_MEMORY",len(unknown),"CALLS",len(calls))
print("STACK_SITES",len(stack_sites))
print("CONTEXTS",len(seen),"LIMIT_HITS",len(context_dropped),"UNKNOWN_ONLY",len(unknown-resolved_sites))

# Targeted review bundle, printed to logs so no artifact extraction is required.
for a,b in [(0x4680,0x47b4),(0x245c,0x24ac),(0x41a4,0x42a0),(0x3d64,0x3fb8),(0x3fb8,0x40dc),(0x47b4,0x481c),(0x1cf8,0x1d80),(0x25b4,0x2630),(0x30c0,0x34a0),(0x4324,0x4398)]:
    print("REVIEW",hex(a),hex(b))
    for x in md.disasm(image[a:b],base+a):
        print(f"{x.address-base:04x} {x.mnemonic} {x.op_str}")
print("POINTER_ARGUMENTS")
for c in report["calls"]:
    if any(v is not None and any(lo<=v<hi for _,lo,hi in watch[:7]) for v in c["args"]):
        print(json.dumps(c,separators=(",",":")))
print("UNRESOLVED_BY_ENTRY",json.dumps(collections.Counter(s for s,o,k in unknown),sort_keys=True))

# Protocol package: separate handler-local CFGs and transitive call closure.
# Keep exact input byte offsets distinct from inferred caller lengths.
def local_walk(entry):
    pending=[entry]; visited=set(); links=set(); stops=set()
    while pending:
        o=pending.pop()
        if o in visited or not valid(o): continue
        x=ins(o)
        if x is None: stops.add((o,"decode"));continue
        visited.add(o)
        name=x.mnemonic.split(".")[0]
        ops=x.operands
        call=name in ("bl","blx")
        if call:
            if ops and ops[0].type==ARM_OP_IMM: links.add((o,off(ops[0].imm),"call"))
            else: stops.add((o,"indirect_call"))
        terminal=name in ("bx","tbb","tbh") or (name in ("pop","ldm","ldmia","ldmdb") and any(op.type==ARM_OP_REG and op.reg==ARM_REG_PC for op in ops))
        if terminal: stops.add((o,name))
        targets=[e["to"] for e in edges[o] if e["kind"] not in ("bl","reviewed-blx-literal","reviewed-scatter-call")]
        if x.id in (ARM_INS_B,ARM_INS_CBZ,ARM_INS_CBNZ):
            targets.extend(off(op.imm) for op in ops if op.type==ARM_OP_IMM)
        if not terminal and not (x.id==ARM_INS_B and x.cc in (ARM_CC_AL,ARM_CC_INVALID)): targets.append(o+x.size)
        for t in targets:
            if not valid(t): stops.add((o,"outside"));continue
            if t!=entry and t in seeds: links.add((o,t,"tail_or_shared"))
            else: pending.append(t)
    return visited,links,stops
protocol=[]
listing=[]
for entry in inv["dispatch"]:
    target=entry["target"]; local,links,stops=local_walk(target)
    closure={target}; todo=[target]
    while todo:
        a=todo.pop()
        _,ll,_=local_walk(a)
        for _,b,_ in ll:
            if valid(b) and b not in closure:
                closure.add(b);todo.append(b)
    # Entry register usage is a candidate input footprint; R0 can be reassigned.
    input_reads=[]
    for o in sorted(local):
        x=ins(o)
        for op in x.operands:
            if op.type==ARM_OP_MEM and op.mem.base==ARM_REG_R0 and x.mnemonic.startswith("ldr"):
                input_reads.append(dict(offset=o,displacement=op.mem.disp,indexed=bool(op.mem.index),width=width(x.mnemonic.split(".")[0])))
    refs=[r for r in report["accesses"] if r["seed"] in closure and r["region"]=="ram_all"]
    row=dict(entry,local_instructions=len(local),closure_entries=sorted(closure),links=sorted(links),stops=sorted(stops),r0_load_candidates=input_reads,ram_refs=refs,unknown_sites=[list(x) for x in sorted(unknown-resolved_sites) if x[0] in closure])
    protocol.append(row)
    title=f"{entry['kind'].upper()} {entry['id']:03X} entry {target:04x}"
    listing.append(title)
    listing.extend(f"{o:04x} {bytes(ins(o).bytes).hex():10} {ins(o).mnemonic} {ins(o).op_str}" for o in sorted(local))
    listing.append("")
    print("HANDLER",title,"LOCAL",len(local),"CLOSURE",len(closure),"RAM_REFS",len(refs),"UNKNOWN",len(row["unknown_sites"]))
    print("HANDLER_LINKS",json.dumps(sorted(links)))
    print("HANDLER_R0_LOADS",json.dumps(input_reads))
assert len(protocol)==27
assert sum(r["kind"]=="can" for r in protocol)==15
assert sum(r["kind"]=="uart" for r in protocol)==12
assert all(r["local_instructions"] for r in protocol)
(out/"protocol-handlers.json").write_text(json.dumps(protocol,indent=2))
(out/"protocol-handlers.txt").write_text("\n".join(listing))
# Emit exact local listings in runner log for review, not reconstructed pseudocode.
print("PROTOCOL_LISTING_BEGIN")
print("\n".join(listing))
print("PROTOCOL_LISTING_END")

# Outgoing protocol audit: distinguish instruction sites from caller contexts.
# Record tail-call arguments before the branch, not after caller clobber.
tx_targets={0xdfc:"UART",0x05b8:"CAN_builder",0x245c:"CAN_queue"}
tx_sites=[]
for o in sorted(decoded):
    x=ins(o)
    if not x or not x.operands or x.operands[0].type!=ARM_OP_IMM: continue
    name=x.mnemonic.split(".")[0]
    if name not in ("bl","b"): continue
    t=off(x.operands[0].imm)
    if t not in tx_targets: continue
    row=dict(offset=o,target=t,kind=tx_targets[t],branch=name,contexts=[c for c in report["calls"] if c["offset"]==o],tail_contexts=[dict(seed=s,args=list(a)) for s,p,a in sorted(tx_tail,key=str) if p==o])
    tx_sites.append(row)
    print("TX_SITE",json.dumps(row,separators=(",",":")))
    # Local instruction window from decoded starts, not arbitrary halfword starts.
    for k in sorted(p for p in decoded if o-36<=p<=o+4):
        print(f"{k:04x} {decoded[k]}")
assert any(r["offset"]==0x2966 and r["target"]==0xdfc for r in tx_sites)
assert any(r["offset"]==0x29e8 and r["target"]==0xdfc for r in tx_sites)
assert any(r["offset"]==0x4804 and r["target"]==0xdfc for r in tx_sites)
assert ("canLCD",0x47b4,0x4816,"write",0x200004af) in accesses
assert ("state",0x47b4,0x47c2,"write",0x200003d1) in accesses
(out/"protocol-tx.json").write_text(json.dumps(tx_sites,indent=2))
print("TX_COUNTS",json.dumps(collections.Counter(r["kind"] for r in tx_sites),sort_keys=True))
# Literal provenance across all decoded candidate instructions.
literals=[]
for o in sorted(decoded):
    x=ins(o)
    for op in x.operands:
        if op.type!=ARM_OP_MEM or op.mem.base!=ARM_REG_PC: continue
        a=memaddr(x,op,{})
        if a is None or not base<=a<=base+len(image)-4: continue
        literals.append(dict(offset=o,pool=a-base,value=word(image,a-base)))
(out/"literal-references.json").write_text(json.dumps(literals,indent=2))
for r in literals:
    if 0x24ac<=r["offset"]<0x2cd8 or 0x30c0<=r["offset"]<0x3634:
        print("PROTOCOL_LITERAL",json.dumps(r,separators=(",",":")))
for a,b in [(0xdfc,0xf58),(0x05b8,0x05fc),(0x0500,0x0560),(0x0c40,0x0cf0),(0x4ee4,0x4fb0),(0x0f94,0x12ac)]:
    print("TX_REVIEW",hex(a),hex(b))
    for o in sorted(k for k in decoded if a<=k<b): print(f"{o:04x} {decoded[o]}")

# Hardware inventory: group resolved accesses by 1 KiB register block,
# preserving exact addresses and instruction sites. Not a chip identification.
blocks=collections.defaultdict(list)
for r in report["accesses"]:
    if r["region"] in ("peripherals","system"):
        blocks[r["address"]&~0x3ff].append(r)
hardware=[]
for a,rows in sorted(blocks.items()):
    item=dict(base=a,registers=sorted({r["address"] for r in rows}),entries=sorted({r["seed"] for r in rows}),accesses=rows)
    hardware.append(item)
    print("MMIO_BLOCK",hex(a),"REGISTERS",len(item["registers"]),"SITES",len(rows))
    for r in rows: print("MMIO",f'{r["seed"]:04x} {r["offset"]:04x} {r["kind"]} {r["address"]:08x}')
(out/"hardware-map.json").write_text(json.dumps(hardware,indent=2))
# Exact vector words, including reserved/zero entries.
vectors=[dict(index=i,irq=i-16,word=word(image,0x80+4*i)) for i in range(82)]
(out/"hardware-vectors.json").write_text(json.dumps(vectors,indent=2))
for r in vectors: print("VECTOR",json.dumps(r,separators=(",",":")))
for a,b in [(0x4824,0x4e80),(0x4fe4,0x51b0),(0x3634,0x3d64),(0x40a8,0x41a4),(0x439c,0x4680),(0x0cf0,0x0dfc),(0x0978,0x0ac8)]:
    print("HARDWARE_REVIEW",hex(a),hex(b))
    for o in sorted(k for k in decoded if a<=k<b): print(f"{o:04x} {decoded[o]}")

# Persistent storage audit. Only read original bytes; never access a device.
storage_literals=[]
for r in literals:
    if 0x0801e000<=r["value"]<0x08020000:
        storage_literals.append(r)
        print("STORAGE_LITERAL",json.dumps(r,separators=(",",":")))
storage_targets={0x36f8:"load_or_init",0x3744:"save_if_changed",0x37a4:"erase_range",0x37dc:"scan_records",0x3840:"read_words",0x3856:"write_words",0x39a0:"erase_page",0x3a58:"write_word",0x3d1c:"startup_service",0x0f58:"reset_service"}
storage_calls=[]
for o in sorted(decoded):
    x=ins(o)
    if not x.operands or x.operands[0].type!=ARM_OP_IMM or x.mnemonic.split(".")[0] not in ("b","bl"): continue
    t=off(x.operands[0].imm)
    if t in storage_targets:
        row=dict(offset=o,target=t,label=storage_targets[t],contexts=[c for c in report["calls"] if c["offset"]==o])
        storage_calls.append(row)
        print("STORAGE_CALL",json.dumps(row,separators=(",",":")))
assert word(image,0x37a0)==0x0801f000
assert word(image,0x3838)==0x0801efc0
assert word(image,0x3d5c)==word(image,0xf98)==0x0801f800
assert word(image,0x3730)==word(image,0x379c)==0x20001170
assert word(image,0xfa0)==0x05fa0004
(out/"storage-audit.json").write_text(json.dumps(dict(literals=storage_literals,calls=storage_calls),indent=2))
for a,b in [(0x0f58,0x0fa4),(0x36e0,0x3840),(0x3d1c,0x3d64),(0x4fe4,0x5038),(0x0978,0x0a30)]:
    print("STORAGE_REVIEW",hex(a),hex(b))
    for o in sorted(k for k in decoded if a<=k<b):
        print(f"{o:04x} {decoded[o]}")

# Consolidated residual audit: exact byte coverage, per-entry graph,
# unresolved memory operands, indirect transfers and full startup excerpts.
covered=set()
owners=collections.defaultdict(set)
functions=[]
for entry in sorted(seeds):
    local,links,stops=local_walk(entry)
    for o in local:
        owners[o].add(entry)
        covered.update(range(o,o+ins(o).size))
    functions.append(dict(entry=entry,instructions=len(local),links=sorted(links),stops=sorted(stops),unknown=[list(x) for x in sorted(unknown-resolved_sites) if x[0]==entry]))
gaps=[]
for o in range(0x1c8,0x5358):
    if not valid(o) or o in covered: continue
    if gaps and gaps[-1][1]==o: gaps[-1][1]=o+1
    else: gaps.append([o,o+1])
indirect=[]
for o in sorted(decoded):
    x=ins(o)
    name=x.mnemonic.split(".")[0]
    if name in ("bx","blx","tbb","tbh") and not (name=="bx" and x.op_str=="lr") and not (name=="blx" and x.operands[0].type==ARM_OP_IMM):
        indirect.append(dict(offset=o,instruction=decoded[o],reviewed_edges=edges[o],owners=sorted(owners[o])))
residual=[]
for seed,o,k in sorted(unknown-resolved_sites):
    x=ins(o)
    residual.append(dict(seed=seed,offset=o,kind=k,instruction=decoded[o],window=[f"{p:04x} {decoded[p]}" for p in sorted(decoded) if o-12<=p<=o+4]))
# Expose IT coverage separately; standalone disassembly loses IT state.
it_blocks=[]
for o in sorted(decoded):
    x=ins(o)
    if not x.mnemonic.startswith("it") or x.size!=2: continue
    mask=image[o]&15
    if not mask: continue
    count=4-((mask&-mask).bit_length()-1)
    p=o+2; slots=[]
    for _ in range(count):
        y=ins(p)
        if not y: break
        slots.append(p);p+=y.size
    it_blocks.append(dict(offset=o,slots=slots,instruction=decoded[o]))
metrics=dict(candidate_bytes=len(covered),uncovered_valid_bytes=sum(b-a for a,b in gaps),entry_count=len(functions),indirect_sites=len(indirect),unknown_only_sites=len(residual),it_blocks=len(it_blocks),shared_starts=sum(len(v)>1 for v in owners.values()))
print("FINAL_AUDIT",json.dumps(metrics))
for r in indirect: print("INDIRECT_RESIDUAL",json.dumps(r,separators=(",",":")))
for r in residual: print("MEMORY_RESIDUAL",json.dumps(r,separators=(",",":")))
for r in it_blocks: print("IT_BLOCK",json.dumps(r,separators=(",",":")))
for a,b in gaps: print("COVERAGE_GAP",hex(a),hex(b),image[a:b].hex()[:128])
(out/"residual-audit.json").write_text(json.dumps(dict(metrics=metrics,functions=functions,gaps=gaps,indirect=indirect,memory=residual,it_blocks=it_blocks),indent=2))
# Exact decoded-start listings grouped by remaining subsystem, with literal values.
for a,b in [(0x1c8,0x500),(0x560,0x978),(0xac8,0xc40),(0xcf0,0xdfc),(0x0f58,0x0fa4),(0x1ddc,0x245c),(0x2cd8,0x2e0c),(0x34a4,0x3634),(0x3d64,0x40a8),(0x41a4,0x439c),(0x4634,0x4824),(0x4fb0,0x4fe4),(0x52fc,0x5358)]:
    print("FINAL_REVIEW",hex(a),hex(b))
    for o in sorted(k for k in decoded if a<=k<b):
        ls=[f'{r["value"]:08x}' for r in literals if r["offset"]==o]
        print(f"{o:04x} {decoded[o]}"+(" ; literal="+",".join(ls) if ls else ""))
assert len(residual)==len(unknown-resolved_sites)
assert len(protocol)==27 and len(tx_sites)==39
assert all(a<b for a,b in gaps)

# Classify uncovered bytes against explicit PC-relative literal evidence.
# A reference is evidence of data use, not proof against overlapping code.
literal_bytes=set()
for r in literals:
    x=ins(r["offset"])
    if x.mnemonic.split(".")[0]=="ldr":
        literal_bytes.update(range(r["pool"],r["pool"]+4))
gap_bytes={p for a,b in gaps for p in range(a,b)}
literal_gap=gap_bytes&literal_bytes
remaining=gap_bytes-literal_gap
print("GAP_CLASSIFICATION",json.dumps(dict(total=len(gap_bytes),literal_referenced=len(literal_gap),other=len(remaining))))
# Exact RAM-backed indirect routes, separately from direct CFG edges.
routes=[]
for kind,site,start,count in [("CAN",0x548,0x574,15),("UART",0xce4,0x50c,12)]:
    entries=[dict(id=word(ram,start+8*i) if kind=="CAN" else ram[start+8*i],target=off(word(ram,start+8*i+4))) for i in range(count)]
    assert sorted((r["id"],r["target"]) for r in entries)==sorted((r["id"],r["target"]) for r in inv["dispatch"] if r["kind"]==kind.lower())
    routes.append(dict(site=site,kind=kind,entries=entries))
routes.append(dict(site=0x3db8,kind="ADC",targets=sorted({r["callback"] for t in tables for r in t["records"] if r["callback"] is not None})))
routes.append(dict(site=0x435e,kind="timer_initial",targets=[off(word(ram,0xf4))]))
assert routes[-2]["targets"]==[0x47b4]
assert routes[-1]["targets"]==[0x437c]
for r in routes: print("RAM_INDIRECT_ROUTE",json.dumps(r,separators=(",",":")))
(out/"residual-classification.json").write_text(json.dumps(dict(literal_gap_bytes=sorted(literal_gap),other_gap_bytes=sorted(remaining),ram_indirect_routes=routes),indent=2))

# Exhaustive remaining-byte inventory, without treating padding as executable.
remaining_runs=[]
for p in sorted(remaining):
    if remaining_runs and remaining_runs[-1][1]==p: remaining_runs[-1][1]=p+1
    else: remaining_runs.append([p,p+1])
rows=[]
for a,b in remaining_runs:
    raw=image[a:b]
    label="zero_fill" if not any(raw) else "self_loop_candidate" if len(raw)%2==0 and raw==b"\xfe\xe7"*(len(raw)//2) else "review"
    row=dict(start=a,end=b,bytes=raw.hex(),classification=label)
    rows.append(row)
    print("REMAINING_BYTES",json.dumps(row,separators=(",",":")))
assert sum(r["end"]-r["start"] for r in rows)==len(remaining)
(out/"remaining-bytes.json").write_text(json.dumps(rows,indent=2))
# Recover cold serial queue descriptor values and all initialization callers.
serial_targets={0x2cf8:"queue_init",0x0bd4:"uart_init",0x0ac8:"uart_service",0x0cf0:"receive_byte",0x0cb0:"dispatch",0x0b94:"mode2_transmit",0x0ae4:"mode1_transmit"}
serial_calls=[]
for o in sorted(decoded):
    x=ins(o)
    if x.mnemonic.split(".")[0] not in ("b","bl") or not x.operands or x.operands[0].type!=ARM_OP_IMM: continue
    t=off(x.operands[0].imm)
    if t in serial_targets:
        row=dict(offset=o,target=t,label=serial_targets[t],contexts=[c for c in report["calls"] if c["offset"]==o])
        serial_calls.append(row)
        print("SERIAL_CALL",json.dumps(row,separators=(",",":")))
(out/"serial-service-audit.json").write_text(json.dumps(serial_calls,indent=2))
for a,b in [(0x0ac8,0x0cf0),(0x0cf0,0x0dfc),(0x4c50,0x4c88),(0x52fc,0x5336),(0x236,0x248),(0x4e70,0x4e80)]:
    print("SERIAL_REVIEW",hex(a),hex(b))
    for x in md.disasm(image[a:b],base+a):
        print(f"{x.address-base:04x} {x.mnemonic} {x.op_str}")
