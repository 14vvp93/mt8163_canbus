package n12.mazda.canbus;
import android.app.Activity;
import android.content.Intent;
import android.net.Uri;
import android.widget.*;
import java.io.*;
import java.nio.charset.StandardCharsets;
final class FirmwarePanel {
 private final Activity a;
 private final TextView status;
 private final Button check,update;
 private boolean verified, downloading, readingVersion;
 private final Button online;
 private final ProgressBar progress;
 private final TextView liveStatus;
 void renderUpdate(){progress.setProgress(N12Service.percent);liveStatus.setText(N12Service.running?N12Service.journal:N12Service.saved(a));update.setEnabled(ready());update.setText(N12Service.pending(a)?"RECOVERY (BENCH)":"UPDATE (BENCH)");}
 private boolean ready(){return verified&&!downloading&&!readingVersion&&!N12Service.running&&image!=null&&allowed();}
 private byte[] image;
 private String sha,filename,shaName,version="";
 private boolean allowed(){return sha!=null&&(N12Service.pending(a)?N12Service.recovery(a,sha):N12Service.allowed(a,version,sha));}
 FirmwarePanel(Activity a,LinearLayout root){
  this.a=a; ScrollView scroll=new ScrollView(a); root.addView(scroll,new LinearLayout.LayoutParams(-1,-1)); LinearLayout body=new LinearLayout(a);body.setOrientation(LinearLayout.VERTICAL);scroll.addView(body);root=body;root.setPadding(12,12,12,12);
  TextView title=new TextView(a);title.setText("Raise RZ-MZD05 · N12");title.setTextSize(22);title.setTextColor(0xff91bdff);root.addView(title);
  online=new Button(a);online.setText("CHECK GITHUB (TEST FIRMWARE)");root.addView(online);online.setOnClickListener(v->download());
  Button upg=new Button(a);upg.setText("SELECT UPG");root.addView(upg);upg.setOnClickListener(v->pick(901));
  Button digest=new Button(a);digest.setText("SELECT SHA-256");root.addView(digest);digest.setOnClickListener(v->pick(902));
  check=new Button(a);check.setText("VERIFY PACKAGE");root.addView(check);check.setEnabled(false);check.setOnClickListener(v->verify());
  progress=new ProgressBar(a,null,android.R.attr.progressBarStyleHorizontal);progress.setMax(100);root.addView(progress,new LinearLayout.LayoutParams(-1,24));
  status=new TextView(a);status.setTextColor(0xffc2cbd7);root.addView(status);status.setText("Select UPG and SHA-256");
  Button readVersion=new Button(a);readVersion.setText("READ DEVICE VERSION");root.addView(readVersion);readVersion.setOnClickListener(v->{if(N12Service.running||downloading||readingVersion)return;readingVersion=true;renderUpdate();readVersion.setEnabled(false);N12Service.actual="";new Thread(()->{String actual="";try{actual=N12Helper.version(a.getApplicationContext());}catch(Exception e){}final String found=actual;a.runOnUiThread(()->{N12Service.actual=found;readingVersion=false;readVersion.setEnabled(true);if(image!=null&&sha!=null)verify();else status.setText("Device version: "+(found.isEmpty()?"Unknown":found));renderUpdate();});},"Version query").start();});
  Button probe=new Button(a);probe.setText("TEST UART (NO WRITE)");root.addView(probe);
  probe.setOnClickListener(v->{probe.setEnabled(false);status.append("\nChecking root and UART ownership...");
   new Thread(()->{String result;try{N12Helper.probe(a.getApplicationContext());result="UART exclusive open OK; closed without writes";}catch(Exception e){result="UART test failed: "+e.getMessage();}final String message=result;a.runOnUiThread(()->{status.append("\n"+message);probe.setEnabled(true);});},"N12 probe").start();
  });
  update=new Button(a);update.setText("UPDATE (BENCH)");update.setEnabled(false);root.addView(update);update.setOnClickListener(v->confirm());
  Button accTest=new Button(a);accTest.setText("ACC TEST");root.addView(accTest);accTest.setOnClickListener(v->arm(true));
  Button accFlash=new Button(a);accFlash.setText("ACC FLASH");root.addView(accFlash);accFlash.setOnClickListener(v->arm(false));
  liveStatus=new TextView(a);liveStatus.setTextColor(0xffc2cbd7);root.addView(liveStatus);renderUpdate();
  Button journal=new Button(a);journal.setText("UPDATE JOURNAL");root.addView(journal);journal.setOnClickListener(v->new android.app.AlertDialog.Builder(a).setTitle("Update journal").setMessage(N12Service.history(a)).setPositiveButton("Close",null).show());
 }
 private void arm(boolean test){
  if(N12Service.running||downloading||readingVersion||(!test&&(!verified||image==null)))return;
  if(!test&&N12Service.pending(a)&&!N12Service.recovery(a,sha)){status.setText("Select pending recovery package");return;}
  new android.app.AlertDialog.Builder(a).setTitle(test?"ACC test":"ACC recovery flash").setMessage("Parked only. Stable power. Arm, wait for ARMED, then ACC OFF and ON once. Do not switch ACC off during writing.").setNegativeButton("Cancel",null).setPositiveButton("Arm",(d,w)->{
   if(N12Service.running)return;N12Service.running=true;renderUpdate();
   Intent i=new Intent(a,N12Service.class);i.putExtra("acc",true);i.putExtra("test",test);
   if(!test){i.putExtra("image",image.clone());i.putExtra("sha",sha);i.putExtra("version",version);}
   ((MainActivity)a).prepareFirmware(()->{try{a.startForegroundService(i);}catch(Exception e){N12Service.running=false;status.setText(e.toString());}});
  }).show();
 }
 private void confirm(){if(!ready())return;final byte[] selected=image.clone();final String digest=sha, selectedVersion=version;boolean resume=N12Service.pending(a);if(resume&&!N12Service.recovery(a,sha))return;new android.app.AlertDialog.Builder(a).setTitle(resume?"Recover interrupted update":"Bench firmware update").setMessage("Experimental. Stable power required. Stop AutoCan if UART is busy. Do not switch off ACC. Recovery is not guaranteed.").setNegativeButton("Cancel",null).setPositiveButton("Start",(d,w)->{if(!ready()||!digest.equals(sha)||!selectedVersion.equals(version)||resume!=N12Service.pending(a))return;N12Service.running=true;renderUpdate();((MainActivity)a).prepareFirmware(()->{try{Intent i=new Intent(a,N12Service.class);i.putExtra("image",selected);i.putExtra("sha",digest);i.putExtra("version",selectedVersion);i.putExtra("resume",resume);a.startForegroundService(i);status.setText("Update started. Use UPDATE JOURNAL.");}catch(Exception e){N12Service.running=false;status.setText(e.toString());}});}).show();}
 private void pick(int request){if(downloading||readingVersion||N12Service.running)return;Intent i=new Intent(Intent.ACTION_OPEN_DOCUMENT);i.setType("*/*");i.addCategory(Intent.CATEGORY_OPENABLE);a.startActivityForResult(i,request);}
 private byte[] read(Uri uri,int max)throws IOException{
  try(InputStream in=a.getContentResolver().openInputStream(uri);ByteArrayOutputStream out=new ByteArrayOutputStream()){
   if(in==null)throw new IOException("Cannot open file");byte[] buf=new byte[4096];int n;while((n=in.read(buf))!=-1){if(out.size()+n>max)throw new IOException("File too large");out.write(buf,0,n);}return out.toByteArray();
  }
 }
 private String name(Uri uri)throws IOException{
  try(android.database.Cursor c=a.getContentResolver().query(uri,new String[]{android.provider.OpenableColumns.DISPLAY_NAME},null,null,null)){if(c!=null&&c.moveToFirst())return c.getString(0);}throw new IOException("File name unavailable");
 }
 void result(int request,int result,Intent data){
  if(downloading||readingVersion||N12Service.running)return;
  if(request!=901&&request!=902||result!=Activity.RESULT_OK||data==null||data.getData()==null)return;
  try{Uri uri=data.getData();if(request==901){image=null;filename=null;String n=name(uri);image=read(uri,32768);filename=n;}else{sha=null;shaName=null;String[] parts=new String(read(uri,1024),StandardCharsets.US_ASCII).trim().split("\\s+",2);if(parts.length!=2||!parts[0].matches("[0-9a-fA-F]{64}"))throw new IOException("Invalid SHA manifest");sha=parts[0];shaName=parts[1].replaceFirst("^\\*","");}refresh();}catch(Exception e){refresh();status.append("\nError: "+e.getMessage());}
 }
 private void download(){
  if(downloading||readingVersion||N12Service.running)return;downloading=true;image=null;sha=null;filename=shaName=null;verified=false;online.setEnabled(false);check.setEnabled(false);renderUpdate();status.setText("Checking GitHub test channel...");
  new Thread(()->{try{FirmwareFeed.Package pkg=FirmwareFeed.latest();a.runOnUiThread(()->{image=pkg.image;sha=pkg.sha;filename=shaName=pkg.name;downloading=false;online.setEnabled(true);refresh();verify();status.append("\n"+pkg.version+" · CI passed · physical test unconfirmed");});}catch(Exception e){a.runOnUiThread(()->{downloading=false;online.setEnabled(true);image=null;sha=null;filename=shaName=null;refresh();status.append("\nGitHub: "+e.getMessage());});}},"Firmware download").start();
 }
 private void refresh(){verified=false;update.setEnabled(false);check.setEnabled(image!=null&&sha!=null);status.setText("UPG: "+(filename==null?"—":filename)+"\nSHA: "+(shaName==null?"—":shaName)+"\nVerification: pending\nUART: closed");}
 private void verify(){if(downloading||readingVersion||N12Service.running)return;version=FirmwareVersion.fromName(filename);verified=false;update.setEnabled(false);try{if(image==null||sha==null||filename==null)throw new IOException("Missing package or SHA-256");N12Update.verify(image,sha,image.length);verified=true;renderUpdate();status.setText("UPG: "+filename+"\nSize: "+image.length+" bytes\nSHA-256: MATCH\nUART: closed (no writes)"+ "\nDevice / last recorded version: "+(N12Service.installed(a).isEmpty()?"Unknown":N12Service.installed(a))+"\n"+(allowed()?"Update available / version unconfirmed":"Same or older firmware blocked"));}catch(Exception e){status.setText("Verification failed: "+e.getMessage());}}
}
