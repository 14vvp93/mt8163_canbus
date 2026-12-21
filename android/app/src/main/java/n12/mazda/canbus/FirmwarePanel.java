package n12.mazda.canbus;
import android.app.Activity;
import android.widget.*;
import android.graphics.Color;
import android.view.View;
final class FirmwarePanel {
 FirmwarePanel(Activity a,LinearLayout root){
  root.setPadding(12,12,12,12);
  TextView title=new TextView(a);title.setText("Raise RZ-MZD05 · N12");title.setTextSize(22);title.setTextColor(0xff91bdff);root.addView(title);
  TextView status=new TextView(a);status.setText("Firmware updater — bench preparation");status.setTextColor(Color.WHITE);root.addView(status);
  ProgressBar progress=new ProgressBar(a,null,android.R.attr.progressBarStyleHorizontal);progress.setMax(100);progress.setProgress(0);root.addView(progress,new LinearLayout.LayoutParams(-1,24));
  TextView log=new TextView(a);log.setText("UART: not opened\nPackage: not selected\nSHA-256: pending\nBootloader: not checked");log.setTextColor(0xffc2cbd7);log.setTypeface(android.graphics.Typeface.MONOSPACE);root.addView(log);
  Button update=new Button(a);update.setText("UPDATE — NOT ENABLED");update.setEnabled(false);root.addView(update);
  TextView warning=new TextView(a);warning.setText("Hardware writes remain disabled until transport validation.");warning.setTextColor(0xffe9b85e);root.addView(warning);
 }
}
