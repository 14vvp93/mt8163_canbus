// Read-only branch analysis of exact pinned N12 IAP. Never executes MCU code,
// constructs wire frames, writes images, or accesses a target. Hardware effects
// are terminal labels; retry results and counters are synthetic observations.
import assert from "node:assert/strict";
import { createHash } from "node:crypto";
import { readFileSync } from "node:fs";
import { pathToFileURL } from "node:url";
import { hashes } from "./inspect_stock_iap.mjs";

const sign = (n, bits) => (n << (32 - bits)) >> (32 - bits);
const word = (b, p) => b.readUInt16LE(p);
const expectWord = (b, p, v) => assert.equal(word(b, p), v, "opcode at " + p.toString(16));

// Only the branch encodings used in the two inspected functions.
export function branch(b, pc) {
  const a = word(b, pc), z = word(b, pc + 2);
  if ((a & 0xf000) === 0xd000 && ((a >> 8) & 15) < 14)
    return {kind: "cond", cond: (a >> 8) & 15, target: pc + 4 + sign((a & 255) * 2, 9), size: 2};
  if ((a & 0xf800) === 0xe000)
    return {kind: "jump", target: pc + 4 + sign((a & 2047) * 2, 12), size: 2};
  if ((a & 0xf500) === 0xb100)
    return {kind: "zero", reg: a & 7, nonzero: !!(a & 0x800), target: pc + 4 + ((a & 0x200) >> 3) + ((a & 0xf8) >> 2), size: 2};
  if ((a & 0xf800) === 0xf000 && ((z & 0xd000) === 0x9000 || (z & 0xd000) === 0xd000)) {
    const s = (a >> 10) & 1, i1 = 1 ^ ((z >> 13) & 1) ^ s, i2 = 1 ^ ((z >> 11) & 1) ^ s;
    const off = (s << 24) | (i1 << 23) | (i2 << 22) | ((a & 1023) << 12) | ((z & 2047) << 1);
    return {kind: (z & 0xd000) === 0xd000 ? "call" : "jump", target: pc + 4 + sign(off, 25), size: 4};
  }
  throw Error("Unsupported branch at " + pc.toString(16));
}

// Independent transcription of the dispatcher's 25 active state/event pairs.
// Output is a classification, not an updater or event generator.
const rows = [
  {1:"state:1",2:"state:2",3:"state:1",4:"state:1"},
  {5:"handshake",11:"state:4"},
  {5:"handshake",6:"state:9",11:"state:3"},
  {8:"state:7",9:"request",13:"state:5",14:"state:7"},
  {8:"error:1,state:8",9:"request",13:"state:5",14:"state:8"},
  {},
  {8:"error:1,state:8",9:"request",15:"state:8",16:"state:10"},
  {7:"state:9"},
  {7:"state:1"},
  {10:"reset"},
  {10:"marker-zero,jump"}
];
export const classify = (state, event) => rows[state]?.[event] ?? "ignored";

export function inspectDispatcher(b, state, event) {
  // The entry loads the state byte and keeps the event in r0.
  expectWord(b,0x1e78,0x4a45); expectWord(b,0x1e7a,0xb510); expectWord(b,0x1e7c,0x7811);
  const regs = [event,state], effects = [];
  let pc = 0x1e7e, equal = false;
  for (let i = 0; i < 100; i++) {
    // Stop BEFORE any physical side effects.
    if (pc === 0x1ea8) return "marker-zero,jump";
    if (pc === 0x1f72) return "reset";
    assert(pc >= 0x1e7e && pc <= 0x1f70, "dispatcher escaped");
    const op = word(b, pc);
    if (op === 0xbd10) return effects.join(",") || "ignored";
    if (op === 0xe8bd) {expectWord(b,pc+2,0x4010); pc+=4; continue;}
    if ((op & 0xf800) === 0x2800) {equal = regs[(op>>8)&7] === (op&255); pc+=2; continue;}
    if ((op & 0xf800) === 0x2000) {regs[(op>>8)&7] = op&255; pc+=2; continue;}
    const br = branch(b,pc), next = pc+br.size;
    if (br.kind === "cond") {
      assert(br.cond === 0 || br.cond === 1);
      pc = (br.cond === 0 ? equal : !equal) ? br.target : next;
    } else if (br.kind === "zero") {
      pc = (!!regs[br.reg] === br.nonzero) ? br.target : next;
    } else if (br.kind === "call") {
      assert.equal(br.target,0x1b5c); effects.push("error:"+regs[0]); pc=next;
    } else if (br.target === 0x17a4) return [...effects,"state:"+regs[0]].join(",");
    else if (br.target === 0x198c) return "handshake";
    else if (br.target === 0x1920) return "request";
    else pc=br.target;
  }
  throw Error("Dispatcher step limit");
}

