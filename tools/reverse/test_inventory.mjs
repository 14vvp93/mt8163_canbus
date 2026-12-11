import assert from "node:assert/strict";
import {inventory,inventoryOriginal} from "./inventory_image.mjs";
import {readFileSync} from "node:fs";
const ref=JSON.parse(readFileSync(new URL("../../docs/research/recovery/N12_IMAGE_INVENTORY.json",import.meta.url),"utf8"));
assert.equal(ref.sourceBytes,21916);
assert.equal(ref.ranges.reduce((n,r)=>n+r.bytes,0),21916);
for(let j=1;j<ref.ranges.length;j++)assert.equal(ref.ranges[j-1].end,ref.ranges[j].begin);
assert.equal(ref.dispatch.filter(x=>x.kind==="can").length,15);
assert.equal(ref.dispatch.filter(x=>x.kind==="uart").length,12);
assert.equal(ref.initial.climateA1,0);
assert.deepEqual(ref.initial.aux,[12,6,2]);
assert.equal(ref.summary.edges,ref.edges.length);
assert.equal(ref.summary.indirectSites,ref.indirect.length);
assert.throws(()=>inventoryOriginal(new Uint8Array(21916)),/SHA256/);
assert.throws(()=>inventory([],[]),/layout/);
// Synthetic sparse Thumb fixture: BX LR, BL +0 (to next instruction), conditional branch and literal LDR.
const image=new Uint8Array(21916),ram=new Uint8Array(1524),v=new DataView(image.buffer),rv=new DataView(ram.buffer),base=0x08002780;
const ptr=base+0x200+1;v.setUint32(0x80,0x200026a8,true);v.setUint32(0x84,ptr,true);
for(let j=0;j<12;j++)rv.setUint32(0x510+j*8,ptr,true);
for(let j=0;j<15;j++)rv.setUint32(0x578+j*8,ptr,true);
v.setUint32(0x53d4,ptr-1,true);v.setUint32(0x53e4,ptr-1,true);
v.setUint16(0x200,0x4801,true); // PC aligned 204 +4 = 208
v.setUint16(0x202,0xd001,true); // PC 206 +2 = 208 (intentional code/literal overlap)
v.setUint16(0x204,0x4770,true);v.setUint16(0x208,0x4770,true);
const synthetic=inventory(Array.from(image),Array.from(ram));
assert(synthetic.edges.some(e=>e.from===0x202&&e.to===0x208&&e.kind==="b.cond"));
assert(synthetic.literals.some(e=>e.from===0x200&&e.at===0x208));
assert.equal(synthetic.summary.seedCount,1);
assert(synthetic.ranges.some(x=>x.overlap>0));
console.log("Whole-image inventory: partitions, SHA gate, dispatch and synthetic control-flow checks passed");

assert.equal(ref.format,2);
assert.deepEqual(ref.reviewedEdges.map(x=>x.from),[0x1d2,0x1de,0x1e2,0x274,0xd10]);
assert(ref.edges.some(e=>e.from===0x1d2&&e.to===0x533c));
assert(ref.edges.some(e=>e.from===0x5352&&e.to===0x4ee4));
assert(ref.edges.some(e=>e.from===0xd10&&e.to===0xd9c));
assert.throws(()=>inventory(Array.from(image),Array.from(ram),true),/opcode mismatch/);
