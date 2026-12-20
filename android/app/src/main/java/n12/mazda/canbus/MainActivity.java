package n12.mazda.canbus;
import android.app.Activity;
import android.os.Bundle;
import android.widget.EditText;
import android.widget.TextView;
import java.util.Locale;
public class MainActivity extends Activity {
 @Override public void onCreate(Bundle state){
  super.onCreate(state);setContentView(R.layout.main);
  EditText input=findViewById(R.id.frame);TextView result=findViewById(R.id.result);
  findViewById(R.id.decode).setOnClickListener(v->{
   try{
    String s=input.getText().toString().replaceAll("\\s+","");
    if(s.length()!=34)throw new IllegalArgumentException();
    byte[] b=new byte[17];for(int i=0;i<b.length;i++)b[i]=(byte)Integer.parseInt(s.substring(i*2,i*2+2),16);
    BkProtocol.Report r=BkProtocol.decode(b);StringBuilder hex=new StringBuilder();
    for(byte x:r.data)hex.append(String.format(Locale.ROOT,"%02X ",x&255));
    result.setText(getString(R.string.result,r.slot,r.sequence,r.fresh,hex.toString()));
   }catch(IllegalArgumentException e){result.setText(R.string.invalid);}
  });
 }
}
