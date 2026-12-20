package n12.mazda.canbus;
import android.app.Activity;
import android.os.Bundle;
import android.os.SystemClock;
import android.widget.*;
import java.util.Locale;
public class MainActivity extends Activity {
 private static final String[] IDS={"201","420","265","433","285","400","460","2A0","295"};
 private final BkProtocol.Report[] groups=new BkProtocol.Report[9];
 private final long[] times=new long[9];
 private final BkStream stream=new BkStream();
 private final android.os.Handler handler=new android.os.Handler(android.os.Looper.getMainLooper());
 private TextView table,log;
 private AutoCanClient client;
 private BkSession session;
 private boolean live;
 private long connectAt;
 private Button connect;
 private final StringBuilder history=new StringBuilder();
 private final Runnable refresh=new Runnable(){public void run(){long now=SystemClock.elapsedRealtime();if(live){if(session.isActive()){session.tick(now);if(!session.isActive())disconnect();}else if(now-connectAt>=3000)disconnect();}render();handler.postDelayed(this,500);}};
 @Override public void onCreate(Bundle state){
  super.onCreate(state);setContentView(R.layout.main);
  EditText input=findViewById(R.id.frame);table=findViewById(R.id.result);log=findViewById(R.id.log);
  connect=findViewById(R.id.connect);
  client=new AutoCanClient(this,b->{if(live){session.accept(b,SystemClock.elapsedRealtime());}},ready->{
   if(!live)return;
   if(!ready||!session.start(SystemClock.elapsedRealtime()))disconnect();
  });
  session=new BkSession(client::send);
  connect.setOnClickListener(v->{if(live){disconnect();return;}live=true;connectAt=SystemClock.elapsedRealtime();connect.setText(R.string.disconnect);if(!client.connect())disconnect();});
  findViewById(R.id.decode).setOnClickListener(v->{
   if(live)return;
   try{
    String s=input.getText().toString().replaceAll("\\s+","");
    if(s.isEmpty()||s.length()%2!=0||s.length()>8192)throw new IllegalArgumentException();
    byte[] b=new byte[s.length()/2];for(int i=0;i<b.length;i++)b[i]=(byte)Integer.parseInt(s.substring(i*2,i*2+2),16);
    stream.accept(b,r->{groups[r.slot]=r;times[r.slot]=SystemClock.elapsedRealtime();append("RX "+IDS[r.slot]+" #"+r.sequence+" "+hex(r.data));});
    render();
   }catch(IllegalArgumentException e){append(getString(R.string.invalid));}
  });
  findViewById(R.id.clear).setOnClickListener(v->{java.util.Arrays.fill(groups,null);stream.reset();history.setLength(0);log.setText("");render();});
  findViewById(R.id.export).setOnClickListener(v->{android.content.Intent i=new android.content.Intent(android.content.Intent.ACTION_SEND);i.setType("text/plain");i.putExtra(android.content.Intent.EXTRA_TEXT,history.toString());startActivity(android.content.Intent.createChooser(i,getString(R.string.export)));});
 }
 private void disconnect(){if(!live)return;live=false;session.stop();client.close();java.util.Arrays.fill(groups,null);stream.reset();connect.setText(R.string.connect);render();}
 private static String hex(byte[] data){StringBuilder s=new StringBuilder();for(byte b:data)s.append(String.format(Locale.ROOT,"%02X ",b&255));return s.toString();}
 private void append(String s){history.append(s).append('\n');if(history.length()>8192)history.delete(0,history.length()-8192);log.setText(history);}
 private void render(){StringBuilder s=new StringBuilder();long now=SystemClock.elapsedRealtime();for(int i=0;i<9;i++){BkProtocol.Report r=live?session.get(i,now):groups[i];s.append(IDS[i]).append("   ").append(r!=null&&r.fresh&&(live||now-times[i]<3000)?hex(r.data):"—").append('\n');}table.setText(s);}
 @Override protected void onStart(){super.onStart();handler.post(refresh);}
 @Override protected void onStop(){handler.removeCallbacks(refresh);disconnect();super.onStop();}
}
