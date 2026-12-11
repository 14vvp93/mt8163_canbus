// Offline state and gesture model. Outputs intents, never device commands.
export function vehicleState() {
  const fields=["doors","climate","ambient","trip","steering"];
  const values=new Map();
  return {
    update(event,now) {
      if(!fields.includes(event.type))return false;
      values.set(event.type,{value:JSON.parse(JSON.stringify(event)),at:now});
      return true;
    },
    snapshot(now) {
      return Object.fromEntries(fields.map(k=>{
        const s=values.get(k);
        return [k,s?{value:JSON.parse(JSON.stringify(s.value)),ageMs:Math.max(0,now-s.at)}:null];
      }));
    },
    reset(){values.clear();}
  };
}
// Times are explicit monotonic milliseconds; no real timers in this model.
export function gestures({holdMs=1200,idleMs=10000,stuckMs=5000}={}) {
  if(![holdMs,idleMs,stuckMs].every(Number.isFinite)||holdMs<=0||idleMs<=0||stuckMs<=holdMs)
    throw Error("Invalid durations");
  let active=false, last=0, down=null, clock=0, blocked=false;
  function advance(now,out) {
    if(!Number.isFinite(now)||now<clock)throw Error("Non-monotonic clock");
    clock=now;
    // Fail closed on missing release; no inferred action.
    if(down&&now-down.at>=stuckMs){down=null;blocked=true;out.push("key.cancel");}
    if(active&&!down&&now-last>=idleMs){active=false;out.push("info.exit.timeout");}
  }
  return {
    input(event,now) {
      const out=[];advance(now,out);
      if(event.type!=="key")return out;
      if(blocked){if(!event.pressed)blocked=false;return out;}
      if(event.pressed) {
        if(down&&down.raw===event.raw)return out;
        if(down)out.push("key.cancel");
        down={raw:event.raw,name:event.name,at:now};
        if(active)last=now;
        return out;
      }
      if(!down)return out;
      const key=down;down=null;
      const long=now-key.at>=holdMs;
      if(key.name==="mode"&&long){
        active=!active;out.push(active?"info.enter":"info.exit");
      }else if(active&&key.name==="next"){
        out.push(long?"info.reset.request":"info.next.request");
      }else if(active&&key.name==="previous"){
        if(!long)out.push("info.previous.request");
      }else if(key.name){
        out.push("normal."+key.name+"."+(long?"long":"short"));
      }
      if(active)last=now;
      return out;
    },
    tick(now){const out=[];advance(now,out);return out;},
    reset(){active=false;down=null;blocked=false;last=clock;},
    get active(){return active;}
  };
}
export function runTests(parser,decode) {
  let checks=0;
  const check=(ok,msg)=>{if(!ok)throw Error(msg);checks++;};
  const eq=(a,b)=>JSON.stringify(a)===JSON.stringify(b);
  const key=(raw,name,pressed=true)=>({type:"key",raw,name,pressed});
  const release=key(0,null,false);
  for(const profile of ["standard","mixed"]){
    const state=vehicleState(),g=gestures(),p=parser(profile);
    const rx=(cmd,data,t)=>{
      const body=[data.length+3,cmd,...data];
      return p.feed([profile==="standard"?253:252,...body,body.reduce((s,b)=>(s+b)&255,0)])
        .flatMap(f=>decode(profile,f)).flatMap(e=>{state.update(e,t);return g.input(e,t);});
    };
    check(Object.values(state.snapshot(0)).every(x=>x===null),"initial unknown");
    rx(0x40,[128,42,0,87,0,65,1,44],0);
    check(state.snapshot(1).doors.value.frontLeft,"door");
    check(state.snapshot(1).doors.ageMs===1,"age");
    check((state.snapshot(1).trip!==null)===(profile==="mixed"),"trip separation");
    check(state.snapshot(1).ambient===null,"ambient independent");
    const clone=state.snapshot(1);clone.doors.value.frontLeft=false;
    check(state.snapshot(1).doors.value.frontLeft,"immutable snapshot");
    rx(0x12,[17],10);
    check(eq(rx(0x12,[0],1209),["normal.mode.short"]),"short mode");
    rx(0x12,[17],2000);rx(0x12,[17],3100);
    check(eq(rx(0x12,[0],3200),["info.enter"]),"duplicate press");
    const next=profile==="standard"?19:18,prev=profile==="standard"?18:19;
    rx(0x12,[next],3300);
    check(eq(rx(0x12,[0],3400),["info.next.request"]),"next");
    rx(0x12,[prev],3500);
    check(eq(rx(0x12,[0],3600),["info.previous.request"]),"prev");
    rx(0x12,[next],3700);
    check(eq(rx(0x12,[0],4900),["info.reset.request"]),"reset intent");
    check(eq(rx(0x12,[0],5000),[]),"duplicate release");
    check(eq(g.tick(14899),[]),"idle boundary before");
    check(eq(g.tick(14900),["info.exit.timeout"]),"idle boundary");
    rx(0x12,[next],15000);
    check(eq(rx(0x12,[0],15100),["normal.next.short"]),"media restored");
    state.reset();g.reset();p.reset();
    check(Object.values(state.snapshot(15100)).every(x=>x===null)&&!g.active,"reset");
  }
  let g=gestures();
  g.input(key(17,"mode"),0);
  check(eq(g.tick(5000),["key.cancel"]),"stuck key");
  check(eq(g.input(release,5001),[]),"late release ignored");
  g.input(key(17,"mode"),6000);
  check(eq(g.input(key(18,"next"),6100),["key.cancel"]),"replacement");
  check(eq(g.input(release,6200),["normal.next.short"]),"replacement release");
  g=gestures();
  g.input(key(17,"mode"),0);
  check(eq(g.input(key(17,"mode"),5000),["key.cancel"]),"stuck repeat");
  check(eq(g.input(key(17,"mode"),5100),[]),"blocked repeat");
  check(eq(g.input(release,6500),[]),"blocked release");
  check(!g.active,"no accidental INFO");
  g.input(key(17,"mode"),7000);
  check(eq(g.input(release,8200),["info.enter"]),"fresh hold");
  g.input(key(17,"mode"),8300);
  check(eq(g.input(release,9500),["info.exit"]),"long MODE exit");
  for(let i=0;i<1000;i++){
    g=gestures();g.input(key(17,"mode"),0);
    const t=1000+i;
    check(eq(g.input(release,t),[t>=1200?"info.enter":"normal.mode.short"]),"threshold "+t);
  }
  return {checks,failures:0};
}

// Run with parser and decode imports from neighboring host modules.
