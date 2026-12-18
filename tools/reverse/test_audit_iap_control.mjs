import assert from "node:assert/strict";
import {branch,classify,classifyRetry,classifyHandoff,stackLooksValid,auditLoader} from "./audit_iap_control.mjs";

const instruction = (...words) => {
  const b=Buffer.alloc(words.length*2+2);
  words.forEach((v,i)=>b.writeUInt16LE(v,i*2));
  return b;
};
assert.deepEqual(branch(instruction(0xd001),0),{kind:"cond",cond:0,target:6,size:2});
assert.deepEqual(branch(instruction(0xd1fe),0),{kind:"cond",cond:1,target:0,size:2});
assert.deepEqual(branch(instruction(0xe7fe),0),{kind:"jump",target:0,size:2});
assert.deepEqual(branch(instruction(0xb108),0),{kind:"zero",reg:0,nonzero:false,target:6,size:2});
assert.deepEqual(branch(instruction(0xb908),0),{kind:"zero",reg:0,nonzero:true,target:6,size:2});
assert.deepEqual(branch(instruction(0xf000,0xf800),0),{kind:"call",target:4,size:4});
assert.deepEqual(branch(instruction(0xf7ff,0xbffe),0),{kind:"jump",target:0,size:4});
assert.throws(()=>branch(instruction(0x0000),0),/Unsupported branch/);
assert.throws(()=>auditLoader(Buffer.alloc(10240)));

let cases=0,active=0;
for(let s=0;s<=10;s++) for(let e=0;e<256;e++) {
  const effect=classify(s,e);
  if(effect!=="ignored") active++;
  assert.equal(classify(s,12),"ignored");
  cases++;
}
assert.equal(cases,2816); assert.equal(active,25);
assert.equal(classify(0,2),"state:2");
assert.equal(classify(1,11),"state:4");
assert.equal(classify(2,11),"state:3");
assert.equal(classify(3,13),"state:5");
assert.equal(classify(4,8),"error:1,state:8");
assert.equal(classify(5,13),"ignored");
assert.equal(classify(6,16),"state:10");
assert.equal(classify(6,15),"state:8");
assert.equal(classify(7,7),"state:9");
assert.equal(classify(8,7),"state:1");
assert.equal(classify(9,10),"reset");
assert.equal(classify(10,10),"marker-zero,jump");

let retryCases=0,advance=0,complete=0;
for(let mask=0;mask<32;mask++) for(const len of [false,true]) for(const sum of [false,true]) {
  const results=Array.from({length:5},(_,i)=>!!(mask&(1<<i)));
  const result=classifyRetry(results,len,sum);
  assert.equal(result.attempts,mask?results.indexOf(true)+1:5);
  assert.equal(result.verified,mask!==0);
  assert.equal(result.result,len?Number(sum)*2:1);
  if(!result.verified && result.result===1) advance++;
  if(!result.verified && result.result===2) complete++;
  retryCases++;
}
assert.equal(retryCases,128); assert.equal(advance,2); assert.equal(complete,1);
for(const marker of [6,0x61,0,0xffffffff]) {
  const gated=marker===6||marker===0x61;
  assert.deepEqual(classifyHandoff(marker,0x200026a8,false),{
    immediate:!gated,countdownInitially:8,countdownAfterHeader:8,delayed:gated
  });
  assert.equal(classifyHandoff(marker,0x200026a8,true).delayed,false);
  assert.equal(classifyHandoff(marker,0xffffffff,false).delayed,false);
  assert.equal(classifyHandoff(marker,0x08000000,false).immediate,false);
}
assert.equal(stackLooksValid(0x200026a8),true);
assert.equal(stackLooksValid(0xffffffff),false);
console.log("IAP control: 2816 state/event cases, 128 retry cases; no target I/O");
