package n12.mazda.canbus;
import android.app.*;
import android.content.Intent;
import android.os.*;
public final class N12Service extends Service {
 static volatile boolean running;
 static volatile String journal="No update started";
 static volatile int percent;
 private boolean started;
 private final java.util.concurrent.CountDownLatch acc=new java.util.concurrent.CountDownLatch(1);
 private volatile boolean off;
 private final android.content.BroadcastReceiver receiver=new android.content.BroadcastReceiver(){
  public void onReceive(android.content.Context c,Intent i){
   if(!"android.mcu.device.action.ACC".equals(i.getAction())||i.getExtras()==null)return;
   Object v=i.getExtras().get("AccStatus");if(!(v instanceof Boolean)&&!(v instanceof Number))return;
   boolean on=v instanceof Boolean?(Boolean)v:((Number)v).doubleValue()!=0;
   if(!on)off=true;else if(off)acc.countDown();
   android.util.Log.i("N12Recovery","ACC "+(on?"ON":"OFF")+" at "+SystemClock.elapsedRealtime());
  }
 };
 private long lastReport;
 private String lastStage="";
 private void record(String message,boolean active){
  journal=message;
  android.content.SharedPreferences p=getSharedPreferences("n12_update",MODE_PRIVATE);
  String history=p.getString("history","")+System.currentTimeMillis()+" "+message+"\n";
  if(history.length()>24000)history=history.substring(history.indexOf('\n',history.length()-24000)+1);
  if(!p.edit().putString("history",history).putString("last",message).putBoolean("active",active).commit())throw new IllegalStateException("Journal storage failed");
 }
 static String saved(android.content.Context c){
  android.content.SharedPreferences p=c.getSharedPreferences("n12_update",0);
  return (p.getBoolean("active",false)&&!running?"Interrupted; do not retry blindly\n":"")+p.getString("last","No update started");
 }
 static boolean recovery(android.content.Context c,String sha){
  android.content.SharedPreferences p=c.getSharedPreferences("n12_update",0);
  return p.getBoolean("pending",false)&&sha!=null&&sha.equalsIgnoreCase(p.getString("sha",""));
 }
 static volatile String actual="";
 static String installed(android.content.Context c){return actual.isEmpty()?c.getSharedPreferences("n12_update",0).getString("installed_version",""):actual;}
 static boolean allowed(android.content.Context c,String version,String sha){android.content.SharedPreferences p=c.getSharedPreferences("n12_update",0);return sha!=null&&!sha.equalsIgnoreCase(p.getString("installed_sha",""))&&(FirmwareVersion.number(version)<0||FirmwareVersion.newer(version,installed(c)));}
 static boolean pending(android.content.Context c){return c.getSharedPreferences("n12_update",0).getBoolean("pending",false);}
 static String history(android.content.Context c){return c.getSharedPreferences("n12_update",0).getString("history","No update started");}
 private NotificationManager nm;
 private Notification notification(String text){return new Notification.Builder(this,"n12_update").setSmallIcon(android.R.drawable.stat_sys_download).setContentTitle("Raise N12 firmware").setContentText(text).setOngoing(true).build();}
 @Override public IBinder onBind(Intent i){return null;}
 @Override public int onStartCommand(Intent i,int flags,int id){
  if(started)return START_NOT_STICKY;
  started=true;running=true;nm=getSystemService(NotificationManager.class);nm.createNotificationChannel(new NotificationChannel("n12_update","Firmware update",NotificationManager.IMPORTANCE_LOW));startForeground(112,notification("Preparing"));
  byte[] image=i==null?null:i.getByteArrayExtra("image");String sha=i==null?null:i.getStringExtra("sha");String version=i==null?"":i.getStringExtra("version");boolean resume=i!=null&&i.getBooleanExtra("resume",false);
  boolean armed=i!=null&&i.getBooleanExtra("acc",false),test=armed&&i.getBooleanExtra("test",false);
  if(armed)registerReceiver(receiver,new android.content.IntentFilter("android.mcu.device.action.ACC"),"android.permission.DUMP",null);
  N12Update.Gate gate=armed?()->{record("ARMED: switch ACC OFF then ON",true);if(!acc.await(120,java.util.concurrent.TimeUnit.SECONDS))throw new java.io.IOException("ACC timeout");record("ACC ON received",true);}:null;
  new Thread(()->{PowerManager.WakeLock lock=getSystemService(PowerManager.class).newWakeLock(PowerManager.PARTIAL_WAKE_LOCK,"n12:update");percent=0;try{record("Preparing",true);lock.acquire(600000);if(test){N12Helper.run(this,null,null,true,()->{},(stage,done,total)->record(stage,!stage.startsWith("Verified N12 IAP")),"",false,gate,true);return;}if(image==null||sha==null)throw new java.io.IOException("Missing package");N12Update.verify(image,sha,image.length);if(!armed&&!resume&&!allowed(this,version,sha))throw new java.io.IOException("Same or older firmware");if(armed?pending(this)&&!recovery(this,sha):(resume?!recovery(this,sha):pending(this)))throw new java.io.IOException("Recovery state mismatch");String observed=N12Helper.run(this,image,sha,resume,()->{if(!getSharedPreferences("n12_update",0).edit().putBoolean("pending",true).remove("installed_version").remove("installed_sha").putString("sha",sha).commit())throw new java.io.IOException("Cannot save recovery state");},(stage,done,total)->{percent=total>0?(int)(100L*done/total):0;long now=SystemClock.elapsedRealtime();journal=stage+" "+done+"/"+total;if(!stage.equals(lastStage)||now-lastReport>=1000){lastStage=stage;lastReport=now;record(journal,true);nm.notify(112,notification(journal));}},version,false,gate,false);actual=observed;if(!getSharedPreferences("n12_update",0).edit().putBoolean("pending",false).putString("installed_version",version==null?"":version).putString("installed_sha",sha).commit())throw new java.io.IOException("Cannot clear recovery state");percent=100;record(version!=null&&!version.isEmpty()&&version.equals(observed)?"Firmware version confirmed: "+observed:"Loader reported success; version not confirmed",false);}catch(Exception e){String message="Update failed: "+e.getMessage()+"; do not retry blindly";try{record(message,false);}catch(Exception storage){journal=message+"; journal storage failed";}}finally{if(armed)unregisterReceiver(receiver);if(lock.isHeld())lock.release();stopForeground(true);stopSelf();running=false;}},"N12 update").start();return START_NOT_STICKY;
 }
}
