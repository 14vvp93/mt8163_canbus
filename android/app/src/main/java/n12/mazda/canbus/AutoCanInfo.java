package n12.mazda.canbus;
import android.os.Handler;
import de.robv.android.xposed.XposedHelpers;
import de.robv.android.xposed.XposedBridge;
final class AutoCanInfo {
 private final Handler handler;
 private Object owner,decoder;
 private byte[] baseline;
 private boolean busy,writing;
 AutoCanInfo(Handler handler){this.handler=handler;}
 void capture(Object service,byte[] body,int length){
  synchronized(service){
   if(writing||body==null||length<4||length>body.length||(body[0]&255)!=length+1||body[1]!=6)return;
   if(!AutoCanHook.ready(service))return;
   owner=service;decoder=XposedHelpers.getObjectField(service,"mBaseDecorder");
   baseline=java.util.Arrays.copyOf(body,length);
   XposedBridge.log("MazdaBK: stock 06 captured length="+length);
  }
 }
 private boolean send(Object service,byte[] body){
  writing=true;
  try{return Boolean.TRUE.equals(XposedHelpers.callMethod(service,"sendData",body,body.length));}
  finally{writing=false;}
 }
 void pulse(Object service,int ms){
  if(ms!=100&&ms!=200&&ms!=500&&ms!=1000&&ms!=1500&&ms!=2000)throw new IllegalArgumentException("duration");
  if(busy||!AutoCanHook.ready(service))throw new IllegalStateException("Profile unavailable or test busy");
  Object testDecoder=XposedHelpers.getObjectField(service,"mBaseDecorder");
  // BK reference: D0 bit 5 plus gated D4 bit 3.
  byte[] press={5,6,2,(byte)128};
  byte[] release={5,6,0,0};
  busy=true;
  if(!handler.postDelayed(()->{synchronized(service){try{
   boolean ok=AutoCanHook.ready(service)&&testDecoder==XposedHelpers.getObjectField(service,"mBaseDecorder")&&send(service,release);
   XposedBridge.log("MazdaBK: INFO release UART="+ok);
  }finally{busy=false;}}},ms)){busy=false;throw new IllegalStateException("release scheduling failed");}
  if(!send(service,press))throw new IllegalStateException("press UART failed");
  XposedBridge.log("MazdaBK: INFO candidate 06 02 80 UART=true duration="+ms);
 }
}
