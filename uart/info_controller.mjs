// Offline semantic controller; timings are policy, not measured stock behaviour.
const tracked=new Set(["MODE","NEXT","PREV"]);
const actionId=v=>{
  if(v==null)return null;
  if(typeof v!=="string"||!v.trim()||v.length>128)throw Error("Invalid action ID");
  return v;
};
export class InfoController {
  constructor({holdMs=1200,idleMs=5000,stuckMs=5000,actions={}}={}) {
    if(![holdMs,idleMs,stuckMs].every(v=>Number.isFinite(v)&&v>0)||stuckMs<=holdMs)throw Error("Invalid timing");
    this.holdMs=holdMs;this.idleMs=idleMs;this.stuckMs=stuckMs;
    this.actions={prev:actionId(actions.prev),next:actionId(actions.next),infoPrev:actionId(actions.infoPrev)};
    this.active=false;this.infoAllowed=true;this.held=null;this.blocked=null;
    this.deadline=null;this.lastTime=-Infinity;
  }
  clock(now){
    if(!Number.isFinite(now)||now<this.lastTime)throw Error("Nonmonotonic time");
    this.lastTime=now;
  }
  // Abort without treating a synthetic release as a tap or executing a due action.
  abortHold(now,block=false){
    this.clock(now);
    const h=this.held;this.held=null;
    this.blocked=block&&h?h.key:null;
    this.deadline=this.active?now+this.idleMs:null;
    return h&&!h.consume?[{type:"pass",key:h.key,down:false}]:[];
  }
  setInfoGate(now,allowed){
    this.clock(now);
    const out=[];
    if(!allowed&&this.infoAllowed){
      if(this.held&&(this.held.info||this.held.key==="MODE"))out.push(...this.abortHold(now,true));
      if(this.active)out.push({type:"exitInfo",reason:"gate"});
      this.active=false;this.deadline=null;
    }
    this.infoAllowed=!!allowed;return out;
  }
  advance(now){
    this.clock(now);
    const out=[],h=this.held;
    if(h&&now-h.start>=this.stuckMs){
      out.push(...this.abortHold(now,true));
      if(this.active){this.active=false;this.deadline=null;out.push({type:"exitInfo",reason:"stuck"});}
      return out;
    }
    if(h&&h.consume&&!h.long&&now-h.start>=this.holdMs){
      h.long=true;
      // Custom actions require an explicit release before the stuck deadline.
      if(h.key==="MODE"&&this.infoAllowed){
        this.active=!this.active;
        out.push({type:this.active?"enterInfo":"exitInfo"});
      }else if(h.key==="NEXT"&&h.info&&this.active&&this.infoAllowed)out.push({type:"resetCandidate"});
    }
    if(this.active&&!h&&this.deadline!==null&&now>=this.deadline){
      this.active=false;this.deadline=null;out.push({type:"exitInfo",reason:"timeout"});
    }
    return out;
  }
  event(key,down,now){
    if(typeof down!=="boolean")throw Error("Invalid edge");
    this.clock(now);
    const out=[];
    if(down&&this.held&&this.held.key!==key)out.push(...this.abortHold(now));
    out.push(...this.advance(now));
    if(this.blocked===key){if(!down)this.blocked=null;return out;}
    if(down&&this.blocked!==null)this.blocked=null;
    if(!tracked.has(key))return [...out,{type:"pass",key,down}];
    if(down){
      if(this.held)return out;
      const info=this.active;
      const action=key==="PREV"?(info?this.actions.infoPrev:this.actions.prev):key==="NEXT"&&!info?this.actions.next:null;
      const consume=key==="MODE"||info||action!==null;
      this.held={key,start:now,consume,long:false,info,action};
      if(!consume)out.push({type:"pass",key,down});
      return out;
    }
    const h=this.held;
    if(!h||h.key!==key)return out;
    this.held=null;
    if(!h.consume)out.push({type:"pass",key,down});
    else if(h.long&&h.action!==null)out.push({type:"customAction",key,mode:h.info?"info":"media",action:h.action});
    else if(!h.long){
      if(key==="MODE"&&!this.active)out.push({type:"mediaModeTap"});
      else if(key==="NEXT"&&h.info&&this.active)out.push({type:"nextCandidate"});
      else if(key==="PREV"&&h.info&&this.active)out.push({type:"prevUnresolved"});
      else if(!h.info&&key!=="MODE")out.push({type:"mediaKeyTap",key});
    }
    this.deadline=this.active?now+this.idleMs:null;
    return out;
  }
  cancel(now){
    const out=this.abortHold(now);
    if(this.active)out.push({type:"exitInfo",reason:"cancel"});
    this.active=false;this.deadline=null;return out;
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
  eq(c.cancel(15000),[]);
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
