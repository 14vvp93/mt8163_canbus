package n12.mazda.canbus;
import android.app.Activity;
import android.os.Bundle;
import android.os.SystemClock;
import android.widget.*;
import java.util.Locale;
public class MainActivity extends Activity {
 private final android.os.Handler handler=new android.os.Handler(android.os.Looper.getMainLooper());
 private TextView table,log,status;
 private FirmwarePanel firmwarePanel;
 void prepareFirmware(Runnable ready){disconnect();io.post(()->handler.post(ready));}
 @Override protected void onActivityResult(int request,int result,android.content.Intent data){super.onActivityResult(request,result,data);if(firmwarePanel!=null)firmwarePanel.result(request,result,data);}
 private LinearLayout dashboard;
 private final TextView[][] fields=new TextView[9][];
 private static final String[][] LABELS={{"RPM*","Speed*","Pedal*","W1"},{"Coolant*","Fuel counter","B1"},{"Left indicator*","Right indicator*","Hazard phase*"},{"Front left","Front right*","Rear left*","Rear right*","Hatch*","Handbrake*","Reverse*","High beam*","A/C*","Outside*","Temp channels (raw)*"},{"Ignition*","Key/ACC*","PJCAN ACC candidate"},{"Instant*","Average*","Range*","Avg speed raw","Units raw"},{"Driver belt candidate*","Passenger belt candidate*"},{"Setpoint*","Fan*","AMB select","Fan field raw"},{"HVAC clutch/defrost candidate"}};
 private volatile String[] decoded=new String[9];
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
  if(!session.isActive()){int e=generation;handler.post(()->{if(e==epoch){append("BK session lost; stock monitoring continues");decoded=new String[9];liveTable="BK data unavailable";stockOnly=true;}});return;}
  StringBuilder out=new StringBuilder(), events=new StringBuilder(); String[] next=new String[9];
  for(int i=0;i<9;i++){BkProtocol.Report r=session.get(i,now);out.append(row(i,r)); next[i]=BkDecoded.describe(i,r==null?null:r.data); byte[] b=r==null?null:r.data; if(!java.util.Arrays.equals(previous[i],b)){events.append("BK ").append(BkVehicleState.id(i)).append(" ").append(b==null?"no data":hex(b)+" | "+BkDecoded.describe(i,b).replace("\n"," ")).append("\n");previous[i]=b;}}
  if(live&&generation==epoch){decoded=next;liveTable="* Reference mapping; vehicle calibration pending\n"+out.toString();liveDiagnostics=session.diagnostics();snapshotAt=now;if(events.length()>0){String changes=events.toString();handler.post(()->{if(live&&generation==epoch)for(String line:changes.trim().split("\\n"))append(line);});}}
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
   String[] choices={"Passive trace (10 s; use native INFO if available)","One short INFO (200 ms) + trace"};
   new android.app.AlertDialog.Builder(this).setTitle("INFO DIAGNOSTICS — parked, ignition ON").setItems(choices,(d,i)->{
    int e=epoch;io.post(()->{
     long now=SystemClock.elapsedRealtime();
     if(!live||e!=epoch||!session.hasContact(now))return;
     BkProtocol.Report ignition=session.get(4,now),trip=session.get(5,now);
     String context="285="+(ignition==null?"unavailable":hex(ignition.data))+" 400="+(trip==null?"unavailable":hex(trip.data));
     boolean ok=i==0?client.infoTrace():client.info(200);
     String result=ok?"trace started; await result":client.failure();
     handler.post(()->{if(e==epoch)append("INFO "+choices[i]+": "+result+" | "+context);});
    });
   }).show();
  });
  setupDashboard();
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
  },message->{int e=epoch;handler.post(()->{if(live&&e==epoch){append(message);append("Record observed LCD result with MARK: changed / unchanged");}});},io);
  session=new BkSession(client::send);
  connect.setOnClickListener(v->{if(N12Service.running){append("Firmware update active");return;}if(live){disconnect();return;}stockOnly=false;live=true;append("Connect requested");int e=++epoch;connectAt=SystemClock.elapsedRealtime();connect.setText(R.string.disconnect);io.post(()->{java.util.Arrays.fill(previous,null);stockPrevious.clear();stockLogAt=0;if(e==epoch&&!client.connect())handler.post(()->{if(e==epoch){append("AutoCan bind failed: "+client.failure());disconnect();}});});});
  findViewById(R.id.mark).setOnClickListener(v->{String value=marker.getText().toString().trim();if(!value.isEmpty()){append("MARK: "+value);marker.setText("");}});
  findViewById(R.id.clear).setOnClickListener(v->{history.setLength(0);log.setText("");render();});
  findViewById(R.id.export).setOnClickListener(v->{android.content.Intent i=new android.content.Intent(android.content.Intent.ACTION_SEND);i.setType("text/plain");i.putExtra(android.content.Intent.EXTRA_TEXT,history.toString()+"\n"+liveDiagnostics);startActivity(android.content.Intent.createChooser(i,getString(R.string.export)));});
 }
 private void setupDashboard(){
  dashboard=findViewById(R.id.dashboard);
  LinearLayout left=new LinearLayout(this),right=new LinearLayout(this);
  for(LinearLayout col:new LinearLayout[]{left,right}){col.setOrientation(LinearLayout.VERTICAL);dashboard.addView(col,new LinearLayout.LayoutParams(0,-2,1));col.setPadding(8,0,8,0);}
  section(left,"ENGINE / DRIVE",new int[]{0,1,4},new String[]{"201 · Engine","420 · Coolant / fuel","285 · Ignition"});
  section(left,"TRIP COMPUTER",new int[]{5},new String[]{"400 · Trip"});
  section(right,"BODY",new int[]{3,2,6},new String[]{"433 · Doors / lights","265 · Indicators","460 · Restraint"});
  section(right,"CLIMATE",new int[]{7,8},new String[]{"2A0 · Climate","295 · HVAC"});
  android.view.View panel=findViewById(R.id.diagnostics),scroll=findViewById(R.id.dashboard_scroll);
  LinearLayout firmware=findViewById(R.id.firmware); firmwarePanel=new FirmwarePanel(this,firmware);
  findViewById(R.id.tab_firmware).setOnClickListener(v->{scroll.setVisibility(android.view.View.GONE);panel.setVisibility(android.view.View.GONE);firmware.setVisibility(android.view.View.VISIBLE);});
  findViewById(R.id.tab_data).setOnClickListener(v->{firmware.setVisibility(android.view.View.GONE);scroll.setVisibility(android.view.View.VISIBLE);panel.setVisibility(android.view.View.GONE);});
  findViewById(R.id.tab_diag).setOnClickListener(v->{firmware.setVisibility(android.view.View.GONE);scroll.setVisibility(android.view.View.GONE);panel.setVisibility(android.view.View.VISIBLE);});
 }
 private int dp(int n){return Math.round(n*getResources().getDisplayMetrics().density);}
 private void section(LinearLayout col,String title,int[] slots,String[] labels){
  TextView heading=new TextView(this);heading.setText(title);heading.setTextSize(14);heading.setTextColor(0xff91bdff);heading.setTypeface(null,android.graphics.Typeface.BOLD);heading.setPadding(0,dp(10),0,dp(6));col.addView(heading);
  for(int i=0;i<slots.length;i++){
   int slot=slots[i];LinearLayout card=new LinearLayout(this);card.setOrientation(LinearLayout.VERTICAL);card.setPadding(dp(10),dp(6),dp(10),dp(6));
   android.graphics.drawable.GradientDrawable bg=new android.graphics.drawable.GradientDrawable();bg.setColor(0xff1b222c);bg.setCornerRadius(dp(8));card.setBackground(bg);
   LinearLayout.LayoutParams cp=new LinearLayout.LayoutParams(-1,-2);cp.bottomMargin=dp(6);col.addView(card,cp);
   TextView label=new TextView(this);label.setText(labels[i]);label.setTextSize(12);label.setTextColor(0xffaab8ca);card.addView(label);
   fields[slot]=new TextView[LABELS[slot].length];
   for(int j=0;j<LABELS[slot].length;j++){
    LinearLayout line=new LinearLayout(this);line.setGravity(android.view.Gravity.CENTER_VERTICAL);card.addView(line,new LinearLayout.LayoutParams(-1,dp(26)));
    TextView name=new TextView(this);name.setText(LABELS[slot][j]);name.setTextSize(13);name.setTextColor(0xffc2cbd7);name.setSingleLine(true);name.setEllipsize(android.text.TextUtils.TruncateAt.END);line.addView(name,new LinearLayout.LayoutParams(0,-1,1));name.setGravity(android.view.Gravity.CENTER_VERTICAL);
    TextView value=new TextView(this);value.setText("—");value.setTextSize(14);value.setTextColor(0xffedf3fa);value.setTypeface(android.graphics.Typeface.MONOSPACE);value.setSingleLine(true);value.setEllipsize(android.text.TextUtils.TruncateAt.END);value.setGravity(android.view.Gravity.RIGHT|android.view.Gravity.CENTER_VERTICAL);line.addView(value,new LinearLayout.LayoutParams(0,-1,1));fields[slot][j]=value;
   }
  }
 }
 private void renderFields(String[] data){
  for(int i=0;i<fields.length;i++){
   if(fields[i]==null)continue;
   String raw=live&&!stockOnly?data[i]:null;
   String[] parts=raw==null?new String[0]:raw.replace("\\n  "," | ").split(" \\\\| ");
   for(int j=0;j<fields[i].length;j++){
    String prefix=LABELS[i][j]+" ",value="—";
    for(String part:parts)if(part.startsWith(prefix)){value=part.substring(prefix.length());break;}
    if(!value.contentEquals(fields[i][j].getText()))fields[i][j].setText(value);
   }
  }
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
 private void disconnect(){if(!live)return;append("Disconnected | "+liveDiagnostics);live=false;stockOnly=false;++epoch;liveTable="";decoded=new String[9];snapshotAt=0;liveDiagnostics="";lcdReady=false;lcdBusy=false;io.removeCallbacks(tick);io.post(()->{session.stop();client.close();});connect.setText(R.string.connect);render();}
 private static String row(int i,BkProtocol.Report r){return BkVehicleState.id(i)+"  "+BkDecoded.describe(i,r==null?null:r.data)+"\n  "+(r==null?"—":hex(r.data))+"\n";}
 private static String hex(byte[] data){StringBuilder s=new StringBuilder();for(byte b:data)s.append(String.valueOf("0123456789ABCDEF".charAt((b&255)>>>4))+ "0123456789ABCDEF".charAt(b&15)+" ");return s.toString();}
 private void append(String s){history.append(android.text.format.DateFormat.format("HH:mm:ss",System.currentTimeMillis())).append(" ").append(s).append('\n');if(history.length()>262144){int cut=history.indexOf("\n",history.length()-262144);if(cut>=0)history.delete(0,cut+1); }log.setText(history.substring(Math.max(0,history.length()-32768)));}
 private void render(){if(firmwarePanel!=null)firmwarePanel.renderUpdate();String[] data=decoded;renderFields(data);updateLcd();if(stockOnly&&live)status.setText("STOCK ONLY");else status.setText(live?(lcdReady?R.string.connected:R.string.waiting):R.string.not_connected);if(live){table.setText(liveTable+"\n"+liveDiagnostics);return;}StringBuilder s=new StringBuilder();for(int i=0;i<9;i++){BkProtocol.Report r=null;s.append(row(i,r));}table.setText(s);}
 @Override protected void onStart(){super.onStart();handler.post(refresh);}
 @Override protected void onDestroy(){ioThread.quitSafely();super.onDestroy();}
 @Override protected void onStop(){handler.removeCallbacks(refresh);disconnect();super.onStop();}
}
