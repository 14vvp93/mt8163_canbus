// SHA-pinned read-only stock output-path audit. No device access or firmware generation.
import {createHash} from "node:crypto";
import {readFileSync} from "node:fs";
import {pathToFileURL} from "node:url";
import {fromLog,recoverRam,word} from "./recover.mjs";
import {decodeImage} from "./whole_image_codec.mjs";
const SHA="263067f88b0d664c29e0dad2bf800a490ae7a124b64681f91180122512e99074";
const BASE=0x08002780;
const anchors=[
 [0x2520,"084a01211174007800f0f00106484029017802d341f0800101e021f08001017070470000b4030020ed000020"],
 [0x2708,"0749097f00290ad1807801060548017802d541f0040101e021f0040101707047b4030020eb000020"],
 [0x27e0,"074a0121d176c07881070648017802d541f0400101e021f04001017070470000b4030020ed000020"],
 [0x2808,"10b5134c01212177017801f0f00204f19a010b7803f00f031a440a7041798279890101eb92039208283301eb420104f11902a37328391170c07881070548017802d541f0040101e021f00401017010bd"],
 [0x2c58,"70b504461f48017841f0010101701e480078000634d420781c4dc007287802d040f0080001e020f00800287020788007287802d540f0020001e020f00200287020784ff400514007114805d501f037f8287840f0040004e0fef7e4fd287820f00400287020784006287802d540f0010001e020f0010028706078010600d4c10770bd000004040020ec000020eb00002000100140"],
 [0x4fb0,"094800780a4a4107084808d51178282902d2491c117070470121fef7a4be002111700121fcf752bceb000020000c01404c000020"],
 [0x101c,"0b4810b50078000602d502f09bfe09e003f030ff03f0beff042002f0ddfe0a2002f0dafebde81040012003f06db90000ec000020"],
 [0x4f10,"207840070fd5207820f004002070fcf77df8fff779ff7f28"],
 [0x50c0,"084c01212046fcf7d9fb651429460648fcf7d4fb29462046bde87040fef71bbeeb000020000c014000100140"],
 [0x187c,"81627047"],[0x3d16,"81617047"]
];
export function originalRaw(){
 return Uint8Array.from(fromLog(readFileSync(new URL("evidence/n12-original-dump.txt",import.meta.url),"utf8")));
}
function branch(a,i){
 const h=a[i]|a[i+1]<<8,j=a[i+2]|a[i+3]<<8;
 if((h&0xf800)!==0xf000||![0x9000,0xd000].includes(j&0xd000))return null;
 const s=h>>10&1,j1=j>>13&1,j2=j>>11&1;
 let delta=(s<<24)|((1^(j1^s))<<23)|((1^(j2^s))<<22)|((h&1023)<<12)|((j&2047)<<1);
 if(s)delta-=1<<25;
 return i+4+delta;
}
export function audit(raw){
 const sha=createHash("sha256").update(raw).digest("hex");
 if(sha!==SHA)throw Error("Unexpected original SHA");
 const a=decodeImage(raw),ram=recoverRam(Array.from(raw));
 for(const [o,expected] of anchors)
  if(Buffer.from(a.slice(o,o+expected.length/2)).toString("hex")!==expected)throw Error("Instruction anchor "+o.toString(16));
 const slots=new Map();
 for(let i=0x574;i<0x5ec;i+=8)slots.set(word(ram,i),(word(ram,i+4)&~1)-BASE);
 for(const [id,o] of [[0x285,0x2520],[0x39e,0x2708],[0x401,0x27e0],[0x433,0x2808],[0x79d,0x2c58]])
  if(slots.get(id)!==o)throw Error("Dispatch "+id.toString(16));
 for(const [o,t] of [[0x1030,0x4fb0],[0x4f1e,0x101c],[0x4fca,0x3d16],[0x4fd4,0x187c],[0x2ca4,0x3d16],[0x2cb0,0x187c],[0x50c6,0x187c],[0x50d0,0x187c],[0x50dc,0x3d16]])
  if(branch(a,o)!==t)throw Error("Branch "+o.toString(16));
 return {sha,anchors:anchors.length,dispatch: Object.fromEntries([...slots].map(([k,v])=>[k.toString(16),v])),
  statusSources:{eb2:["433 B3 bit1","39E B2 bit7 before 433 seen","79D B0 bit2 unless EC7"],ed7:"285 B0 high nibble >=4",ed6:"401 B3 bit1"},
  outputPaths:{pb0:{handler:0x4fb0,source:"EB bit2",counter:0x2000004c,threshold:40,firstHighCallFromZero:41,gate:"101C normal EC7=0 branch"},
   pc13:{handler:0x2c58,source:"79D B0 bit2 unless EC7",otherWriter:"12CA",startup:"low"},
   pb13:{startup:"high",physicalMeaning:null}},
  physicalPinoutVerified:false};
}
const replaceBit=(value,bit,on)=>on?value|(1<<bit):value&~(1<<bit);
// Narrow, instruction-derived state transitions only; no GPIO hardware or IRQ.
export function observe433(s,b3){return {...s,seen433:true,eb:replaceBit(s.eb,2,!!(b3&2))};}
export function observe39e(s,b2){return s.seen433?{...s}:{...s,eb:replaceBit(s.eb,2,!!(b2&128))};}
export function observe285(s,b0){return {...s,ed:replaceBit(s.ed,7,(b0&0xf0)>=0x40)};}
export function observe401(s,b3){return {...s,ed:replaceBit(s.ed,6,!!(b3&2))};}
export function observe79d(s,b0){
 if(s.ec&128)return {...s};
 let eb=s.eb;
 for(const [src,dst] of [[0,3],[1,1],[2,2],[6,0]])eb=replaceBit(eb,dst,!!(b0&(1<<src)));
 return {...s,eb,pc13:!!(b0&4)};
}
export function tickPb0(s){
 if(s.ec&128)return {...s}; // caller skips 4FB0
 if(!(s.eb&4))return {...s,counter:0,pb0:false};
 if(s.counter<40)return {...s,counter:s.counter+1};
 return {...s,pb0:true};
}
if(process.argv[1]&&import.meta.url===pathToFileURL(process.argv[1]).href)console.log(JSON.stringify(audit(originalRaw()),null,2));
