// SHA-bound foreground hook and queue topology report; read-only.
import assert from "node:assert/strict";
import {originalRaw} from "./audit_observer_site.mjs";
import {inventoryOriginal} from "./inventory_image.mjs";
import {decodeImage} from "./whole_image_codec.mjs";
const raw=originalRaw(), inv=inventoryOriginal(raw), image=decodeImage(raw);
const base=inv.flashBase;
const at=o=>base+o;
const bytes=(a,b)=>Buffer.from(image.slice(a,b)).toString("hex");
const edge=(from,to,kind)=>inv.edges.some(e=>e.from===from&&e.to===to&&e.kind===kind);
const fg=[ [0x4f90,0x560],[0x4f96,0x5fc],[0x4f9a,0xdd0],[0x4fa0,0xac8] ];
for(const [from,to] of fg)assert.ok(edge(from,to,"bl"),"Foreground edge "+from.toString(16));
assert.ok(edge(0x4f32,0xac8,"bl"));
assert.ok(edge(0x4fa8,0x1858,"b.w")||edge(0x4fa8,0x1858,"b"));
const boot=inv.edges.filter(e=>e.from>=0x533c&&e.from<0x5358&&[0x3d20,0x4fe4,0x4ee4].includes(e.to));
for(const to of [0x3d20,0x4fe4,0x4ee4])assert.ok(boot.some(e=>e.to===to),"Startup edge "+to.toString(16));
const site=0x4fa0;
assert.ok(!inv.edges.some(e=>e.to>=site&&e.to<site+4));
assert.ok(!inv.literals.some(l=>l.at<site+4&&l.at+4>site));
const eq=0x2d6a, enqueue=0x2d04;
console.log(JSON.stringify({
 sourceSha256:inv.sha256,
 startup:{edges:boot.map(e=>({...e,from:at(e.from),to:at(e.to)})),bytes:bytes(0x533c,0x5358),requireSidecarBssBeforeActivation:true},
 foreground:{edges:fg.map(([from,to])=>({from:at(from),to:at(to)})),candidateCall:at(site),
 originalSelector:at(0xac8),returnAddress:at(site+4),originalCallBytes:bytes(site,site+4),
 otherSelectorCall:at(0x4f32),tail:at(0x1858),candidateOnly:true},
 queue:{descriptor:0x20000cfc,backing:0x20001008,capacity:256,
 enqueue:at(enqueue),enqueuePrefix:bytes(enqueue,enqueue+16),
 emptyTest:at(eq),emptyTestPrefix:bytes(eq,eq+16),
 evidence:"RAISE_UART_QUEUE_CAPACITY.md; descriptor fields and owner not requalified by this control-flow audit"},
 memory:{stockStack:inv.stack,stockAppEnd:at(image.length),scatter:inv.scatter,approvedFlashRanges:[],approvedRamRanges:[]},
 deploymentApproved:false
},null,2));
