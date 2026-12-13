import assert from "node:assert/strict";
import {readFileSync} from "node:fs";
import {fromLog,word,recoverRam} from "./recover.mjs";
import {decodeImage} from "./whole_image_codec.mjs";
import {inventoryOriginal} from "./inventory_image.mjs";
const raw=fromLog(readFileSync(new URL("./evidence/n12-original-dump.txt",import.meta.url),"utf8"));
const inv=inventoryOriginal(raw),image=decodeImage(raw),ram=recoverRam(raw);
const h=o=>image[o]|image[o+1]<<8;
const check=(o,words)=>words.forEach((v,i)=>assert.equal(h(o+2*i),v,`opcode ${(o+2*i).toString(16)}`));
assert(inv.dispatch.some(x=>x.kind==="uart"&&x.id===6&&x.target===0x2e60));
assert(inv.dispatch.some(x=>x.kind==="can"&&x.id===0x401&&x.target===0x27e0));
assert.equal(word(image,0x2f68),0x200004a0);
assert.equal(word(image,0x2800),0x200003b4);
assert.equal(ram[0x3c1],0);assert.equal(ram[0x3ce],0);assert.equal(ram[0x3cf],0);
check(0x2f24,[0x4b10,0x7840,0xf1a3,0x03ec,0x0602,0x7ed8,0xf04f,0x0400,0xd510,0x7e9a,0xb942,0x7b5a,0x2a04,0xd202,0x1c52,0x735a,0xe000,0x735c,0x2201,0x769a,0x2800,0xd00a,0x7bc8,0xf040,0x0008,0xe005,0x769c,0x2800,0xd003,0x7bc8,0xf020,0x0008,0x73c8,0xbd10]);
check(0x194c,[0x7b69]);check(0x27e0,[0x4a07,0x2101,0x76d1]);
check(0x2e5c,[0x04b4,0x2000]);
check(0x3530,[0x7840,0x283f,0xd809,0x7350]);
const hits=[];
for(let o=0x1c8;o<0x53c8;o+=2)if((h(o)&0xf800)===0x7000&&((h(o)>>6)&31)===13)hits.push(o);
assert.deepEqual(hits,[0x141e,0x1422,0x147c,0x14ec,0x150a,0x152e,0x1568,0x15bc,0x16a0,0x221e,0x2e16,0x2e28,0x2f42,0x2f46,0x2f78,0x2f86,0x3536]);
console.log("Stock INFO: original dispatch, latch/counter opcodes and 17 narrow store candidates pinned");

// Additional operand provenance: 221E writes RX record offset13, not INFO state.
check(0x21d4,[0xb510,0xeb00,0x1301]);
check(0x2218,[0xf8d3,0x41b8,0x0c24,0x7354]);
// 1570 renderer and 16A0 store use r6 = segment buffer 20001156.
check(0x1570,[0xe92d,0x47f0,0x4e4e]);
assert.equal(word(image,0x16b0),0x20001156);
check(0x16a0,[0x7375]);
// 2F6C text handler initializes two adjacent records.
check(0x2f6c,[0xb5f0,0x4c1f,0x2320,0xf104,0x0514]);
assert.equal(word(image,0x2fec),0x200004b4);
