package n12.mazda.canbus;
import android.content.*;
import android.os.*;
import java.util.function.Consumer;

/** Explicit binding; all lifecycle calls on the transport worker. */
public final class AutoCanClient  {
 private static final String SERVICE="com.hcn.autocan.aidl.ICustomDataServices";
 private static final String CALLBACK="com.hcn.autocan.aidl.ICustomDataCallBack";
 private final Context context;
 private final Consumer<byte[]> receiver,stockReceiver;
 private final java.util.concurrent.atomic.AtomicBoolean stockPending=new java.util.concurrent.atomic.AtomicBoolean();
 private final Consumer<Boolean> state;
 private final Consumer<String> traceReceiver;
 private final Handler handler;
 private IBinder remote;
 private volatile String failure="";
 public String failure(){return failure;}
 private boolean fail(String message){failure=message;android.util.Log.e("MazdaBK",message);return false;}
 private boolean bound;
 private ServiceConnection connection;
 private volatile int generation;
 private final java.util.concurrent.atomic.AtomicBoolean pending=new java.util.concurrent.atomic.AtomicBoolean();
 private Binder callback;
 private Binder newCallback(final int epoch){return new Binder(){
  @Override protected boolean onTransact(int code,Parcel data,Parcel reply,int flags)throws RemoteException{
   if(code==INTERFACE_TRANSACTION){if(reply!=null)reply.writeString(CALLBACK);return true;}
   if(code!=2&&code!=5&&code!=6)return super.onTransact(code,data,reply,flags);
   data.enforceInterface(CALLBACK);
   String[] packages=context.getPackageManager().getPackagesForUid(Binder.getCallingUid());
   if(packages==null||!java.util.Arrays.asList(packages).contains("com.hcn.autocan"))return false;
   if(code==6){
    String message=data.readString();
    if(message==null||message.length()>16000||epoch!=generation)return false;
    handler.post(()->{if(remote!=null&&epoch==generation)traceReceiver.accept(message);});
    if(reply!=null)reply.writeNoException();return true;
   }
   byte[] raw=data.createByteArray();
   byte[] frame=code==2?BkBridge.report(raw,raw==null?0:raw.length):raw;
   if(code==5&&(frame==null||frame.length<2||frame.length>256))return false;
   java.util.concurrent.atomic.AtomicBoolean gate=code==5?stockPending:pending;
   Consumer<byte[]> sink=code==5?stockReceiver:receiver;
   if(epoch!=generation)return false;
   if(frame!=null&&gate.compareAndSet(false,true)){
    if(!handler.post(()->{try{if(remote!=null&&epoch==generation)sink.accept(frame);}finally{gate.set(false);}}))gate.set(false);
   }
   if(reply!=null)reply.writeNoException();
   return true;
  }
 };}
 public AutoCanClient(Context context,Consumer<byte[]> receiver,Consumer<byte[]> stockReceiver,Consumer<Boolean> state,Consumer<String> traceReceiver,Handler handler){
  this.handler=handler;this.context=context;this.receiver=receiver;this.stockReceiver=stockReceiver;this.state=state;this.traceReceiver=traceReceiver;
 }
 public boolean connect(){
  if(bound)return true;
  failure="";
  Intent i=new Intent("com.hcn.autocan.action.DATA_CTRL_SERVICE");
  i.setComponent(new ComponentName("com.hcn.autocan","com.hcn.autocan.service.CanService"));
  ServiceConnection c=new ServiceConnection(){
   public void onServiceConnected(ComponentName n,IBinder b){handler.post(()->{if(connection==this)connected(b);});}
   public void onServiceDisconnected(ComponentName n){handler.post(()->{if(connection==this)close();});}
   public void onBindingDied(ComponentName n){onServiceDisconnected(n);}
   public void onNullBinding(ComponentName n){onServiceDisconnected(n);}
  };
  connection=c;
  try{bound=context.bindService(i,c,Context.BIND_AUTO_CREATE);}catch(RuntimeException e){bound=fail("bindService: "+e); }
  if(!bound){connection=null;if(failure.isEmpty())fail("bindService returned false");}
  return bound;
 }
 private void connected(IBinder binder){
  if(!bound)return;
  remote=binder;callback=newCallback(++generation);
  try{String descriptor=binder.getInterfaceDescriptor();android.util.Log.i("MazdaBK","Binder connected: "+descriptor);if(!SERVICE.equals(descriptor)){fail("Unexpected Binder: "+descriptor);close();return;}}catch(RemoteException e){fail("Binder descriptor: "+e);close();return;}
  if(!call(3,null,null)){close();return;}
  if(call(1,null,"BK_BRIDGE_PROBE")||!failure.contains("BK_BRIDGE_PRESENT")){fail("Hook probe failed: "+failure);close();return;}
  failure="";state.accept(true);
 }
 public boolean send(byte[] frame){return BkBridge.controlBody(frame)!=null&&call(2,frame,null);}
 public boolean showLcd(String text){
  try{BkLcd.body(text);}catch(IllegalArgumentException e){return false;}
  return call(1,null,BkLcd.SET+text);
 }
 public boolean info(int ms){return call(1,null,"BK_INFO:"+ms);}
 public boolean infoTrace(){return call(1,null,"BK_INFO_TRACE");}
 public boolean restoreLcd(){return call(1,null,BkLcd.RESTORE);}
 private boolean call(int code,byte[] frame,String value){
  if(remote==null)return fail("No Binder for transaction "+code);
  Parcel data=Parcel.obtain(),reply=Parcel.obtain();
  try{
   data.writeInterfaceToken(SERVICE);
   if(code==1)data.writeString(value);else if(code==2)data.writeByteArray(frame);else data.writeStrongBinder(callback);
   if(!remote.transact(code,data,reply,0))return fail("Binder transaction "+code+" returned false");
   reply.readException();return true;
  }catch(RemoteException|RuntimeException e){return fail("Binder transaction "+code+": "+e); }
  finally{data.recycle();reply.recycle();}
 }
 public void close(){
  String prior=failure;
  if(remote!=null)call(4,null,null);
  if(!prior.isEmpty())failure=prior;
  remote=null;callback=null;generation++;
  ServiceConnection c=connection;connection=null;
  if(bound){bound=false;try{context.unbindService(c);}catch(IllegalArgumentException ignored){}}
  state.accept(false);
 }
}
