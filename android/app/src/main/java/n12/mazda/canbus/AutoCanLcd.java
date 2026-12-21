package n12.mazda.canbus;
import android.os.Handler;
import android.util.Log;
import de.robv.android.xposed.XposedBridge;
import de.robv.android.xposed.XposedHelpers;
import de.robv.android.xposed.XC_MethodReplacement;
import java.lang.reflect.Method;
import java.lang.reflect.InvocationTargetException;

/** Never replaces a stock source update. All writes use the existing service lock and packer. */
final class AutoCanLcd {

 private static final String STATE="n12.mazda.canbus.lcd";
 private final Method send;
 private final Handler handler;
 private final AutoCanInfo info;
 private static final class State {
  final Object decoder,manager;
  final BkLcdPulse pulse=new BkLcdPulse();
  State(Object decoder,Object manager){this.decoder=decoder;this.manager=manager;}
 }
 AutoCanLcd(Class<?> serviceClass,Handler handler,AutoCanInfo info){
  this.handler=handler;this.info=info;
  send=XposedHelpers.findMethodExact(serviceClass,"sendData",byte[].class,int.class);
  XposedBridge.hookMethod(send,new XC_MethodReplacement(){
   @Override protected Object replaceHookedMethod(MethodHookParam p)throws Throwable{
    Object service=p.thisObject;
    synchronized(service){
     Object result;
     long begin=android.os.SystemClock.elapsedRealtime();
     try{result=XposedBridge.invokeOriginalMethod(send,service,p.args);}
     catch(InvocationTargetException e){
      capture(service,begin,(byte[])p.args[0],(Integer)p.args[1],false);
      try{State s=state(service);if(s!=null)s.pulse.stockWritten((byte[])p.args[0],(Integer)p.args[1],false);}catch(Throwable ignored){}
      throw e.getCause();
     }
     capture(service,begin,(byte[])p.args[0],(Integer)p.args[1],Boolean.TRUE.equals(result));
     try{
      State s=state(service);
      if(s!=null)s.pulse.stockWritten((byte[])p.args[0],(Integer)p.args[1],Boolean.TRUE.equals(result));
     }catch(Throwable e){Log.e("BK_LCD","Stock capture failed",e);}
     return result;
    }
   }
  });
 }
 static boolean isCommand(String value){return value!=null&&(value.startsWith(BkLcd.SET)||BkLcd.RESTORE.equals(value));}
 private State state(Object service){
  State s=(State)XposedHelpers.getAdditionalInstanceField(service,STATE);
  if(!AutoCanHook.ready(service)){
   if(s!=null){s.pulse.reset();XposedHelpers.removeAdditionalInstanceField(service,STATE);}
   return null;
  }
  Object decoder=XposedHelpers.getObjectField(service,"mBaseDecorder");
  Object manager=XposedHelpers.callMethod(service,"getPacketManager");
  if(s==null||s.decoder!=decoder||s.manager!=manager){
   if(s!=null)s.pulse.reset();
   s=new State(decoder,manager);
   XposedHelpers.setAdditionalInstanceField(service,STATE,s);
  }
  return s;
 }
 private void capture(Object service,long begin,byte[] body,int len,boolean ok){
  try{info.capture(service,begin,android.os.SystemClock.elapsedRealtime(),body,len,ok);}
  catch(Throwable e){Log.w("MazdaBK","INFO trace capture failed",e);}
 }
 private boolean write(Object service,byte[] body){
  long begin=android.os.SystemClock.elapsedRealtime();boolean ok=false;
  try{ok=AutoCanHook.ready(service)&&Boolean.TRUE.equals(XposedBridge.invokeOriginalMethod(send,service,new Object[]{body,body.length}));return ok;}
  catch(Throwable e){Log.e("BK_LCD","UART write failed",e);return false;}
  finally{capture(service,begin,body,body.length,ok);}
 }
 // Caller holds the service monitor.
 boolean command(Object service,String value){
  State s=state(service);
  if(s==null)return false;
  if(BkLcd.RESTORE.equals(value))return s.pulse.restore(body->write(service,body));
  String text=value.substring(BkLcd.SET.length());
  long token=s.pulse.show(text,body->write(service,body));
  if(token<0)return false;
  if(!handler.postDelayed(()->{
   synchronized(service){
    try{
     if(state(service)==s&&!s.pulse.expire(token,body->write(service,body)))Log.w("BK_LCD","Timed restore failed");
    }catch(Throwable e){Log.e("BK_LCD","Timed restore failed",e);}
   }
  },5000)){
   s.pulse.restore(body->write(service,body));
   return false;
  }
  return true;
 }
 void restore(Object service){
  try{
   State s=state(service);
   if(s!=null&&!s.pulse.restore(body->write(service,body)))Log.w("BK_LCD","Restore failed");
  }catch(Throwable e){Log.e("BK_LCD","Restore failed",e);}
 }
}
