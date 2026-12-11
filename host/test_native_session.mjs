import assert from "node:assert/strict";
import {crc16,encode,NativeParser} from "./native_uart.mjs";
import {NativeSession} from "./native_session.mjs";
assert.equal(crc16(Buffer.from("123456789")),0x29b1);
const parser=new NativeParser();
for(let len=0;len<=48;len++)for(let k=0;k<256;k++){
 const payload=Uint8Array.from({length:len},(_,i)=>(k+i)&255);
 const wire=encode(k,k*257,payload);
 let frame;
 for(const b of wire)frame=parser.push(b);
 assert.deepEqual(frame,{type:k,seq:k*257,payload});
}
for(let i=0;i<100;i++)parser.push(1);
assert.equal(parser.push(0),null);
assert.equal(parser.rejected,1);
const damaged=encode(1,0);damaged[damaged.length-2]^=1;
for(const b of damaged)assert.equal(parser.push(b),null);
const s=new NativeSession();
const hello=encode(2,65535,[3,0,0,0,100,0,0,0]);
const sample=[100,0,0,0,1,2,8,0,0,0,0,0x13,0x88,0,0];
s.feed(encode(16,0,sample),100);
assert.equal(s.read(0x201,100),null);
for(const b of hello)s.feed([b],100);
assert.equal(s.ready,true);
s.feed(encode(16,0,sample),101);
assert.equal(s.gaps,0);
assert.equal(s.read(0x201,101).data[4],0x13);
assert.equal(s.read(0x201,2102),null);
s.feed(encode(17,2,[100,0,0,0,1,0,0,0,2,0,0,0,3,0,0,0]),200);
assert.equal(s.gaps,1);
assert.equal(s.read(0x201,200),null);
assert.equal(s.diagnostics.coalesced,3);
assert.equal(s.expired(3201),true);
s.begin();
assert.equal(s.ready,false);
assert.equal(s.diagnostics,null);
console.log("Native UART: 12544 codec cases and session regressions passed");

import {decodeBk} from "./native_bk.mjs";
const bk=new NativeSession();
bk.feed(encode(2,0,[3,0,0,0,0,0,0,0]),0);
let seq=1;
function can(id,data){
 bk.feed(encode(16,seq++,[0,0,0,0,id&255,id>>8,data.length,...data]),100);
}
can(0x201,[0x0b,0xb8,0,0,0x27,0x10,42,0]);
can(0x420,[130,0,255,0,0,0,0,0]);
can(0x265,[0x60,0]);
can(0x433,[0x80,0,0,0x43,0,1,72,0]);
can(0x285,[32,0,0]);
can(0x400,[1,50,255,254,0,100,1,44]);
can(0x2a0,[0,0x22,5,0x28]);
assert.deepEqual(decodeBk(bk,100),{
 rpmRaw:3000,speedKmh:100,pedalRaw:42,coolantCandidateC:90,fuelCounter:255,
 left:true,right:true,handbrake:true,reverse:true,highBeamCandidate:true,ambientCandidateC:22,doorStatusRaw:128,ignition:true,
 trip:{unit:1,speedRaw:50,currentRaw:null,averageRaw:100,rangeRaw:300},
 climateCandidate:{flags:0,fanRaw:4,airflowCode:80,ambientSelected:false,setpointBcd:22}
});
can(0x2a0,[2,0x22,0,0x28]);
assert.equal(decodeBk(bk,100).climateCandidate.setpointBcd,null);
can(0x2a0,[0,0x2f,0,0x28]);
assert.equal(decodeBk(bk,100).climateCandidate.setpointBcd,null);
assert.deepEqual(decodeBk(bk,2101),{});
console.log("BK decoder regressions passed");

can(0x43e,[0,0,0,0,0x3e,0x80,0,0]);
assert.equal(decodeBk(bk,100).bodyStatus43eRaw,252);
can(0x43e,[0,0,0,0,0,0,0,0]);
assert.equal(decodeBk(bk,100).bodyStatus43eRaw,0);
can(0x43e,[0,0,0,0,0x3f,0x80]);
assert.equal(decodeBk(bk,100).bodyStatus43eRaw,0);
assert.equal(decodeBk(bk,2101).bodyStatus43eRaw,undefined);
console.log("43E native session regression passed");