// 1CC4: retry failures do not exit the function. The received-data counters,
// not an aggregate readback result, select the return and success branch.
export function classifyRetry(results, lengthEqual, sumEqual) {
  let attempts=0, verified=false;
  do {verified=!!results[attempts++];} while (!verified && attempts<5);
  return {attempts,verified,result:!lengthEqual?1:sumEqual?2:0};
}
export function inspectRetry(b, results, lengthEqual, sumEqual) {
  expectWord(b,0x1cca,0x2400);
  assert.deepEqual(branch(b,0x1cd2),{kind:"call",target:0x171c,size:4});
  const success=branch(b,0x1cd6), repeat=branch(b,0x1cde), mismatch=branch(b,0x1ce6), badSum=branch(b,0x1cee);
  assert.deepEqual(success,{kind:"zero",reg:0,nonzero:true,target:0x1ce0,size:2});
  expectWord(b,0x1cd8,0x1c64); expectWord(b,0x1cda,0xb2e4);
  const cmp=word(b,0x1cdc); assert.equal(cmp&0xff00,0x2c00);
  assert.deepEqual(repeat,{kind:"cond",cond:3,target:0x1ccc,size:2});
  expectWord(b,0x1ce4,0x4288); expectWord(b,0x1cec,0x4288);
  assert.deepEqual(mismatch,{kind:"cond",cond:1,target:0x1d22,size:2});
  assert.deepEqual(badSum,{kind:"cond",cond:1,target:0x1d12,size:2});
  const returns = [0x1d22,0x1d0e,0x1d1e].map(p=>{const op=word(b,p);assert.equal(op&0xff00,0x2000);return op&255;});
  let attempts=0,verified=false,pc=0x1cd2;
  while(pc===0x1cd2) {
    verified=!!results[attempts++];
    pc=verified?success.target:attempts<(cmp&255)?repeat.target+6:0x1ce0;
  }
  assert.equal(pc,0x1ce0);
  return {attempts,verified,result:!lengthEqual?returns[0]:sumEqual?returns[1]:returns[2]};
}

// Startup first-word checks, not an executable-image validation.
export const stackLooksValid = w => ((w&0x2ffe0000)>>>0)===0x20000000;
export function classifyHandoff(marker, firstWord, headerAccepted) {
  const immediate=marker!==6 && marker!==0x61 && firstWord!==0xffffffff && stackLooksValid(firstWord);
  return {immediate,countdownInitially:8,countdownAfterHeader:headerAccepted?0:8,
    delayed:!immediate&&!headerAccepted&&firstWord!==0xffffffff&&stackLooksValid(firstWord)};
}

export function auditLoader(b) {
  assert.equal(b.length,10240);
  assert.equal(createHash("sha256").update(b).digest("hex"),hashes.loader);
  let stateEventCases=0,activeTransitions=0,retryCases=0,unverifiedAdvance=0,unverifiedComplete=0;
  for(let s=0;s<=10;s++) for(let e=0;e<256;e++) {
    const actual=inspectDispatcher(b,s,e);
    assert.equal(actual,classify(s,e),"state "+s+" event "+e); stateEventCases++;
    if(actual!=="ignored") activeTransitions++;
  }
  for(let mask=0;mask<32;mask++) for(const length of [false,true]) for(const sum of [false,true]) {
    const observations=Array.from({length:5},(_,i)=>!!(mask&(1<<i)));
    const actual=inspectRetry(b,observations,length,sum);
    assert.deepEqual(actual,classifyRetry(observations,length,sum)); retryCases++;
    if (!actual.verified && actual.result===1) unverifiedAdvance++;
    if (!actual.verified && actual.result===2) unverifiedComplete++;
  }
  // Literal and instruction anchors for countdown, cancellation and both handoff paths.
  expectWord(b,0x2284,0x2008); expectWord(b,0x2288,0x7108);
  assert.equal(b.readUInt32LE(0x22b0),0x20000005);
  expectWord(b,0x1e62,0x7006); assert.equal(b.readUInt32LE(0x1e74),0x20000009);
  assert.equal(b.readUInt32LE(0x06fc),0x20000009);
  assert.equal(branch(b,0x1900).target,0x06b0);
  assert.equal(branch(b,0x06e8).target,0x0d44);
  assert.equal(branch(b,0x2272).target,0x0d44);
  assert.equal(b.readUInt32LE(0x0d64),0x2ffe0000);
  // Final successful return 2 exits before destination bound comparison.
  expectWord(b,0x20ba,0x2801); assert.equal(branch(b,0x20bc).target,0x2074);
  assert.equal(branch(b,0x20d4).target,0x20e6);
  return {stateEventCases,activeTransitions,retryCases,unverifiedAdvance,unverifiedComplete,nominalEraseAddresses:(0x1f800-0x2800)/1024,
    delayedHandoffWithUpdateMarker:classifyHandoff(6,0x200026a8,false).delayed,deploymentApproved:false};
}

if (process.argv[1] && import.meta.url===pathToFileURL(process.argv[1]).href) {
  try {
    if(process.argv.length!==3) throw Error("Usage: node audit_iap_control.mjs pinned-loader.bin");
    console.log(JSON.stringify(auditLoader(readFileSync(process.argv[2])),null,2));
  } catch(e) { console.error(e.stack);process.exitCode=1; }
}
