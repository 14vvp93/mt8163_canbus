package n12.mazda.canbus;
import android.content.Context;
import android.os.Binder;
import android.os.RemoteException;
import de.robv.android.xposed.*;
import de.robv.android.xposed.callbacks.XC_LoadPackage;

/** Only the dedicated client may send validated BK session controls. */
public final class AutoCanHook implements IXposedHookLoadPackage {
 private static final String CLIENT="n12.mazda.canbus";
 @Override public void handleLoadPackage(XC_LoadPackage.LoadPackageParam lp) throws Throwable {
  if(!"com.hcn.autocan".equals(lp.packageName))return;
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
