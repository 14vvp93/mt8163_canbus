package n12.mazda.canbus;
import android.app.Activity;
import android.os.Bundle;
import android.os.SystemClock;
import android.widget.*;
import java.util.Locale;
public class MainActivity extends Activity {
 private final android.os.Handler handler=new android.os.Handler(android.os.Looper.getMainLooper());
 private TextView table,log,status;
 private final java.util.LinkedHashMap<Integer,byte[]> stockPrevious=new java.util.LinkedHashMap<>();
 private long stockLogAt;
 private final byte[][] previous=new byte[9][];
 private AutoCanClient client;
 private BkSession session;
 private volatile boolean live,stockOnly;
 private final android.os.HandlerThread ioThread=new android.os.HandlerThread("BK transport");
 private android.os.Handler io;
 private volatile String liveTable="";
 private volatile long snapshotAt;
 private volatile String liveDiagnostics="";
 private volatile int epoch;
 private long connectAt;
 private Button connect,lcdShow,lcdRestore;
 private volatile boolean lcdReady;
 private boolean lcdBusy;
 private final StringBuilder history=new StringBuilder();
 private final Runnable refresh=new Runnable(){public void run(){long now=SystemClock.elapsedRealtime();if(live){io.removeCallbacks(tick);io.post(tick);if(!stockOnly&&now-connectAt>=3000&&(snapshotAt==0||now-snapshotAt>=3000)){append("Timeout: no worker snapshot");disconnect();}}render();handler.postDelayed(this,500);}};
 private final Runnable tick=()->{
  if(!live)return;
  int generation=epoch;
  long now=SystemClock.elapsedRealtime();
  if(!session.isActive()){lcdReady=false;return;}
  session.tick(now);lcdReady=session.hasContact(now);
  if(!session.isActive()){int e=generation;handler.post(()->{if(e==epoch){append("BK session lost; stock monitoring continues");stockOnly=true;}});return;}
  StringBuilder out=new StringBuilder(), events=new StringBuilder();
  for(int i=0;i<9;i++){BkProtocol.Report r=session.get(i,now);out.append(row(i,r)); byte[] b=r==null?null:r.data; if(!java.util.Arrays.equals(previous[i],b)){events.append("BK ").append(BkVehicleState.id(i)).append(" ").append(b==null?"no data":hex(b)).append("\n");previous[i]=b;}}
  if(live&&generation==epoch){liveTable=out.toString();liveDiagnostics=session.diagnostics();snapshotAt=now;if(events.length()>0){String changes=events.toString();handler.post(()->{if(live&&generation==epoch)for(String line:changes.trim().split("\\n"))append(line);});}}
 };
 @Override public void onCreate(Bundle state){
  super.onCreate(state);setContentView(R.layout.main);ioThread.start();io=new android.os.Handler(ioThread.getLooper());
  EditText marker=findViewById(R.id.marker);table=findViewById(R.id.result);log=findViewById(R.id.log);
  connect=findViewById(R.id.connect);status=findViewById(R.id.status);
  EditText lcdText=findViewById(R.id.lcd_text);
  lcdShow=findViewById(R.id.lcd_show);lcdRestore=findViewById(R.id.lcd_restore);
  lcdShow.setOnClickListener(v->lcdRequest(lcdText.getText().toString(),false));
  lcdRestore.setOnClickListener(v->lcdRequest(null,true));
  findViewById(R.id.info_test).setOnClickListener(v->{
   if(!live||!lcdReady)return;
   String[] choices={"100 ms","200 ms","500 ms","1000 ms","1500 ms","2000 ms"};
   int[] durations={100,200,500,1000,1500,2000};
   new android.app.AlertDialog.Builder(this).setTitle("INFO TEST").setItems(choices,(d,i)->{
    int e=epoch;io.post(()->{if(!live||e!=epoch)return;boolean ok=client.info(durations[i]);String result=ok?"press sent; release scheduled":client.failure();handler.post(()->{if(e==epoch)append("INFO "+choices[i]+": "+result);});});
   }).show();
  });
  updateLcd();
  client=new AutoCanClient(this,b->{if(live)session.accept(b,SystemClock.elapsedRealtime());},b->{
   if(!live)return;
   long now=SystemClock.elapsedRealtime(); int key=((b[0]&255)<<8)|(b[1]&255);
   if(java.util.Arrays.equals(stockPrevious.get(key),b)||now-stockLogAt<100)return;
   if(stockPrevious.size()>=64&&!stockPrevious.containsKey(key))stockPrevious.clear();
   stockPrevious.put(key,b);stockLogAt=now;int e=epoch;
   handler.post(()->{if(live&&e==epoch)append("STOCK RAW: "+hex(b));});
  },ready->{
   if(!live)return;
   int e=epoch;if(!ready){String error=client.failure();handler.post(()->{if(e==epoch){append("AutoCan binding failed: "+error);disconnect();}});return;}
   if(!session.start(SystemClock.elapsedRealtime())){String error=client.failure();handler.post(()->{if(e==epoch){stockOnly=true;append("BK START failed; stock monitoring continues: "+error);}});}else handler.post(()->{if(e==epoch)append("BK START sent; waiting for reports");});
  },io);
  session=new BkSession(client::send);
  connect.setOnClickListener(v->{if(live){disconnect();return;}stockOnly=false;live=true;append("Connect requested");int e=++epoch;connectAt=SystemClock.elapsedRealtime();connect.setText(R.string.disconnect);io.post(()->{java.util.Arrays.fill(previous,null);stockPrevious.clear();stockLogAt=0;if(e==epoch&&!client.connect())handler.post(()->{if(e==epoch){append("AutoCan bind failed: "+client.failure());disconnect();}});});});
  findViewById(R.id.mark).setOnClickListener(v->{String value=marker.getText().toString().trim();if(!value.isEmpty()){append("MARK: "+value);marker.setText("");}});
  findViewById(R.id.clear).setOnClickListener(v->{history.setLength(0);log.setText("");render();});
  findViewById(R.id.export).setOnClickListener(v->{android.content.Intent i=new android.content.Intent(android.content.Intent.ACTION_SEND);i.setType("text/plain");i.putExtra(android.content.Intent.EXTRA_TEXT,history.toString()+"\n"+liveDiagnostics);startActivity(android.content.Intent.createChooser(i,getString(R.string.export)));});
 }
 private void updateLcd(){boolean enabled=live&&lcdReady&&!lcdBusy;lcdShow.setEnabled(enabled);lcdRestore.setEnabled(enabled);}
 private void lcdRequest(String value,boolean restore){
  if(!live||!lcdReady||lcdBusy)return;
  if(!restore){try{BkLcd.body(value);}catch(IllegalArgumentException e){append(getString(R.string.lcd_invalid));return;}}
  final int e=epoch;lcdBusy=true;updateLcd();
  io.post(()->{
   boolean ok=e==epoch&&live&&session.hasContact(SystemClock.elapsedRealtime())&&(restore?client.restoreLcd():client.showLcd(value));
   handler.post(()->{
    if(e!=epoch)return;
    lcdBusy=false;append(getString(ok?(restore?R.string.lcd_restore_ok:R.string.lcd_show_ok):R.string.lcd_failed));updateLcd();
   });
  });
 }
 private void disconnect(){if(!live)return;append("Disconnected | "+liveDiagnostics);live=false;stockOnly=false;++epoch;liveTable="";snapshotAt=0;liveDiagnostics="";lcdReady=false;lcdBusy=false;io.removeCallbacks(tick);io.post(()->{session.stop();client.close();});connect.setText(R.string.connect);render();}
 private static String row(int i,BkProtocol.Report r){String name;switch(i){case 0:name="Engine RAW";break;case 1:name="Coolant / fuel RAW";break;case 3:name="Doors / body RAW";break;default:name="CAN RAW";}String value=r==null?"—":hex(r.data);if(i==0&&r!=null)value+=" | W0 "+word(r.data,0)+" W1 "+word(r.data,2);if(i==1&&r!=null)value+=" | B0 "+(r.data[0]&255)+" B1 "+(r.data[1]&255)+" B2 "+(r.data[2]&255);if(i==3&&r!=null)value+=" | mask "+Integer.toHexString(r.data[0]&240).toUpperCase(Locale.ROOT);return BkVehicleState.id(i)+"  "+name+"\n  "+value+"\n";}
 private static int word(byte[] b,int i){return ((b[i]&255)<<8)|(b[i+1]&255);}
 private static String hex(byte[] data){StringBuilder s=new StringBuilder();for(byte b:data)s.append(String.valueOf("0123456789ABCDEF".charAt((b&255)>>>4))+ "0123456789ABCDEF".charAt(b&15)+" ");return s.toString();}
 private void append(String s){history.append(android.text.format.DateFormat.format("HH:mm:ss",System.currentTimeMillis())).append(" ").append(s).append('\n');if(history.length()>262144){int cut=history.indexOf("\n",history.length()-262144);if(cut>=0)history.delete(0,cut+1); }log.setText(history.substring(Math.max(0,history.length()-32768)));}
 private void render(){updateLcd();if(stockOnly&&live)status.setText("STOCK ONLY");else status.setText(live?(lcdReady?R.string.connected:R.string.waiting):R.string.not_connected);if(live){table.setText(liveTable+"\n"+liveDiagnostics);return;}StringBuilder s=new StringBuilder();for(int i=0;i<9;i++){BkProtocol.Report r=null;s.append(row(i,r));}table.setText(s);}
 @Override protected void onStart(){super.onStart();handler.post(refresh);}
 @Override protected void onDestroy(){ioThread.quitSafely();super.onDestroy();}
 @Override protected void onStop(){handler.removeCallbacks(refresh);disconnect();super.onStop();}
}
