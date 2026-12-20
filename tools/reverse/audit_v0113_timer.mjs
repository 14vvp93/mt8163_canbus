// Read-only timer hook and memory candidate audit, exact archived V0113.
import assert from "node:assert/strict";
import {originalRaw} from "./audit_observer_site.mjs";
import {inventoryOriginal} from "./inventory_image.mjs";
import {decodeImage} from "./whole_image_codec.mjs";
const raw=originalRaw(),inv=inventoryOriginal(raw),image=decodeImage(raw);
const base=inv.flashBase;
const edge=(from,to,kind)=>inv.edges.some(e=>e.from===from&&e.to===to&&e.kind===kind);
assert.equal(inv.vectors.find(v=>v.index===46)?.target,0x48c8);
assert.ok(edge(0x48d0,0x4aec,"bl")); // pending flag check
assert.ok(edge(0x48d6,0x49a4,"b.cond")); // no pending event: skip clear
assert.ok(edge(0x48dc,0x49b8,"bl")); // pending event: stock clear call
assert.ok(inv.literals.some(l=>l.from===0x48ca&&l.value===0x40000800));
assert.ok(!inv.edges.some(e=>e.to>=0x48dc&&e.to<0x48e0));
assert.ok(!inv.literals.some(l=>l.at<0x48e0&&l.at+4>0x48dc));
assert.equal(inv.scatter[1].destination+inv.scatter[1].size,inv.stack);
const ramCandidates=inv.literals.filter(l=>l.value>=inv.stack&&l.value<0x20008000);
const flashCandidates=inv.literals.filter(l=>l.value>=base+image.length&&l.value<0x08020000);
console.log(JSON.stringify({
 sourceSha256:inv.sha256,timer:{vector:46,handler:base+0x48c8,
 pendingCheck:base+0x48d0,candidateClearCall:base+0x48dc,
 originalClear:base+0x49b8,returnAddress:base+0x48e0,
 handlerPrefix:Buffer.from(image.slice(0x48c8,0x48e0)).toString("hex"),
 nominalTickMs:1,displayOnly:true},
 memory:{stockRamEnd:inv.stack,stockAppEnd:base+image.length,
 upperRamLiteralReferences:ramCandidates,higherFlashLiteralReferences:flashCandidates,
 candidateRamLimitFromN32G432CBPack:0x20008000,
 candidateFlashLimit:0x08020000,approvedFlashRanges:[],approvedRamRanges:[]},
 limitations:["Single nominal TIM4 event may coalesce; not measured wall time",
 "Literal scan is not proof of free memory; computed references and restore/loader remain unqualified"],
 deploymentApproved:false
},null,2));
