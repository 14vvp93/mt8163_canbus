import {readFileSync} from "node:fs";
import {fromLog,block} from "./recover.mjs";
import {decodeBranch,analyzeBranches,handlerCandidates} from "./branch_analysis.mjs";
const raw=fromLog(readFileSync(process.argv[2],"utf8"));
let checks=0;function check(x){if(!x)throw Error("check failed "+checks);checks++;}
const eq=(a,b)=>JSON.stringify(a)===JSON.stringify(b);
check(eq(decodeBranch([0,0xf0,0,0xf8],0,0x100),{kind:"BL",target:0x104}));
check(eq(decodeBranch([0xff,0xf7,0xfe,0xff],0,0x100),{kind:"BL",target:0x100}));
check(eq(decodeBranch([0,0xf0,0,0xb8],0,0x100),{kind:"B.W",target:0x104}));
check(decodeBranch([0,0xf0,0,0x80],0)===null);
check(decodeBranch([0,0xf0,0,0xe8],0)===null);
check(decodeBranch([0,0xf0,0],0)===null);
check(decodeBranch([0,0,0xf0,0,0xf8],1)===null);
const branches=analyzeBranches(raw),handlers=handlerCandidates(raw);
for(const row of branches){check(row.combined.length>0);check(row.combined.includes(row.prior));for(const mask of row.combined)for(const [at,target] of row.edges)check(decodeBranch(block(raw,row.offset,mask),at-row.offset,row.offset)?.target===target);}
check(branches.length===12);check(branches.filter(x=>x.combined.length===1).length===7);check(handlers.length===4);
check(eq(handlers.map(h=>h.masks.length),[4,48,8,2]));
console.log(checks+" assertions passed");
