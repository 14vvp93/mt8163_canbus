import assert from "node:assert/strict";
import {originalRaw,auditSite,dispatchBoundary} from "./audit_observer_site.mjs";
const raw=originalRaw(), report=auditSite(raw);
assert.equal(report.placement.largestUniformRun,17);
assert.equal(report.placement.qualifyingUniformRuns,0);
assert.equal(report.placement.appEnd,0x08007d1c);
assert.equal(report.placement.initialSP,0x200026a8);
assert.equal(report.placement.scatterEnd,report.placement.initialSP);
assert.deepEqual(report.placement.approvedFlashRanges,[]);
assert.deepEqual(report.placement.approvedRamRanges,[]);
assert.equal(report.deploymentApproved,false);
assert.equal(report.observer.callAddress,0x08002d26);
assert.equal(report.observer.returnAddress,0x08002d2a);
const known=new Map([
 [0x086,0x08004c2d],[0x285,0x08004ca1],[0x2a0,0x08004ccd],
 [0x39e,0x08004e89],[0x3f3,0x08004eb1],[0x400,0x08004eed],
 [0x401,0x08004f61],[0x433,0x08004f89],[0x43e,0x08004fe1],
 [0x445,0x08005071],[0x470,0x08005175],[0x482,0x080051a1],
 [0x48b,0x08005229],[0x79d,0x080053d9],[0x7ff,0x08003ff7]]);
assert.deepEqual(report.dispatcher.entries,[...known].map(([id,callback])=>({id,callback})));
const rec=new Uint8Array(20),v=new DataView(rec.buffer);
let cases=0;
for(let id=0;id<2048;id++)for(const ide of [0,4])for(const rtr of [0,2])for(let dlc=0;dlc<16;dlc++){
 // Distinct ID fields demonstrate actual selector, not accidentally the same word.
 v.setUint32(0,ide?0x12345678:id,true);
 v.setUint32(4,ide?id:0x12345678,true);
 rec[8]=ide;rec[9]=rtr;rec[10]=dlc;rec.fill(0x6c,11,19);rec[19]=0xeb;
 const before=rec.slice(),got=dispatchBoundary(report,rec),cb=known.get(id);
 assert.deepEqual(got,cb?{callback:cb,dataOffset:11,dlc}:null);
 assert.deepEqual(rec,before);cases++;
}
// No truncation of high bits in extended ID.
v.setUint32(4,0x10000433,true);rec[8]=4;
assert.equal(dispatchBoundary(report,rec),null);
assert.throws(()=>dispatchBoundary(report,rec.slice(0,19)));
const corrupt=raw.slice();corrupt[0x5a6]^=1;
assert.throws(()=>auditSite(corrupt),/SHA256/);
console.log("Observer boundary:",cases,"dispatcher cases; no qualified code or state placement");
