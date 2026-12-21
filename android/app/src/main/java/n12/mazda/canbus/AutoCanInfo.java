package n12.mazda.canbus;
import android.os.Handler;
import android.os.SystemClock;
import java.util.function.Consumer;
import de.robv.android.xposed.XposedHelpers;
import de.robv.android.xposed.XposedBridge;

final class AutoCanInfo {
 private final Handler handler;
 private Object owner,decoder;
 private BkInfoTrace trace;
 private boolean busy,writing;
 AutoCanInfo(Handler handler){this.handler=handler;}
 void capture(Object service,long begin,long end,byte[] body,int length,boolean ok){
  synchronized(service){
   if(trace!=null&&owner==service){
    if(!AutoCanHook.ready(service)||decoder!=XposedHelpers.getObjectField(service,"mBaseDecorder"))return;
    trace.record(begin,end,body,length,ok,writing);
   }
  }
 }
 private boolean send(Object service,byte[] body){
  writing=true;
  try{return Boolean.TRUE.equals(XposedHelpers.callMethod(service,"sendData",body,body.length));}
  finally{writing=false;}
 }
 private BkInfoTrace start(Object service){
  if(trace!=null||busy||!AutoCanHook.ready(service))throw new IllegalStateException("INFO trace busy or profile unavailable");
  owner=service;decoder=XposedHelpers.getObjectField(service,"mBaseDecorder");
  return trace=new BkInfoTrace(SystemClock.elapsedRealtime());
 }
 private void finish(Object service,BkInfoTrace t,Consumer<String> sink){
  String result;
  synchronized(service){
   if(trace!=t)return;
   try{
    if(!AutoCanHook.ready(service)||decoder!=XposedHelpers.getObjectField(service,"mBaseDecorder"))
     t.note(SystemClock.elapsedRealtime(),"PROFILE LOST; incomplete trace");
   }catch(Throwable e){t.note(SystemClock.elapsedRealtime(),"PROFILE unavailable");}
   result=t.result();trace=null;owner=null;decoder=null;
  }
  try{sink.accept(result);}finally{XposedBridge.log("MazdaBK: "+result);}
 }
 private void finishAfter(Object service,BkInfoTrace t,int delay,Consumer<String> sink){
  if(!handler.postDelayed(()->finish(service,t,sink),delay)){
   t.note(SystemClock.elapsedRealtime(),"Trace end scheduling failed");
   finish(service,t,sink);
  }
 }
 void observe(Object service,Consumer<String> sink){
  BkInfoTrace t=start(service);
  t.note(SystemClock.elapsedRealtime(),"PASSIVE 10s; no test transmission");
  finishAfter(service,t,10000,sink);
 }
 void pulse(Object service,int ms,Consumer<String> sink){
  if(ms!=200)throw new IllegalArgumentException("short 200ms test only");
  BkInfoTrace t=start(service);
  Object testDecoder=decoder;
  byte[] press={5,6,0,(byte)128},release={5,6,0,0};
  busy=true;
  boolean ok=false;
  try{ok=send(service,press);}
  finally{
   long sent=SystemClock.elapsedRealtime();
   t.note(sent,"PRESS returned "+ok+"; requesting release in "+ms+"ms");
   // Even a failed write may have partially reached UART; try release once when profile is unchanged.
   Runnable up=()->{synchronized(service){
    try{
     long now=SystemClock.elapsedRealtime();
     boolean same=AutoCanHook.ready(service)&&testDecoder==XposedHelpers.getObjectField(service,"mBaseDecorder");
     boolean released=same&&send(service,release);
     t.note(SystemClock.elapsedRealtime(),"RELEASE returned "+released+" actualDelay="+(now-sent)+"ms");
    }catch(Throwable e){t.note(SystemClock.elapsedRealtime(),"RELEASE exception "+e.getClass().getSimpleName());}
    finally{busy=false;finishAfter(service,t,2000,sink);}
   }};
   if(!handler.postDelayed(up,ms)){t.note(SystemClock.elapsedRealtime(),"Release scheduling failed; immediate release attempt");up.run();}
  }
  if(!ok)throw new IllegalStateException("press write failed; release attempted/scheduled");
 }
}
