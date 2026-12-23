package n12.mazda.canbus;
import android.content.Context;
import android.os.Build;
import java.io.*;
import java.util.concurrent.atomic.AtomicBoolean;
final class N12Helper {
 private static final AtomicBoolean busy=new AtomicBoolean();
 static String version(Context context)throws Exception{return run(context,null,null,false,()->{},null,"",true);}
 static void probe(Context context)throws Exception{run(context,null,null,false,()->{},null,"",false);}
 private static String query(N12RootWire wire)throws IOException{
  wire.baud(19200);wire.send("!N12VER?".getBytes(java.nio.charset.StandardCharsets.US_ASCII));
  StringBuilder rx=new StringBuilder();long end=wire.now()+1500;
  while(wire.now()<end){rx.append(new String(wire.receive(),java.nio.charset.StandardCharsets.US_ASCII));java.util.regex.Matcher m=java.util.regex.Pattern.compile("!N12VER=([0-9]\\.[0-9]\\.[0-9])\\n").matcher(rx);if(m.find())return m.group(1);if(rx.length()>4096)rx.delete(0,rx.length()-32);}
  return "";
 }
 private static String accRun(File helper,byte[] image,String sha,BeforeWrite before,N12Update.Progress progress,boolean test)throws Exception{
  long deadline=android.os.SystemClock.elapsedRealtime()+120000;
  boolean[] writing={false};
  while(true){
   try(N12RootWire wire=new N12RootWire(helper.getAbsolutePath())){
    wire.probe();
    progress.report("ARMED: polling IAP; cycle ACC now",0,0);
    new N12Update(wire).run(image,sha,test?0:image.length,true,progress,()->{},test,()->{before.run();writing[0]=true;});
    if(test)return "";
    try{android.os.SystemClock.sleep(1500);return query(wire);}catch(IOException e){return "";}
   }catch(IOException e){
    if(writing[0]||android.os.SystemClock.elapsedRealtime()>=deadline)throw e;
    progress.report("UART reconnect: "+e.getMessage(),0,0);
    android.os.SystemClock.sleep(100);
   }
  }
 }
 interface BeforeWrite{void run()throws IOException;}
 static String run(Context context,byte[] image,String sha,boolean resume,BeforeWrite before,N12Update.Progress progress,String candidate,boolean readVersion)throws Exception{
  return run(context,image,sha,resume,before,progress,candidate,readVersion,null,false);
 }
 static String run(Context context,byte[] image,String sha,boolean resume,BeforeWrite before,N12Update.Progress progress,String candidate,boolean readVersion,N12Update.Gate gate,boolean test)throws Exception{
  if(!busy.compareAndSet(false,true))throw new IOException("Probe already running");
  try{
   String asset=null;for(String abi:Build.SUPPORTED_ABIS){if(abi.equals("armeabi-v7a")){asset="n12_uart_arm";break;}if(abi.equals("arm64-v8a")){asset="n12_uart_arm64";break;}}
   if(asset==null)throw new IOException("Unsupported ABI");
   File helper=new File(context.getFilesDir(),"n12_uart");
   try(InputStream in=context.getAssets().open(asset);FileOutputStream out=new FileOutputStream(helper)){byte[] b=new byte[8192];int n;while((n=in.read(b))!=-1)out.write(b,0,n);}
   if(!helper.setExecutable(true,true))throw new IOException("Cannot make helper executable");
   if(gate!=null){return accRun(helper,image,sha,before,progress,test);}
   try(N12RootWire wire=new N12RootWire(helper.getAbsolutePath())){wire.probe();if(readVersion)return query(wire);if(test){new N12Update(wire).run(null,null,0,true,progress,gate,true,()->{});return "";}if(image!=null){if(gate==null&&!resume&&!N12Service.allowed(context,candidate,sha))throw new IOException("Same or older firmware");N12Update.verify(image,sha,image.length);new N12Update(wire).run(image,sha,image.length,resume,progress,gate,false,()->before.run());try{android.os.SystemClock.sleep(1500);return query(wire);}catch(IOException e){return "";}}return "";}
  }finally{busy.set(false);}
 }
}
