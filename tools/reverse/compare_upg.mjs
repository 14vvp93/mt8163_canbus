// Read-only comparison for the proposed first stock-preserving Mazda patch.
// It does not create, authenticate, accept or install any image.
import {readFileSync} from "node:fs";
import {pathToFileURL} from "node:url";
import {auditUpg} from "./audit_upg.mjs";
import {decodeImage} from "./whole_image_codec.mjs";
import {fromLog,LUT} from "./recover.mjs";

export const referenceRanges=Object.freeze([
 ["vectors_and_pre_reset_prefix",0x80,0x1dc],
 ["version_service",0x978,0xa30],
 ["iap_reset_marker",0xf58,0xfa4],
 ["identity_template",0x18a0,0x18e0],
 ["scatter_table_and_initialized_data",0x53c8,0x559c]
].map(r=>Object.freeze(r)));

export function compareDecoded(reference,candidate){
 const sameLength=reference.length===candidate.length;
 const ranges=referenceRanges.map(([name,start,end])=>({
  name,start,endExclusive:end,unchanged:candidate.length>=end&&reference.length>=end&&
   reference.subarray(start,end).every((x,i)=>x===candidate[start+i])
 }));
 let changed=0,first=null,last=null;
 for(let i=128;i<Math.min(reference.length,candidate.length);i++)
  if(reference[i]!==candidate[i]){changed++;first??=i;last=i;}
 changed+=Math.abs(reference.length-candidate.length);
 return {sameLength,changedPayloadBytes:changed,firstChangedOffset:first,lastChangedOffset:last,protectedRanges:ranges,
  preservesReferenceRegions:sameLength&&ranges.every(r=>r.unchanged)};
}

export function compareUpg(reference,candidate){
 const original=auditUpg(reference);
 if(!original.matchesArchivedMazdaReference||!original.structurallyConsistent)
  throw Error("Expected exact archived Mazda UPG reference");
 const audit=auditUpg(candidate);
 const before=decodeImage(reference),after=decodeImage(candidate);
 const diff=compareDecoded(before,after);
 const identity=Uint8Array.from(candidate.slice(64,128),
  x=>(LUT[audit.header.mask][(23-x)&255]-audit.header.key)&255);
 const sameHeaderIdentity=identity.length===64&&identity.every((x,i)=>x===before[0x18a0+i]);
 const checks={structural:audit.structurallyConsistent,sameLength:diff.sameLength,
  preservedRegions:diff.preservesReferenceRegions,sameHeaderIdentity,sameTag:audit.header.tag===original.header.tag,
  sameStackAndReset:audit.sp===original.sp&&audit.reset===original.reset};
 return {referenceSha256:original.sha256,candidateSha256:audit.sha256,checks,diff,
  isOriginal:audit.matchesArchivedMazdaReference,
  passesConservativeComparison:Object.values(checks).every(Boolean),
  deploymentApproved:false,
  limitations:["Protected offsets are a conservative reference-specific subset, not a complete semantic map",
   "Equal tag does not establish authentication or loader acceptance",
   "No proof of MCU, relocation safety, actual Flash layout, execution or restoration"]};
}
if(process.argv[1]&&import.meta.url===pathToFileURL(process.argv[1]).href){
 try{
  if(process.argv.length!==3)throw Error("Usage: node compare_upg.mjs candidate.upg");
  const raw=Uint8Array.from(fromLog(readFileSync(new URL("./evidence/n12-original-dump.txt",import.meta.url),"utf8")));
  const result=compareUpg(raw,readFileSync(process.argv[2]));
  console.log(JSON.stringify(result,null,2));
  if(!result.passesConservativeComparison)process.exitCode=1;
 }catch(e){console.error(e.message);process.exitCode=1;}
}
