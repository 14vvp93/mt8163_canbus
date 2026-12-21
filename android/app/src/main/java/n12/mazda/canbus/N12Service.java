package n12.mazda.canbus;
import android.app.*;
import android.content.Intent;
import android.os.*;
public final class N12Service extends Service {
 static volatile boolean running;
 static volatile String journal="No update started";
 static volatile int percent;
 private boolean started;
 private void record(String message,boolean active){
  journal=message;
  getSharedPreferences("n12_update",MODE_PRIVATE).edit().putString("last",message).putBoolean("active",active).commit();
 }
 static String saved(android.content.Context c){
  android.content.SharedPreferences p=c.getSharedPreferences("n12_update",0);
  return (p.getBoolean("active",false)&&!running?"Interrupted; do not retry blindly\n":"")+p.getString("last","No update started");
 }
 private NotificationManager nm;
 private Notification notification(String text){return new Notification.Builder(this,"n12_update").setSmallIcon(android.R.drawable.stat_sys_download).setContentTitle("Raise N12 firmware").setContentText(text).setOngoing(true).build();}
 @Override public IBinder onBind(Intent i){return null;}
 @Override public int onStartCommand(Intent i,int flags,int id){
  if(started)return START_NOT_STICKY;
  started=true;running=true;nm=getSystemService(NotificationManager.class);nm.createNotificationChannel(new NotificationChannel("n12_update","Firmware update",NotificationManager.IMPORTANCE_LOW));startForeground(112,notification("Preparing"));
  byte[] image=i==null?null:i.getByteArrayExtra("image");String sha=i==null?null:i.getStringExtra("sha");
  new Thread(()->{PowerManager.WakeLock lock=getSystemService(PowerManager.class).newWakeLock(PowerManager.PARTIAL_WAKE_LOCK,"n12:update");percent=0;record("Preparing",true);try{lock.acquire(600000);if(image==null||sha==null)throw new java.io.IOException("Missing package");N12Update.verify(image,sha,image.length);N12Helper.run(this,image,sha,(stage,done,total)->{percent=total>0?(int)(100L*done/total):0;record(stage+" "+done+"/"+total,true);nm.notify(112,notification(journal));});percent=100;record("Loader reported success; physical readback unavailable",false);}catch(Exception e){record("Update failed: "+e.getMessage()+"; do not retry blindly",false);}finally{if(lock.isHeld())lock.release();running=false;stopForeground(true);stopSelf();}},"N12 update").start();return START_NOT_STICKY;
 }
}
