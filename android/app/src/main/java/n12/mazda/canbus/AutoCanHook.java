package n12.mazda.canbus;
import android.content.Context;
import android.os.Binder;
import android.os.IBinder;
import android.os.Parcel;
import android.os.Handler;
import android.os.Looper;
import java.util.concurrent.atomic.AtomicBoolean;
import de.robv.android.xposed.*;
import de.robv.android.xposed.callbacks.XC_LoadPackage;

/** Only the dedicated client may send validated BK session controls. */
public final class AutoCanHook implements IXposedHookLoadPackage, IXposedHookZygoteInit {
 private static final String CLIENT="n12.mazda.canbus";
 private static String modulePath;
 private static void log(String s){android.util.Log.i("MazdaBK",s);XposedBridge.log("MazdaBK: "+s); }
 @Override public void initZygote(StartupParam p){modulePath=p.modulePath;}
 private volatile IBinder callback;
 private volatile Object callbackService;
 private final AtomicBoolean pending=new AtomicBoolean();
 private final AtomicBoolean stockPending=new AtomicBoolean();
 private String authorizationError(Object service){
  try{
   android.content.pm.PackageManager pm=((Context)service).getPackageManager();
   String[] packages=pm.getPackagesForUid(Binder.getCallingUid());
   if(packages==null||packages.length!=1||!CLIENT.equals(packages[0]))return "UID packages: "+java.util.Arrays.toString(packages);
   if(modulePath==null)return "modulePath missing";
   int flags=android.content.pm.PackageManager.GET_SIGNING_CERTIFICATES;
   android.content.pm.PackageInfo trusted=pm.getPackageArchiveInfo(modulePath,flags);
   android.content.pm.PackageInfo installed=pm.getPackageInfo(CLIENT,flags);
   if(trusted==null)return "Module archive unreadable: "+modulePath;
   if(!CLIENT.equals(trusted.packageName))return "Module package mismatch";
   android.content.pm.Signature[] a,b;
   if(trusted.signingInfo!=null&&installed.signingInfo!=null){
    a=trusted.signingInfo.getApkContentsSigners();
    b=installed.signingInfo.getApkContentsSigners();
   }else{
    int legacy=android.content.pm.PackageManager.GET_SIGNATURES;
    trusted=pm.getPackageArchiveInfo(modulePath,legacy);
    installed=pm.getPackageInfo(CLIENT,legacy);
    if(trusted==null||!CLIENT.equals(trusted.packageName))return "Legacy module archive invalid";
    a=trusted.signatures;
    b=installed.signatures;
   }
   if(a==null||b==null||a.length!=1||b.length!=1)return "Unexpected signer count";
   java.security.MessageDigest digest=java.security.MessageDigest.getInstance("SHA-256");
   return java.security.MessageDigest.isEqual(digest.digest(a[0].toByteArray()),digest.digest(b[0].toByteArray()))?null:"Signer mismatch";
  }catch(Exception e){return "Authorization exception: "+e;}
 }
 private void sendTrace(Object service,IBinder target,String message){
  if(callbackService!=service||callback!=target||!target.isBinderAlive())return;
  Parcel data=Parcel.obtain();
  try{
   data.writeInterfaceToken("com.hcn.autocan.aidl.ICustomDataCallBack");data.writeString(message);
   target.transact(6,data,null,IBinder.FLAG_ONEWAY);
  }catch(Throwable e){android.util.Log.w("MazdaBK","INFO trace callback failed",e);}
  finally{data.recycle();}
 }
 private boolean authorized(Object service){return authorizationError(service)==null;}
 static boolean ready(Object service){
  Object manager=XposedHelpers.callMethod(service,"getPacketManager");
  Object decoder=XposedHelpers.getObjectField(service,"mBaseDecorder");
  return manager!=null&&decoder!=null&&decoder.getClass().getName().equals("com.hcn.autocan.raise.Mazda.Mazda_RaiseDataDecorder")
   &&((Number)XposedHelpers.callMethod(manager,"getPacketType")).intValue()==3
   &&!XposedHelpers.getBooleanField(service,"is_updating_can_box");
 }
 @Override public void handleLoadPackage(XC_LoadPackage.LoadPackageParam lp) throws Throwable {
  if(!"com.hcn.autocan".equals(lp.packageName))return;
  log("Hook loading: "+lp.processName);
  try {
  Handler handler=new Handler(Looper.getMainLooper());
  AutoCanInfo info=new AutoCanInfo(handler);
  AutoCanLcd lcd=new AutoCanLcd(XposedHelpers.findClass("com.hcn.autocan.service.CanService",lp.classLoader),handler,info);
  Class<?> cb=XposedHelpers.findClass("com.hcn.autocan.aidl.ICustomDataCallBack",lp.classLoader);
  for(String method:new String[]{"registerDataCallBack","unRegisterDataCallBack"}){
   XposedHelpers.findAndHookMethod("com.hcn.autocan.service.CanService$MyBinderData",lp.classLoader,method,cb,new XC_MethodHook(){
    @Override protected void beforeHookedMethod(MethodHookParam p){
     Object service=XposedHelpers.callMethod(p.thisObject,"getCanService");
     String error=authorizationError(service);
     if(error!=null){log("Callback authorization rejected: "+error);return;}
     log("Callback "+method+" authorized");
     p.setResult(null);
     if(p.args[0]==null)return;
     IBinder b=(IBinder)XposedHelpers.callMethod(p.args[0],"asBinder");
     synchronized(service){
      if(method.equals("registerDataCallBack")){
       if(callbackService==service&&callback!=null&&!b.equals(callback))lcd.restore(service);
       callbackService=service;callback=b;
      }else if(callbackService==service&&b.equals(callback)){
       lcd.restore(service);callback=null;callbackService=null;
      }
     }
    }
   });
  }
  XposedHelpers.findAndHookMethod("com.hcn.autocan.service.CanService",lp.classLoader,"onUnpackData",int.class,byte.class,byte[].class,int.class,new XC_MethodHook(){
   @Override protected void beforeHookedMethod(MethodHookParam p){
    try{
     IBinder b=callback;
     if(b==null||callbackService!=p.thisObject||!b.isBinderAlive()||(Integer)p.args[0]!=0)return;
     byte[] frame=BkBridge.report((byte[])p.args[2],(Integer)p.args[3]);
     if(frame==null){
      byte[] raw=(byte[])p.args[2]; int len=(Integer)p.args[3];
      if(raw==null||len<2||len>256||len>raw.length||!stockPending.compareAndSet(false,true))return;
      byte[] stock=java.util.Arrays.copyOf(raw,len); Object service=p.thisObject;
      if(!handler.post(()->{try{
       if(callback!=b||callbackService!=service)return;
       Parcel data=Parcel.obtain();try{data.writeInterfaceToken("com.hcn.autocan.aidl.ICustomDataCallBack");data.writeByteArray(stock);b.transact(5,data,null,IBinder.FLAG_ONEWAY);}finally{data.recycle();}
      }catch(Throwable e){android.util.Log.w("MazdaBK","Stock callback failed",e);}finally{stockPending.set(false);}}))stockPending.set(false);
      return;
     }
     if(!pending.compareAndSet(false,true))return;
     if(!handler.post(()->{
      try{
       if(callback!=b||callbackService!=p.thisObject||!ready(p.thisObject))return;
       Parcel data=Parcel.obtain();
       try{
        data.writeInterfaceToken("com.hcn.autocan.aidl.ICustomDataCallBack");
        data.writeByteArray(frame);
        if(!b.transact(2,data,null,IBinder.FLAG_ONEWAY)&&callback==b)callback=null;
       }finally{data.recycle();}
      }catch(Throwable e){if(callback==b)callback=null;}
      finally{pending.set(false);}
     }))pending.set(false);
    }catch(Throwable e){android.util.Log.w("MazdaBK","RX hook failed",e);}
   }
  });
  XposedHelpers.findAndHookMethod("com.hcn.autocan.service.CanService$MyBinderData",lp.classLoader,
   "dataCtrlString",String.class,new XC_MethodHook(){
    @Override protected void beforeHookedMethod(MethodHookParam p){
     String value=(String)p.args[0];
     if("BK_BRIDGE_PROBE".equals(value)){
      Object service=XposedHelpers.callMethod(p.thisObject,"getCanService");
      String error=authorizationError(service);
      if(error!=null){p.setThrowable(new SecurityException(error));return;}
      if(callbackService!=service||callback==null){p.setThrowable(new SecurityException("BK callback missing"));return;}
      p.setThrowable(new IllegalStateException("BK_BRIDGE_PRESENT"));return;
     }
     if(value!=null&&(value.startsWith("BK_INFO:")||value.equals("BK_INFO_TRACE"))){
      Object service=XposedHelpers.callMethod(p.thisObject,"getCanService");
      p.setResult(null);
      synchronized(service){try{
       if(!authorized(service)||callbackService!=service||callback==null||!callback.isBinderAlive())throw new SecurityException("BK client unavailable");
       IBinder target=callback;
       java.util.function.Consumer<String> sink=message->sendTrace(service,target,message);
       if(value.equals("BK_INFO_TRACE"))info.observe(service,sink);
       else info.pulse(service,Integer.parseInt(value.substring(8)),sink);
      }catch(Throwable e){p.setThrowable(new IllegalStateException("INFO: "+e.getMessage()));}}
      return;
     }
     if(!AutoCanLcd.isCommand(value))return;
     Object service=XposedHelpers.callMethod(p.thisObject,"getCanService");
     p.setResult(null);
     synchronized(service){
      try{
       if(!authorized(service)||callbackService!=service||callback==null||!callback.isBinderAlive())
        throw new SecurityException("BK client unavailable");
       if(!lcd.command(service,value))throw new IllegalStateException("LCD original or UART unavailable");
      }catch(Throwable e){p.setThrowable(new IllegalStateException("LCD rejected: "+e.getMessage()));}
     }
    }
   });
  XposedHelpers.findAndHookMethod("com.hcn.autocan.service.CanService$MyBinderData",lp.classLoader,
   "dataCtrlByte",byte[].class,new XC_MethodHook(){
    @Override protected void beforeHookedMethod(MethodHookParam p) throws Throwable {
     Object service=XposedHelpers.callMethod(p.thisObject,"getCanService");
     byte[] body=BkBridge.controlBody((byte[])p.args[0]);
     if(!authorized(service)){
      if(body!=null)log("BK authorization rejected uid="+Binder.getCallingUid());
      if(body!=null)p.setThrowable(new SecurityException("BK client not authorized"));
      return;
     }
     p.setResult(null);
     synchronized(service){
      try{
       if(body==null)throw new IllegalArgumentException("Invalid BK control");
       if(callbackService!=service||callback==null||!callback.isBinderAlive()||!ready(service))
        throw new IllegalStateException("BK profile or callback unavailable: callback="+(callback!=null)+" sameService="+(callbackService==service)+" ready="+ready(service));
       if(body[5]==3)lcd.restore(service);
       if(!Boolean.TRUE.equals(XposedHelpers.callMethod(service,"sendData",body,body.length)))
        throw new IllegalStateException("BK send failed");
      }catch(Throwable e){log("BK control rejected: "+e);p.setThrowable(new IllegalStateException("BK control rejected: "+e));}
     }
    }
   });
  log("Hook installation complete");
  } catch(Throwable e){log("Hook installation failed: "+e);XposedBridge.log(e);throw e;}
 }
}
