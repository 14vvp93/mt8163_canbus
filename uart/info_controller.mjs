// Offline gesture controller; no vehicle I/O. Defaults are experimental, not measured SimpleSoft timings.
export class InfoController {
  constructor({holdMs=1200,idleMs=5000}={}) {
    if(!Number.isFinite(holdMs)||holdMs<=0||!Number.isFinite(idleMs)||idleMs<=0)throw Error("Invalid timing");
    this.holdMs=holdMs; this.idleMs=idleMs; this.active=false;
    this.held=null; this.deadline=null; this.lastTime=-Infinity;
  }
  // Deterministic offline state machine. Returns semantic intents, not CAN/UART frames.
  advance(now) {
    if(!Number.isFinite(now)||now<this.lastTime)throw Error("Nonmonotonic time");
    this.lastTime=now;
    const out=[];
    const h=this.held;
    if(h&&h.consume&&!h.long&&now-h.start>=this.holdMs){
      h.long=true;
      if(h.key==="MODE"){
        this.active=!this.active;
        out.push({type:this.active?"enterInfo":"exitInfo"});
      }else if(h.key==="NEXT"&&this.active)out.push({type:"resetCandidate"});
    }
    if(this.active&&!h&&this.deadline!==null&&now>=this.deadline){
      this.active=false;this.deadline=null;out.push({type:"exitInfo",reason:"timeout"});
    }
    return out;
  }
  event(key,down,now){
    if(typeof down!=="boolean")throw Error("Invalid edge");
    const out=this.advance(now);
    if(!["MODE","NEXT","PREV"].includes(key))return [...out,{type:"pass",key,down}];
    if(down){
      if(this.held){
        if(this.held.key===key&&!this.held.consume)out.push({type:"pass",key,down});
        // Ignore overlapping tracked keys; this model expects one held key.
        return out;
      }
      const consume=key==="MODE"||this.active;
      this.held={key,start:now,consume,long:false};
      if(!consume)out.push({type:"pass",key,down});
      return out;
    }
    const h=this.held;
    if(!h||h.key!==key)return out;
    this.held=null;
    if(!h.consume)out.push({type:"pass",key,down});
    else if(!h.long){
      if(key==="MODE"&&!this.active)out.push({type:"mediaModeTap"});
      else if(key==="NEXT"&&this.active)out.push({type:"nextCandidate"});
      else if(key==="PREV"&&this.active)out.push({type:"prevUnresolved"});
    }
    this.deadline=this.active?now+this.idleMs:null;
    return out;
  }
  cancel(now){
    const out=this.advance(now);
    // Do not dispatch any newly due vehicle intents when cancelling.
    const wasActive=this.active;
    this.active=false;this.held=null;this.deadline=null;
    return wasActive||out.some(x=>x.type==="exitInfo")?[{type:"exitInfo",reason:"cancel"}]:[];
  }
}

function runTests(){
  let n=0;
  const eq=(a,b)=>{if(JSON.stringify(a)!==JSON.stringify(b))throw Error(JSON.stringify({actual:a,expected:b}));n++;};
  const c=new InfoController({holdMs:1200,idleMs:5000});
  eq(c.event("MODE",true,0),[]);
  eq(c.event("MODE",false,100),[{type:"mediaModeTap"}]);
  eq(c.event("NEXT",true,200),[{type:"pass",key:"NEXT",down:true}]);
  eq(c.event("NEXT",false,300),[{type:"pass",key:"NEXT",down:false}]);
  eq(c.event("MODE",true,1000),[]);
  eq(c.event("MODE",true,1500),[]);
  eq(c.advance(2199),[]);
  eq(c.advance(2200),[{type:"enterInfo"}]);
  eq(c.advance(2400),[]);
  eq(c.event("MODE",false,2500),[]);
  eq(c.active,true);
  eq(c.event("NEXT",true,2600),[]);
  eq(c.event("NEXT",false,2700),[{type:"nextCandidate"}]);
  eq(c.event("PREV",true,2800),[]);
  eq(c.event("PREV",false,2900),[{type:"prevUnresolved"}]);
  eq(c.event("NEXT",true,3000),[]);
  eq(c.event("NEXT",true,4000),[]);
  eq(c.advance(4199),[]);
  eq(c.advance(4200),[{type:"resetCandidate"}]);
  eq(c.advance(4300),[]);
  eq(c.event("NEXT",false,4400),[]);
  eq(c.advance(9399),[]);
  eq(c.advance(9400),[{type:"exitInfo",reason:"timeout"}]);
  eq(c.event("PREV",true,9500),[{type:"pass",key:"PREV",down:true}]);
  eq(c.event("PREV",false,9600),[{type:"pass",key:"PREV",down:false}]);
  eq(c.event("MODE",true,10000),[]);
  eq(c.event("MODE",false,11200),[{type:"enterInfo"}]);
  eq(c.event("MODE",true,11300),[]);
  eq(c.event("MODE",false,12500),[{type:"exitInfo"}]);
  eq(c.active,false);
  eq(c.event("MODE",true,13000),[]);
  eq(c.cancel(15000),[{type:"exitInfo",reason:"cancel"}]);
  eq(c.event("MODE",false,15100),[]);
  eq(c.active,false);
  eq(c.event("MODE",true,16000),[]);
  eq(c.advance(17200),[{type:"enterInfo"}]);
  eq(c.event("MODE",false,17300),[]);
  eq(c.event("NEXT",true,17400),[]);
  eq(c.cancel(19000),[{type:"exitInfo",reason:"cancel"}]);
  eq(c.event("NEXT",false,19100),[]);
  eq(c.event("VOLUME",true,19200),[{type:"pass",key:"VOLUME",down:true}]);
  // Exercise repeated press/release events across 50 independent sessions.
  for(let i=0;i<50;i++){
    const s=new InfoController();
    eq(s.event("MODE",true,0),[]);
    eq(s.event("MODE",true,1000),[]);
    eq(s.advance(1200),[{type:"enterInfo"}]);
    eq(s.event("MODE",false,1300),[]);
    eq(s.event("NEXT",true,1400),[]);
    eq(s.event("NEXT",false,1500),[{type:"nextCandidate"}]);
    eq(s.event("NEXT",false,1501),[]);
    eq(s.advance(6500),[{type:"exitInfo",reason:"timeout"}]);
  }
  return n;
}
export {runTests};
