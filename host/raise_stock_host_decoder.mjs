// Host-only decoder of validated Raise UART frames. No device I/O.
const bit=(v,n)=>Boolean(v&(1<<n));
const be=(a,b)=>a*256+b;
const signed=b=>b<128?b:b-256;
const keys={17:"mode",20:"volumeUp",21:"volumeDown",22:"mute",8:"voice"};
function doors(v,old) {
  return {type:"doors",frontLeft:bit(v,7),frontRight:bit(v,6),rearLeft:bit(v,5),
    rearRight:bit(v,4),rear:old?bit(v,3):null,front:old?bit(v,2):null};
}
function mixedClimate(d) {
  const [t,f,s,q]=d;
  if(f===0x29||f===0x31)return {type:"unresolvedFixed",data:d.slice()};
  if(bit(s,7))return {type:"ambient",celsius:signed(t)-100+signed(q)/10,
    raw:d.slice(),provisional:true};
  const setpoint=t===0?{status:"LO"}:t===255?{status:"HI"}:
    t===254?{status:"unknown"}:(q&15)<=9?{status:"value",value:t+(q&15)/10,unit:"C"}:
    {status:"unknown"};
  return {type:"climate",left:setpoint,right:{...setpoint},recirculation:bit(f,7),
    frontDefog:bit(f,6),rearDefog:bit(f,5),airflow:[0,2,1,3][(f>>3)&3],
    auto:bit(f,2),econ:bit(f,1),ac:bit(f,0),fan:s&15};
}
function oldClimate(d) {
  const [f,mode,fan,l,r,,units]=d, fahrenheit=bit(units,7);
  const temp=v=>v===255?{status:"unknown"}:{status:"value",
    value:fahrenheit?v+60:15+v/2,unit:fahrenheit?"F":"C"};
  return {type:"climate",power:bit(f,7),ac:bit(f,6),recirculation:!bit(f,5),
    maxAc:bit(f,4),auto:bit(f,3),dual:bit(f,2),rearDefog:bit(f,1),
    frontDefog:bit(f,0),airflow:[0,2,3,1,5,4,6,7][mode]??null,
    fan,left:temp(l),right:temp(r)};
}
export function decode(profile,frame) {
  if(profile!=="mixed"&&profile!=="standard")throw Error("Unknown profile");
  const d=frame.data;
  if(!Array.isArray(d)||!d.every(x=>Number.isInteger(x)&&x>=0&&x<=255))return [];
  const old=profile==="standard";
  if(frame.kind==="fixed")return !old&&frame.header===0xfd&&d.length===4?[mixedClimate(d)]:[];
  if(frame.kind!=="standard"||frame.header!==(old?0xfd:0xfc))return [];
  switch(frame.command){
    case 0x12: if(!d.length)return []; return [{type:"key",raw:d[0],pressed:d[0]!==0,
      name:d[0]===18?(old?"previous":"next"):d[0]===19?(old?"next":"previous"):keys[d[0]]??null}];
    case 0x40:
      if(!d.length)return [];
      const result=[doors(d[0],old)];
      if(!old&&d.length>=8)result.push({type:"trip",averageSpeed:d[1],
        speedUnit:bit(d[0],0)?"mph":"km/h",currentConsumption:be(d[2],d[3])/10,
        averageConsumption:be(d[4],d[5])/10,consumptionUnit:"L/100km",
        rangeKm:be(d[6],d[7])});
      return result;
    case 0x21:return old&&d.length>=9?[oldClimate(d)]:[];
    case 0x27:return old&&d.length>=1?[{type:"ambient",celsius:d[0]/2-40}]:[];
    case 0x29:return d.length>=2?[{type:"steering",raw:be(d[1],d[0]),
      centered:be(d[1],d[0])-7744}]:[];
    default:return [];
  }
}
export function runTests(parser) {
  let count=0;
  const check=(v,label)=>{if(!v)throw Error(label);count++;};
  const receive=(profile,cmd,d,fixed=false)=>{
    const h=profile==="standard"||fixed?253:252;
    const b=fixed?d:[d.length+3,cmd,...d];
    const wire=[h,...b,b.reduce((s,x)=>(s+x)&255,0)];
    return parser(profile).feed(wire).flatMap(f=>decode(profile,f));
  };
  for(const profile of ["mixed","standard"]){
    const old=profile==="standard";
    for(let v=0;v<256;v++){
      const result=receive(profile,0x40,[v,42,0,87,0,65,1,44]);
      const d=result[0];
      check(d.frontLeft===bit(v,7)&&d.frontRight===bit(v,6)&&d.rearLeft===bit(v,5)&&d.rearRight===bit(v,4),"doors");
      check(d.rear===(old?bit(v,3):null)&&d.front===(old?bit(v,2):null),"extra doors");
      check(result.length===(old?1:2),"profile separation");
      if(!old){let t=result[1];check(t.averageSpeed===42&&t.speedUnit===(bit(v,0)?"mph":"km/h")&&t.currentConsumption===8.7&&t.averageConsumption===6.5&&t.rangeKm===300,"trip");}
      const k=receive(profile,0x12,[v])[0];
      check(k.raw===v&&k.pressed===(v!==0),"key raw");
      if(old)check(receive(profile,0x27,[v])[0].celsius===v/2-40,"ambient all");
    }
    check(receive(profile,0x12,[18])[0].name===(old?"previous":"next"),"key next");
    check(receive(profile,0x12,[19])[0].name===(old?"next":"previous"),"key prev");
    check(receive(profile,0x29,[0x40,0x1e])[0].centered===0,"angle center");
    for(const cmd of [0x12,0x40,0x21,0x27,0x29,0x99])check(receive(profile,cmd,[]).length===0,"empty");
    check(receive(profile,0x29,[1]).length===0,"short steering");
    check(receive(profile,0x99,[1,2]).length===0,"unknown");
  }
  for(let n=1;n<8;n++)check(receive("mixed",0x40,Array(n).fill(0)).length===1,"short trip");
  for(let n=1;n<9;n++)check(receive("standard",0x21,Array(n).fill(0)).length===0,"short climate");
  for(let v=0;v<256;v++){
    let c=receive("standard",0x21,[v,3,4,12,14,0,0,0,0])[0];
    check(c.left.value===21&&c.right.value===22&&c.left.unit==="C"&&c.fan===4,"old temperature");
    check(c.power===bit(v,7)&&c.ac===bit(v,6)&&c.recirculation===!bit(v,5)&&c.auto===bit(v,3),"old flags");
  }
  let c=receive("standard",0x21,[0,0,0,10,255,0,128,0,0])[0];
  check(c.left.value===70&&c.left.unit==="F"&&c.right.status==="unknown","F and unknown");
  c=receive("mixed",0,[22,0xc7,4,5],true)[0];
  check(c.left.value===22.5&&c.ac&&c.auto&&c.econ&&c.recirculation&&c.frontDefog&&c.fan===4,"mixed climate");
  for(const [v,status] of [[0,"LO"],[255,"HI"],[254,"unknown"]])check(receive("mixed",0,[v,0,0,0],true)[0].left.status===status,"special");
  check(receive("mixed",0,[110,0,128,5],true)[0].celsius===10.5,"ambient");
  check(receive("mixed",0,[90,0,128,0],true)[0].celsius===-10,"negative ambient");
  check(receive("mixed",0,[20,0x29,0,0],true)[0].type==="unresolvedFixed","ambiguous angle");
  check(receive("mixed",0,[20,0x31,0,0],true)[0].type==="unresolvedFixed","ambiguous EQ");
  check(receive("mixed",0,[20,0,0,15],true)[0].left.status==="unknown","invalid decimal");
  return {checks:count,failures:0};
}

// Node: import {parser} from './raise_uart_host_parser.mjs'; import {runTests} from './raise_stock_host_decoder.mjs'; console.log(runTests(parser));
