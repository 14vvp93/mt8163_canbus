package n12.mazda.canbus;
import android.app.Activity;
import android.os.Bundle;
import android.os.SystemClock;
import android.widget.*;
import java.util.Locale;
public class MainActivity extends Activity {
 private final BkVehicleState offline=new BkVehicleState();
 private final BkStream stream=new BkStream();
 private final android.os.Handler handler=new android.os.Handler(android.os.Looper.getMainLooper());
 private TextView table,log;
 private AutoCanClient client;
 private BkSession session;
 private volatile boolean live;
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
 private final Runnable refresh=new Runnable(){public void run(){long now=SystemClock.elapsedRealtime();if(live){io.removeCallbacks(tick);io.post(tick);if(now-connectAt>=3000&&(snapshotAt==0||now-snapshotAt>=3000))disconnect();}render();handler.postDelayed(this,500);}};
 private final Runnable tick=()->{
  if(!live)return;
  int generation=epoch;
  long now=SystemClock.elapsedRealtime();
  if(!session.isActive()){lcdReady=false;return;}
  session.tick(now);lcdReady=session.hasContact(now);
  if(!session.isActive()){int e=generation;handler.post(()->{if(e==epoch)disconnect();});return;}
  StringBuilder out=new StringBuilder();
  for(int i=0;i<9;i++){BkProtocol.Report r=session.get(i,now);out.append(BkVehicleState.id(i)).append("   ").append(r==null?"—":hex(r.data)).append('\n');}
  if(live&&generation==epoch){liveTable=out.toString();liveDiagnostics=session.diagnostics();snapshotAt=now;}
 };
 @Override public void onCreate(Bundle state){
  super.onCreate(state);setContentView(R.layout.main);ioThread.start();io=new android.os.Handler(ioThread.getLooper());
  EditText input=findViewById(R.id.frame);table=findViewById(R.id.result);log=findViewById(R.id.log);
  connect=findViewById(R.id.connect);
  EditText lcdText=findViewById(R.id.lcd_text);
  lcdShow=findViewById(R.id.lcd_show);lcdRestore=findViewById(R.id.lcd_restore);
  lcdShow.setOnClickListener(v->lcdRequest(lcdText.getText().toString(),false));
  lcdRestore.setOnClickListener(v->lcdRequest(null,true));
  updateLcd();
  client=new AutoCanClient(this,b->{if(live)session.accept(b,SystemClock.elapsedRealtime());},ready->{
   if(!live)return;
   if(!ready||!session.start(SystemClock.elapsedRealtime())){int e=epoch;handler.post(()->{if(e==epoch)disconnect();});}
  },io);
  session=new BkSession(client::send);
  connect.setOnClickListener(v->{if(live){disconnect();return;}live=true;int e=++epoch;connectAt=SystemClock.elapsedRealtime();connect.setText(R.string.disconnect);io.post(()->{if(e==epoch&&!client.connect())handler.post(()->{if(e==epoch)disconnect();});});});
  findViewById(R.id.decode).setOnClickListener(v->{
   if(live)return;
   try{
    String s=input.getText().toString().replaceAll("\\s+","");
    if(s.isEmpty()||s.length()%2!=0||s.length()>8192)throw new IllegalArgumentException();
    byte[] b=new byte[s.length()/2];for(int i=0;i<b.length;i++)b[i]=(byte)Integer.parseInt(s.substring(i*2,i*2+2),16);
    stream.accept(b,r->{offline.accept(r,SystemClock.elapsedRealtime());append("RX "+BkVehicleState.id(r.slot)+" #"+r.sequence+" "+hex(r.data));});
    render();
   }catch(IllegalArgumentException e){append(getString(R.string.invalid));}
  });
  findViewById(R.id.clear).setOnClickListener(v->{offline.reset();stream.reset();stream.clearDiagnostics();history.setLength(0);log.setText("");render();});
  findViewById(R.id.export).setOnClickListener(v->{android.content.Intent i=new android.content.Intent(android.content.Intent.ACTION_SEND);i.setType("text/plain");i.putExtra(android.content.Intent.EXTRA_TEXT,history.toString()+"\n"+(live?liveDiagnostics:offline.diagnostics()+" rejectedFrames="+stream.rejected()));startActivity(android.content.Intent.createChooser(i,getString(R.string.export)));});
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
 private void disconnect(){if(!live)return;live=false;++epoch;liveTable="";snapshotAt=0;liveDiagnostics="";lcdReady=false;lcdBusy=false;io.removeCallbacks(tick);io.post(()->{session.stop();client.close();});offline.disconnect();stream.reset();connect.setText(R.string.connect);render();}
 private static String hex(byte[] data){StringBuilder s=new StringBuilder();for(byte b:data)s.append(String.format(Locale.ROOT,"%02X ",b&255));return s.toString();}
 private void append(String s){history.append(s).append('\n');if(history.length()>8192)history.delete(0,history.length()-8192);log.setText(history);}
 private void render(){updateLcd();if(live){table.setText(liveTable+"\n"+liveDiagnostics);return;}StringBuilder s=new StringBuilder();long now=SystemClock.elapsedRealtime();for(int i=0;i<9;i++){BkProtocol.Report r=offline.report(i,now);s.append(BkVehicleState.id(i)).append("   ").append(r!=null?hex(r.data):"—").append('\n');}table.setText(s+"\n"+offline.diagnostics()+" rejectedFrames="+stream.rejected());}
 @Override protected void onStart(){super.onStart();handler.post(refresh);}
 @Override protected void onDestroy(){ioThread.quitSafely();super.onDestroy();}
 @Override protected void onStop(){handler.removeCallbacks(refresh);disconnect();super.onStop();}
}
