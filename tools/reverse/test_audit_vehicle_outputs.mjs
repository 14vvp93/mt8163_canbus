import assert from "node:assert/strict";
import {audit,originalRaw,observe433,observe39e,observe285,observe401,observe79d,tickPb0} from "./audit_vehicle_outputs.mjs";
const raw=originalRaw(),r=audit(raw);
assert.equal(r.outputPaths.pb0.firstHighCallFromZero,41);
assert.equal(r.physicalPinoutVerified,false);
const corrupted=raw.slice();corrupted[0]^=1;assert.throws(()=>audit(corrupted));
let checks=0;
const seed={eb:0,ed:0,ec:0,counter:0,pb0:false,pc13:false,seen433:false};
for(let flags=0;flags<256;flags++)for(let b=0;b<256;b++){
 const s={...seed,eb:flags,ed:flags};
 assert.equal(observe433(s,b).eb,(flags&251)|((b&2)?4:0));
 assert.equal(observe39e(s,b).eb,(flags&251)|((b&128)?4:0));
 assert.equal(observe39e({...s,seen433:true},b).eb,flags);
 assert.equal(observe285(s,b).ed,(flags&127)|((b>=64)?128:0));
 assert.equal(observe401(s,b).ed,(flags&191)|((b&2)?64:0));
 const next=observe79d(s,b);
 assert.equal(next.eb,(flags&240)|((b&1)<<3)|(b&6)|((b&64)>>6));
 assert.equal(next.pc13,!!(b&4));
 assert.deepEqual(observe79d({...s,ec:128},b),{...s,ec:128});
 checks+=8;
}
let s=observe433(seed,2);
for(let i=0;i<40;i++){s=tickPb0(s);assert.equal(s.pb0,false);assert.equal(s.counter,i+1);}
s=tickPb0(s);assert.equal(s.pb0,true);
assert.deepEqual(tickPb0({...s,ec:128}),{...s,ec:128});
s=tickPb0(observe433(s,0));assert.equal(s.pb0,false);assert.equal(s.counter,0);
console.log("Stock output path audit: "+checks+" flag checks plus threshold, reset and SHA checks passed.");
