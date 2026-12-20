package n12.mazda.canbus;
import android.content.Context;
import android.os.Binder;
import android.os.IBinder;
import android.os.Parcel;
import android.os.Handler;
import android.os.Looper;
import java.util.concurrent.atomic.AtomicBoolean;
import android.os.RemoteException;
import de.robv.android.xposed.*;
import de.robv.android.xposed.callbacks.XC_LoadPackage;

/** Only the dedicated client may send validated BK session controls. */
public final class AutoCanHook implements IXposedHookLoadPackage {
 private static final String CLIENT="n12.mazda.canbus";
 private volatile IBinder callback;
 private final AtomicBoolean pending=new AtomicBoolean();
 private boolean authorized(Object service){
  String[] packages=((Context)service).getPackageManager().getPackagesForUid(Binder.getCallingUid());
  return packages!=null&&packages.length==1&&CLIENT.equals(packages[0]);
 }
 private boolean ready(Object service){
  Object manager=XposedHelpers.callMethod(service,"getPacketManager");
  Object decoder=XposedHelpers.getObjectField(service,"mBaseDecorder");
  return manager!=null&&decoder!=null&&decoder.getClass().getName().equals("com.hcn.autocan.raise.Mazda.Mazda_RaiseDataDecorder")
   &&((Number)XposedHelpers.callMethod(manager,"getPacketType")).intValue()==3
   &&!XposedHelpers.getBooleanField(service,"is_updating_can_box");
 }
 @Override public void handleLoadPackage(XC_LoadPackage.LoadPackageParam lp) throws Throwable {
  if(!"com.hcn.autocan".equals(lp.packageName))return;
  Class<?> cb=XposedHelpers.findClass("com.hcn.autocan.aidl.ICustomDataCallBack",lp.classLoader);
  for(String method:new String[]{"registerDataCallBack","unRegisterDataCallBack"}){
   XposedHelpers.findAndHookMethod("com.hcn.autocan.service.CanService$MyBinderData",lp.classLoader,method,cb,new XC_MethodHook(){
    @Override protected void beforeHookedMethod(MethodHookParam p){
     Object service=XposedHelpers.callMethod(p.thisObject,"getCanService");
     if(!authorized(service))return;
     p.setResult(null);
     if(p.args[0]==null)return;
     IBinder b=(IBinder)XposedHelpers.callMethod(p.args[0],"asBinder");
     if(method.equals("registerDataCallBack"))callback=b;
     else if(b.equals(callback))callback=null;
    }
   });
  }
  Handler handler=new Handler(Looper.getMainLooper());
  XposedHelpers.findAndHookMethod("com.hcn.autocan.service.CanService",lp.classLoader,"onUnpackData",int.class,byte.class,byte[].class,int.class,new XC_MethodHook(){
   @Override protected void beforeHookedMethod(MethodHookParam p){
    try{
     IBinder b=callback;
     if(b==null||!b.isBinderAlive()||(Integer)p.args[0]!=0||!ready(p.thisObject))return;
     byte[] frame=BkBridge.report((byte[])p.args[2],(Integer)p.args[3]);
     if(frame==null||!pending.compareAndSet(false,true))return;
     if(!handler.post(()->{
      try{
       if(callback!=b||!ready(p.thisObject))return;
       Parcel data=Parcel.obtain();
       try{
        data.writeInterfaceToken("com.hcn.autocan.aidl.ICustomDataCallBack");
        data.writeByteArray(frame);
        if(!b.transact(2,data,null,IBinder.FLAG_ONEWAY)&&callback==b)callback=null;
       }finally{data.recycle();}
      }catch(Throwable e){if(callback==b)callback=null;}
      finally{pending.set(false);}
     }))pending.set(false);
    }catch(Throwable ignored){}
   }
  });
  XposedHelpers.findAndHookMethod("com.hcn.autocan.service.CanService$MyBinderData",lp.classLoader,
   "dataCtrlByte",byte[].class,new XC_MethodHook(){
    @Override protected void beforeHookedMethod(MethodHookParam p) throws Throwable {
     Object service=XposedHelpers.callMethod(p.thisObject,"getCanService");
     Context context=(Context)service;
     String[] packages=context.getPackageManager().getPackagesForUid(Binder.getCallingUid());
     if(packages==null||packages.length!=1||!CLIENT.equals(packages[0]))return;
     p.setResult(null);
     try {
      byte[] body=BkBridge.controlBody((byte[])p.args[0]);
      if(body==null)throw new RemoteException("Invalid BK control");
      Object manager=XposedHelpers.callMethod(service,"getPacketManager");
      Object decoder=XposedHelpers.getObjectField(service,"mBaseDecorder");
      if(manager==null||decoder==null||!decoder.getClass().getName().equals("com.hcn.autocan.raise.Mazda.Mazda_RaiseDataDecorder")
       ||((Number)XposedHelpers.callMethod(manager,"getPacketType")).intValue()!=3
       ||XposedHelpers.getBooleanField(service,"is_updating_can_box"))
       throw new RemoteException("BK profile unavailable");
      if(!Boolean.TRUE.equals(XposedHelpers.callMethod(service,"sendData",body,body.length)))
       throw new RemoteException("BK send failed");
     }catch(Throwable e){p.setThrowable(new RemoteException("BK control rejected: "+e.getClass().getSimpleName()));}
    }
   });
 }
}
