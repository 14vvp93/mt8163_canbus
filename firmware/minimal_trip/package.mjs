import {readFileSync,writeFileSync} from "node:fs";
import {LUT,fromLog} from "../../tools/reverse/recover.mjs";
import {encodeImage,decodeImage} from "../../tools/reverse/whole_image_codec.mjs";
import {verifyHeader} from "../../tools/reverse/verify_header.mjs";
import {decodeIapBlock,inspectDecodedHeader} from "../../tools/reverse/inspect_stock_iap.mjs";
import assert from "node:assert/strict";
const pop=b=>b.toString(2).replace(/0/g,"").length;
const raw=Uint8Array.from(fromLog(readFileSync("tools/reverse/evidence/n12-original-dump.txt","utf8")));
const old=verifyHeader(raw);
assert(old.validLength && old.validChecksum && old.exactHeader);
const identity=Array.from(raw.slice(64,128),b=>(LUT[old.mask][(23-b)&255]-old.key)&255);
function pack(body){
 assert(body.length>=512 && body.length<=118*1024);
 const fields=Buffer.alloc(10);
 fields.writeUInt32BE(body.length,0);
 fields.writeUInt32BE(body.reduce((s,b)=>(s+b)>>>0,0),4);
 fields[8]=0;
 fields[9]=([...fields.slice(0,9),...identity].reduce((s,b)=>s+((b+old.key)&255),0)-old.key)&255;
 for(let mask=0;mask<128;mask++){
  const inv=[]; LUT[mask].forEach((b,i)=>inv[b]=i);
  const h=new Uint8Array(128).fill(23);
  const enc=b=>(23-inv[(b+old.key)&255])&255;
  h.set(Array.from(fields,enc),32);
  h.set(identity.map(enc),64);
  if((h.reduce((s,b)=>s+pop((23-b)&255),0)&127)!==mask)continue;
  const result=Buffer.concat([h,encodeImage(body)]);
  const v=verifyHeader(result);
  assert(v.validLength && v.validChecksum && v.exactHeader);
  assert.deepEqual(Buffer.from(decodeImage(result).slice(128)),Buffer.from(body));
  const actual=inspectDecodedHeader(decodeIapBlock(h),Uint8Array.from(identity));
  assert(actual.checksumMatches && actual.identityMatches);
  assert.equal(actual.payloadLength,body.length);
  assert.equal(actual.payloadSum,fields.readUInt32BE(4));
  for(let i=128;i<result.length;i+=64) assert.deepEqual(Buffer.from(decodeIapBlock(result.subarray(i,i+64))),Buffer.from(body.slice(i-128,i-64)));
  return result;
 }
 throw Error("No self-consistent header");
}
const original=decodeImage(raw).slice(128);
assert.deepEqual(pack(original),Buffer.from(raw));
console.log("Original UPG reproduced byte for byte");
if(process.argv[2]){
 const body=readFileSync(process.argv[2]);
 const sp=body.readUInt32LE(0),pc=body.readUInt32LE(4);
 assert(sp>0x20000000 && sp<=0x20008000 && !(sp&7));
 assert((pc&1) && pc>=0x08002801 && pc<0x08002800+body.length);
 const candidate=pack(body);
 // Engineering artifact only, deliberately not named .upg.
 writeFileSync(process.argv[3],candidate);
 console.log("Candidate verified:",candidate.length,"bytes");
}
