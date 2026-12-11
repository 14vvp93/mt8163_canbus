// Hypothesis screening only: 20 locally constrained masks, not original keys.
export function screen(points,raw){
 let affine={best:0,exact:0},lcg={best:0,exact:0};
 for(let a=0;a<128;a++)for(let b=0;b<128;b++){
  const hits=points.filter(([i,v])=>((a*i+b)&127)===v).length;
  if(hits>affine.best)affine={...affine,best:hits,a,b};
  if(hits===points.length)affine.exact++;
  let x=points[0][1],p=points[0][0],n=1;
  for(const [i,v] of points.slice(1)){
   while(p<i){x=(a*x+b)&127;p++;}
   if(x===v)n++;
  }
  if(n>lcg.best)lcg={...lcg,best:n,a,b};
  if(n===points.length)lcg.exact++;
 }
 const periods=[];
 for(let p=1;p<=171;p++){
  const map=new Map();let collisions=0,conflicts=0;
  for(const [i,v] of points){
   const k=i%p;
   if(map.has(k)){collisions++;if(map.get(k)!==v)conflicts++;}
   else map.set(k,v);
  }
  if(!conflicts&&collisions)periods.push({period:p,collisions});
 }
 const prng=[];
 const configs=[["MSVC",214013,2531011,16,0xffffffff],["ANSI",1103515245,12345,16,0x7fffffff],["Numerical Recipes",1664525,1013904223,24,0xffffffff],["Borland",22695477,1,16,0xffffffff]];
 for(const [name,a,b,shift,mask] of configs)for(const phase of [0,1]){
  let best=0,seed=0,exact=0;
  for(let k=0;k<65536;k++){
   let x=k,hit=0,j=0;
   for(let i=0;i<=points[points.length-1][0]+phase;i++){
    if(i===points[j]?.[0]+phase){
     if(((x>>>shift)&127)===points[j][1])hit++;
     j++;
     if(hit+points.length-j<best)break;
    }
    x=(Math.imul(x,a)+b)&mask;
   }
   if(hit>best){best=hit;seed=k;}
   if(hit===points.length)exact++;
  }
  prng.push({name,phase,best,seed,exact});
 }
 // Try simple recurring header-byte schedules, direct and transformed,
 // with every start offset and every period that fits within 128 bytes.
 let header={best:0,exact:0};
 for(let start=0;start<128;start++)for(let period=1;period<=128-start;period++)
 for(const transform of ["raw","subtract","xor"]){
  const values=points.map(([i,v])=>[raw[start+i%period],v]);
  for(let c=0;c<(transform==="raw"?1:128);c++){
   let hits=0;
   for(const [x,v] of values){
    const y=transform==="raw"?x:transform==="subtract"?23-x+c:x^c;
    if((y&127)===v)hits++;
   }
   if(hits>header.best)header={...header,best:hits,start,period,transform,c};
   if(hits===points.length)header.exact++;
  }
 }
 return {points:points.length,affine,lcg,periods,prng,header};
}
