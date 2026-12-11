import {block,report} from "./recover.mjs";
import {analyzeBranches,handlerCandidates} from "./branch_analysis.mjs";
import {vectorReport,uartCandidate} from "./vector_analysis.mjs";
import {scan,localReport} from "./peripheral_analysis.mjs";
export const FLASH_BASE=0x08002780;
const hex=bytes=>bytes.map(x=>x.toString(16).padStart(2,"0")).join("");
export function merge(raw){
 const rows=report(raw).map(r=>({offset:r.offset,prior:r.prior,hard:[],hints:[],warnings:[]}));
 const at=offset=>rows[offset/64];
 const constrain=(offset,source,masks)=>at(offset).hard.push({source,masks});
 const hint=(offset,source,masks)=>at(offset).hints.push({source,masks});
 for(const r of report(raw)){
   if(r.status==="conflict"||r.anchorMasks.length)constrain(r.offset,"literal-anchors",r.anchorMasks);
 }
 for(const r of analyzeBranches(raw))constrain(r.offset,"branch-targets",r.branchMasks);
 for(const r of vectorReport(raw)){
   constrain(r.offset,"vector-structure",r.structuralMasks);
   hint(r.offset,"vector-entry-shape",r.preferredByEntryShape);
   if(r.offset===0x1c0)constrain(r.offset,"reset-stack-reference",r.options.filter(x=>x.resetStackMatches===true).map(x=>x.mask));
 }
 const uart=uartCandidate(raw);
 constrain(0x4c80,"uart-register-and-entry",uart.targetMasks);
 constrain(0x4c40,"uart-entry-anchors",uart.sourceMasks);
 hint(0x4c40,"uart-instruction-shape",uart.preferredSourceMasks);
 for(const r of handlerCandidates(raw))hint(r.offset,"handler-entry-shape",r.masks);
 const peripherals=scan(raw);
 for(const r of peripherals){
   hint(r.offset,"peripheral-literal-shape",r.bestMasks);
   if(r.priorMatched===false)at(r.offset).warnings.push("Prior mask not matched by same-block LDR heuristic; not a contradiction.");
 }
 for(const r of localReport(raw,peripherals))constrain(r.offset,"peripheral-local-anchors",r.masks);
 for(const r of rows){
   let masks=Array.from({length:128},(_,i)=>i);
   for(const c of r.hard)masks=masks.filter(k=>c.masks.includes(k));
   r.candidates=masks;
   if(!masks.length){r.status="conflict";r.selected=null;continue;}
   if(r.prior!==null&&!masks.includes(r.prior))r.warnings.push("Prior mask conflicts with local constraints.");
   if(r.hard.length&&masks.length===1){r.status="unique-under-constraints";r.selected=masks[0];}
   else {r.status=r.hard.length?"ambiguous":r.prior!==null?"prior-candidate":r.hints.length?"heuristic-only":"unknown";r.selected=null;}
 }
 return rows;
}
export function image(raw,rows=merge(raw)){
 // Sparse analysis image, NOT valid firmware. No guessed or filler bytes.
 return {format:"raise-sparse-analysis-v1",flashBase:FLASH_BASE,inputSize:raw.length,
   segments:rows.filter(r=>r.status==="unique-under-constraints").map(r=>({
     offset:r.offset,address:FLASH_BASE+r.offset,mask:r.selected,hex:hex(block(raw,r.offset,r.selected))
   }))};
}
export function stats(rows){
 const counts={};for(const r of rows)counts[r.status]=(counts[r.status]||0)+1;
 return counts;
}
