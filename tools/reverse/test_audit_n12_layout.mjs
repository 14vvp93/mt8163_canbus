import assert from "node:assert/strict";
import {readFileSync} from "node:fs";
import {originalRaw} from "./audit_observer_site.mjs";
import {auditLayout,compareLayouts,readVwLog} from "./audit_n12_layout.mjs";
const mazda=originalRaw(),m=auditLayout(mazda);
assert.equal(m.payloadBytes,21788);
assert.equal(m.appEnd,0x08007d1c);
assert.equal(m.initialSP,0x200026a8);
assert.deepEqual(m.scatter.map(s=>s.size),[1524,8372]);
assert.deepEqual(m.markerWords,[0x0801f800,0xe000ed08,0x05fa0004]);
assert.equal(m.deploymentApproved,false);
const bad=mazda.slice();bad[200]^=1;
assert.throws(()=>auditLayout(bad));
const foreign=Buffer.alloc(95996),lines=[];
for(let i=0;i<foreign.length;i+=384){
 const chunk=foreign.subarray(i,i+384);
 lines.push("SAMPLE VW-RZ-08-0040.212.04-HSE-N12-Speak.upg "+i.toString(16).padStart(8,"0")+" "+chunk.toString("base64"));
}
assert.deepEqual(readVwLog(lines.join("\n")),foreign);
assert.throws(()=>readVwLog(lines.slice(1).join("\n")),/sequence/);
assert.throws(()=>readVwLog(lines.slice(0,-1).join("\n")),/Incomplete/);
const extra=[...lines];extra.splice(10,0,extra[10]);
assert.throws(()=>readVwLog(extra.join("\n")),/sequence/);
assert.throws(()=>auditLayout(foreign));
if(process.env.N12_VW_LOG){
 const v=compareLayouts(mazda,readVwLog(readFileSync(process.env.N12_VW_LOG,"utf8")));
 assert.equal(v.extraPayloadBytes,74080);
 assert.equal(v.extraInitialStackOffset,2608);
 assert.equal(v.vw.appEnd,0x08019e7c);
 assert.equal(v.vw.initialSP,0x200030d8);
 assert.deepEqual(v.vw.scatter.map(s=>s.size),[3720,8784]);
 assert(v.sharedResetEntry&&v.sharedResetTail&&!v.sameLoaderVerified&&!v.extensionApproved);
 console.log("Full archived VW cross-check passed");
}
console.log("N12 layout: original Mazda, malformed log sequences, exact-original gate");
