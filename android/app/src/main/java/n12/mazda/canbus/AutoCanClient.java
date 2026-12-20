package n12.mazda.canbus;
import android.content.*;
import android.os.*;
import java.util.function.Consumer;

/** Explicit binding; all lifecycle calls on the transport worker. */
public final class AutoCanClient  {
 private static final String SERVICE="com.hcn.autocan.aidl.ICustomDataServices";
 private static final String CALLBACK="com.hcn.autocan.aidl.ICustomDataCallBack";
 private final Context context;
 private final Consumer<byte[]> receiver;
 private final Consumer<Boolean> state;
 private final Handler handler;
 private IBinder remote;
 private boolean bound;
 private ServiceConnection connection;
 private volatile int generation;
 private final java.util.concurrent.atomic.AtomicBoolean pending=new java.util.concurrent.atomic.AtomicBoolean();
 private Binder callback;
 private Binder newCallback(final int epoch){return new Binder(){
  @Override protected boolean onTransact(int code,Parcel data,Parcel reply,int flags)throws RemoteException{
   if(code==INTERFACE_TRANSACTION){if(reply!=null)reply.writeString(CALLBACK);return true;}
   if(code!=2)return super.onTransact(code,data,reply,flags);
   data.enforceInterface(CALLBACK);
   String[] packages=context.getPackageManager().getPackagesForUid(Binder.getCallingUid());
   if(packages==null||!java.util.Arrays.asList(packages).contains("com.hcn.autocan"))return false;
   byte[] raw=data.createByteArray();
   byte[] frame=BkBridge.report(raw,raw==null?0:raw.length);
   if(epoch!=generation)return false;
   if(frame!=null&&pending.compareAndSet(false,true)){
    if(!handler.post(()->{try{if(remote!=null&&epoch==generation)receiver.accept(frame);}finally{pending.set(false);}}))pending.set(false);
   }
   if(reply!=null)reply.writeNoException();
   return true;
  }
 };}
 public AutoCanClient(Context context,Consumer<byte[]> receiver,Consumer<Boolean> state,Handler handler){
  this.handler=handler;this.context=context;this.receiver=receiver;this.state=state;
 }
 public boolean connect(){
  if(bound)return true;
  Intent i=new Intent("com.hcn.autocan.action.DATA_CTRL_SERVICE");
  i.setComponent(new ComponentName("com.hcn.autocan","com.hcn.autocan.service.CanService"));
  ServiceConnection c=new ServiceConnection(){
   public void onServiceConnected(ComponentName n,IBinder b){handler.post(()->{if(connection==this)connected(b);});}
   public void onServiceDisconnected(ComponentName n){handler.post(()->{if(connection==this)close();});}
   public void onBindingDied(ComponentName n){onServiceDisconnected(n);}
   public void onNullBinding(ComponentName n){onServiceDisconnected(n);}
  };
  connection=c;
  try{bound=context.bindService(i,c,Context.BIND_AUTO_CREATE);}catch(RuntimeException e){bound=false;}
  if(!bound)connection=null;
  return bound;
 }
 private void connected(IBinder binder){
  if(!bound)return;
  remote=binder;callback=newCallback(++generation);
  if(!call(3,null,null)){close();return;}
  state.accept(true);
 }
 public boolean send(byte[] frame){return BkBridge.controlBody(frame)!=null&&call(2,frame,null);}
 public boolean showLcd(String text){
  try{BkLcd.body(text);}catch(IllegalArgumentException e){return false;}
  return call(1,null,BkLcd.SET+text);
 }
 public boolean restoreLcd(){return call(1,null,BkLcd.RESTORE);}
 private boolean call(int code,byte[] frame,String value){
  if(remote==null)return false;
  Parcel data=Parcel.obtain(),reply=Parcel.obtain();
  try{
   data.writeInterfaceToken(SERVICE);
   if(code==1)data.writeString(value);else if(code==2)data.writeByteArray(frame);else data.writeStrongBinder(callback);
   if(!remote.transact(code,data,reply,0))return false;
   reply.readException();return true;
  }catch(RemoteException|RuntimeException e){return false;}
  finally{data.recycle();reply.recycle();}
 }
 public void close(){
  if(remote!=null)call(4,null,null);
  remote=null;callback=null;generation++;
  ServiceConnection c=connection;connection=null;
  if(bound){bound=false;try{context.unbindService(c);}catch(IllegalArgumentException ignored){}}
  state.accept(false);
 }
}
