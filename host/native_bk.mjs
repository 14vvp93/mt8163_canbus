// Mirrors the offline C BK mapping; no claim of target-car calibration.
const be16=(d,i)=>(d[i]<<8)|d[i+1];
export function decodeBk(session,now){
 const read=id=>session.read(id,now)?.data;
 const out={};
 let d=read(0x201);
 if(d)Object.assign(out,{rpmRaw:be16(d,0),speedKmh:be16(d,4)/100,pedalRaw:d[6]});
 d=read(0x420);
 if(d)Object.assign(out,{coolantCandidateC:d[0]-40,fuelCounter:d[2]});
 d=read(0x265);
 if(d)Object.assign(out,{left:!!(d[0]&32),right:!!(d[0]&64)});
 d=read(0x433);
 if(d)Object.assign(out,{handbrake:!!(d[3]&1),reverse:!!(d[3]&2),highBeamCandidate:!!(d[3]&64),ambientCandidateC:(((d[5]&3)*64+(d[6]>>2)+40)&255)-100,doorStatusRaw:d[0]});
 d=read(0x43e);
 if(d)out.bodyStatus43eRaw=((d[4]&16)<<3)|((d[4]&32)<<1)|((d[4]&4)<<3)|((d[4]&8)<<1)|(((d[4]&1)||(d[5]&128))?8:0)|((d[4]&2)<<1);
 d=read(0x285);
 if(d)out.ignition=!!(d[0]&32);
 d=read(0x400);
 if(d)out.trip={unit:d[0]&1,speedRaw:d[1],currentRaw:be16(d,2)===0xfffe?null:be16(d,2)&0x3fff,averageRaw:be16(d,4)===0xfffe?null:be16(d,4)&0x3fff,rangeRaw:be16(d,6)===0xfffe?null:be16(d,6)&0x7ff};
 d=read(0x2a0);
 if(d){
  const n=(d[3]>>3)&15,ambient=!!(d[0]&2);
  out.climateCandidate={flags:d[0],fanRaw:n? n-1:0,airflowCode:((d[2]&5)<<4)|((d[3]>>4)&8),ambientSelected:ambient,setpointBcd:n&&!ambient&&(d[1]>>4)<=9&&(d[1]&15)<=9?10*(d[1]>>4)+(d[1]&15):null};
 }
 return out;
}
