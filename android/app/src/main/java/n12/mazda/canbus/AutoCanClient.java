package n12.mazda.canbus;
import android.content.*;
import android.os.*;
import java.util.function.Consumer;

/** Explicit binding; all lifecycle calls on the main thread. */
public final class AutoCanClient implements ServiceConnection {
 private static final String SERVICE="com.hcn.autocan.aidl.ICustomDataServices";
 private static final String CALLBACK="com.hcn.autocan.aidl.ICustomDataCallBack";
 private final Context context;
 private final Consumer<byte[]> receiver;
 private final Consumer<Boolean> state;
 private final Handler handler;
 private IBinder remote;
 private boolean bound;
 private volatile int generation;
 private final java.util.concurrent.atomic.AtomicBoolean pending=new java.util.concurrent.atomic.AtomicBoolean();
 private final Binder callback=new Binder(){
  @Override protected boolean onTransact(int code,Parcel data,Parcel reply,int flags)throws RemoteException{
   if(code==INTERFACE_TRANSACTION){if(reply!=null)reply.writeString(CALLBACK);return true;}
   if(code!=2)return super.onTransact(code,data,reply,flags);
   data.enforceInterface(CALLBACK);
   String[] packages=context.getPackageManager().getPackagesForUid(Binder.getCallingUid());
   if(packages==null||!java.util.Arrays.asList(packages).contains("com.hcn.autocan"))return false;
   byte[] raw=data.createByteArray();
   byte[] frame=BkBridge.report(raw,raw==null?0:raw.length);
   int epoch=generation;
   if(frame!=null&&pending.compareAndSet(false,true)){
    if(!handler.post(()->{try{if(remote!=null&&epoch==generation)receiver.accept(frame);}finally{pending.set(false);}}))pending.set(false);
   }
   if(reply!=null)reply.writeNoException();
   return true;
  }
 };
 public AutoCanClient(Context context,Consumer<byte[]> receiver,Consumer<Boolean> state,Handler handler){
  this.handler=handler;this.context=context;this.receiver=receiver;this.state=state;
 }
 public boolean connect(){
  if(bound)return true;
  Intent i=new Intent("com.hcn.autocan.action.DATA_CTRL_SERVICE");
  i.setComponent(new ComponentName("com.hcn.autocan","com.hcn.autocan.service.CanService"));
  try{bound=context.bindService(i,this,Context.BIND_AUTO_CREATE);}catch(RuntimeException e){bound=false;}
  return bound;
 }
 @Override public void onServiceConnected(ComponentName name,IBinder binder){handler.post(()->connected(binder));}
 private void connected(IBinder binder){
  if(!bound)return;
  remote=binder;generation++;
  if(!call(3,null)){close();return;}
  state.accept(true);
 }
 @Override public void onServiceDisconnected(ComponentName name){handler.post(()->{remote=null;generation++;state.accept(false);});}
 @Override public void onBindingDied(ComponentName name){handler.post(this::close);}
 @Override public void onNullBinding(ComponentName name){handler.post(this::close);}
 public boolean send(byte[] frame){return BkBridge.controlBody(frame)!=null&&call(2,frame);}
 private boolean call(int code,byte[] frame){
  if(remote==null)return false;
  Parcel data=Parcel.obtain(),reply=Parcel.obtain();
  try{
   data.writeInterfaceToken(SERVICE);
   if(code==2)data.writeByteArray(frame);else data.writeStrongBinder(callback);
   if(!remote.transact(code,data,reply,0))return false;
   reply.readException();return true;
  }catch(RemoteException|RuntimeException e){return false;}
  finally{data.recycle();reply.recycle();}
 }
 public void close(){
  if(remote!=null)call(4,null);
  remote=null;generation++;
  if(bound){bound=false;context.unbindService(this);}
  state.accept(false);
 }
}
