import assert from "node:assert/strict";
import {InfoController,runTests} from "../uart/info_controller.mjs";
import {InfoBridge} from "./native_info_bridge.mjs";
const legacy=runTests();
const options={holdMs:1200,idleMs:5000,stuckMs:5000,actions:{prev:"app.music",next:"media.playPause",infoPrev:"intent.clock"}};
const eq=assert.deepEqual;
let cases=0;
for(const profile of ["standard","mixed"]){
 const prev=profile==="standard"?18:19,next=profile==="standard"?19:18;
 const packet=raw=>[profile==="standard"?253:252,4,18,raw,(22+raw)&255];
 const fresh=()=>new InfoBridge(profile,options);
 for(const [raw,key,action] of [[prev,"PREV","app.music"],[next,"NEXT","media.playPause"]]){
  for(let ms=0;ms<=5001;ms++){
   const b=fresh();
   eq(b.feed(packet(raw),0,true),[]);
   const result=b.feed(packet(0),ms,true);
   eq(result,ms>=5000?[]:ms<1200?[{type:"mediaKeyTap",key}]:[{type:"customAction",key,mode:"media",action}]);
   eq(b.feed(packet(0),ms+1,true),[]);
   cases++;
  }
  const b=fresh();
  b.feed(packet(raw),0,true);eq(b.advance(1200,true),[]);
  eq(b.feed(packet(raw),1300,true),[]);
  eq(b.advance(5000,true),[]);
  eq(b.feed(packet(raw),5100,true),[]);
  eq(b.feed(packet(0),5200,true),[]);
  b.feed(packet(raw),5300,true);eq(b.feed(packet(0),6500,true),[{type:"customAction",key,mode:"media",action}]);
 }
 const b=fresh(),send=(raw,t,g=true)=>b.feed(packet(raw),t,g);
 send(17,0);eq(b.advance(1200,true),[{type:"enterInfo"}]);send(0,1300);
 send(prev,1400);eq(send(0,1500),[{type:"prevUnresolved"}]);
 send(prev,1600);eq(b.advance(2800,true),[]);
 eq(send(0,2900),[{type:"customAction",key:"PREV",mode:"info",action:"intent.clock"}]);
 send(next,3000);eq(b.advance(4200,true),[{type:"resetCandidate",accepted:true}]);eq(send(0,4300),[]);
 send(next,4400);eq(b.advance(4500,false),[{type:"exitInfo",reason:"gate"}]);
 eq(b.advance(5600,true),[]);eq(send(0,5700),[]);
 send(next,5800,false);eq(send(0,7000,false),[{type:"customAction",key:"NEXT",mode:"media",action:"media.playPause"}]);
 send(prev,7100);eq(send(next,7200),[]);eq(send(0,7300),[{type:"mediaKeyTap",key:"NEXT"}]);
 send(prev,7400);eq(b.cancel(9000),[]);eq(send(prev,9100),[]);eq(send(0,9200),[]);
 send(prev,9300);eq(send(0,10500),[{type:"customAction",key:"PREV",mode:"media",action:"app.music"}]);
 assert.throws(()=>b.advance(10499,true),/Nonmonotonic/);
 // frame() alone must cancel INFO on gate loss; pending event delivered once.
 const c=fresh(),f=new Uint8Array(8);
 c.feed(packet(17),0,true);c.advance(1200,true);c.feed(packet(0),1300,true);
 c.feed(packet(next),1400,true);eq(c.feed(packet(0),1500,true),[{type:"nextCandidate",accepted:true}]);
 assert.equal(c.frame(f,1500,true)[4],8);
 assert.equal(c.frame(f,1501,false)[4],0);
 eq(c.advance(1600,true),[{type:"exitInfo",reason:"gate"}]);eq(c.advance(1601,true),[]);
}
assert.throws(()=>new InfoController({holdMs:5000,stuckMs:5000}),/Invalid timing/);
assert.throws(()=>new InfoController({actions:{prev:123}}),/Invalid action/);
console.log("Configurable key actions:",cases,"release-boundary cases; legacy controller:",legacy,"assertions; lifecycle passed");
