package n12.mazda.canbus;
import android.content.Context;
import android.os.Build;
import java.io.*;
import java.util.concurrent.atomic.AtomicBoolean;
final class N12Helper {
 private static final AtomicBoolean busy=new AtomicBoolean();
 static void probe(Context context)throws Exception{run(context,null,null,false,()->{},null);}
 interface BeforeWrite{void run()throws IOException;}
 static void run(Context context,byte[] image,String sha,boolean resume,BeforeWrite before,N12Update.Progress progress)throws Exception{
  if(!busy.compareAndSet(false,true))throw new IOException("Probe already running");
  try{
   String asset=null;for(String abi:Build.SUPPORTED_ABIS){if(abi.equals("armeabi-v7a")){asset="n12_uart_arm";break;}if(abi.equals("arm64-v8a")){asset="n12_uart_arm64";break;}}
   if(asset==null)throw new IOException("Unsupported ABI");
   File helper=new File(context.getFilesDir(),"n12_uart");
   try(InputStream in=context.getAssets().open(asset);FileOutputStream out=new FileOutputStream(helper)){byte[] b=new byte[8192];int n;while((n=in.read(b))!=-1)out.write(b,0,n);}
   if(!helper.setExecutable(true,true))throw new IOException("Cannot make helper executable");
   try(N12RootWire wire=new N12RootWire(helper.getAbsolutePath())){wire.probe();if(image!=null){before.run();new N12Update(wire).run(image,sha,image.length,resume,progress);}}
  }finally{busy.set(false);}
 }
}
