import {readFileSync} from "node:fs";
import {createHash} from "node:crypto";
import {pathToFileURL} from "node:url";
import {inspectIapVersion} from "./iap_version.mjs";
import {decodeImage} from "./whole_image_codec.mjs";
const hash=b=>createHash("sha256").update(b).digest("hex");
const ORIGINAL="263067f88b0d664c29e0dad2bf800a490ae7a124b64681f91180122512e99074";
const SIZE=0x20000, APP=0x2800, END=0x7d1c, JOURNAL=0x1f000;
const regions=[["pre_application",0,APP],["application",APP,END],["unobserved_gap",END,JOURNAL],["journal",JOURNAL,SIZE]];
const blank=b=>b.every(x=>x===0)||b.every(x=>x===255);
export function inspectJournal(bytes){
 if(bytes.length!==0x1000)throw Error("Expected 4096 journal bytes");
 const slots=[];
 for(let i=0;i<64;i++){
  const p=Buffer.from(bytes.subarray(i*64,i*64+64));
  let sum=0;for(let j=0;j<48;j++)sum+=p[j];
  const valid=p.readUInt32LE(0)===0x5a5a5a5a&&p.readUInt32LE(44)===0xa5a5a5a5&&p.readUInt32LE(48)===sum;
  slots.push({slot:i,valid,index:p[4],blank:blank(p)});
 }
 return {validCount:slots.filter(s=>s.valid).length,highestValid:slots.filter(s=>s.valid).at(-1)?.slot??null,slots};
}
// Classify observed bytes, never infer allocation from erased-looking data.
function inspectGap(a,b){
 const pageSize=0x800,first=Math.ceil(END/pageSize)*pageSize;
 const state=p=>p.every(x=>x===255)?"all_ff":p.every(x=>x===0)?"all_zero":"mixed";
 const row=(start,end)=>{
  const x=a.subarray(start,end),y=b.subarray(start,end),identical=x.equals(y);
  return {start:0x08000000+start,endExclusive:0x08000000+end,
   read1:state(x),read2:state(y),identical};
 };
 const pages=[];
 for(let i=first;i<JOURNAL;i+=pageSize)pages.push(row(i,i+pageSize));
 return {assumedPageBytes:pageSize,partialTail:row(END,first),pages,
  matchingAllFFPages:pages.filter(p=>p.identical&&p.read1==="all_ff").length,
  matchingAllZeroPages:pages.filter(p=>p.identical&&p.read1==="all_zero").length,
  mismatchedPages:pages.filter(p=>!p.identical).length,
  allocationApproved:false};
}
// Reference payload is supplied by the SHA-gated CLI, never generated here.
export function inspectBackup(a,b,reference){
 if(a.length!==SIZE||b.length!==SIZE)throw Error("Expected two exact 128 KiB reads");
 if(reference.length!==END-APP)throw Error("Unexpected reference application length");
 a=Buffer.from(a);b=Buffer.from(b);reference=Buffer.from(reference);
 const identical=a.equals(b),applicationMatch=a.subarray(APP,END).equals(reference);
 const report=regions.map(([name,start,end])=>({name,start:"0x"+(0x08000000+start).toString(16),endExclusive:"0x"+(0x08000000+end).toString(16),bytes:end-start,sha256:hash(a.subarray(start,end)),identical:a.subarray(start,end).equals(b.subarray(start,end)),blank:blank(a.subarray(start,end))}));
 const pre=report[0];
 return {identical,applicationMatch,sha256:[hash(a),hash(b)],regions:report,flashGap:inspectGap(a,b),journal:inspectJournal(a.subarray(JOURNAL)),iapVersion:inspectIapVersion(a),candidate:identical&&applicationMatch&&!pre.blank,restorationVerified:false,limitations:["Read independence and physical address mapping require external provenance","Nonblank pre-application bytes do not establish bootloader validity","Journal checksum is structural only","No restoration or write authorization"]};
}
export function verifyBackup(a,b,upg){
 if(hash(upg)!==ORIGINAL)throw Error("Original UPG SHA256 mismatch");
 return inspectBackup(a,b,decodeImage(upg).slice(0x80));
}
if(process.argv[1]&&import.meta.url===pathToFileURL(process.argv[1]).href){
 if(process.argv.length!==5)throw Error("Usage: node verify_backup.mjs read1.bin read2.bin original.upg");
 const [a,b,upg]=process.argv.slice(2).map(p=>readFileSync(p));
 const result=verifyBackup(a,b,upg);
 console.log(JSON.stringify(result,null,2));
 if(!result.candidate)process.exitCode=1;
}

