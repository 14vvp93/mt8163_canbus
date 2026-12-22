package n12.mazda.canbus;
final class FirmwareVersion {
 static int number(String v){return v!=null&&v.matches("[0-9]\\.[0-9]\\.[0-9]")?Integer.parseInt(v.replace(".","")):-1;}
 static String fromName(String n){return n!=null&&n.matches("Minimal_Trip_[0-9]\\.[0-9]\\.[0-9]\\.upg")?n.substring(13,18):"";}
 static boolean newer(String candidate,String installed){return number(candidate)>=0&&(number(installed)<0||number(candidate)>number(installed));}
}
