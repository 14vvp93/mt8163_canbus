package n12.mazda.canbus;
import java.io.*;
import java.net.*;
import java.nio.charset.StandardCharsets;
import org.json.*;
final class FirmwareFeed {
 private static final String REPO="14vvp93/mt8163_canbus";
 static final class Package {
  final byte[] image; final String sha,name,version;
  Package(byte[] i,String s,String n,String v){image=i;sha=s;name=n;version=v;}
 }
 private static byte[] get(String url,int max)throws Exception{
  for(int hop=0;hop<5;hop++){
   URL u=new URL(url);String host=u.getHost();
   if(!u.getProtocol().equals("https")||!(host.equals("api.github.com")||host.equals("github.com")||host.equals("release-assets.githubusercontent.com")||host.equals("objects.githubusercontent.com")))throw new IOException("Untrusted URL");
   HttpURLConnection c=(HttpURLConnection)u.openConnection();c.setInstanceFollowRedirects(false);c.setConnectTimeout(15000);c.setReadTimeout(20000);c.setRequestProperty("User-Agent","Mazda-CANbus");
   try{int code=c.getResponseCode();if(code>=300&&code<400){url=new URL(u,c.getHeaderField("Location")).toString();continue;}if(code!=200)throw new IOException("HTTP "+code);
    try(InputStream in=c.getInputStream();ByteArrayOutputStream out=new ByteArrayOutputStream()){byte[] buf=new byte[4096];int n;while((n=in.read(buf))!=-1){if(out.size()+n>max)throw new IOException("Download too large");out.write(buf,0,n);}return out.toByteArray();}
   }finally{c.disconnect();}
  }throw new IOException("Too many redirects");
 }
 static Package latest()throws Exception{
  JSONArray releases=new JSONArray(new String(get("https://api.github.com/repos/"+REPO+"/releases?per_page=30",524288),StandardCharsets.UTF_8));
  JSONObject best=null;String bestBase=null;int highest=-1;
  for(int i=0;i<releases.length();i++){
   JSONObject r=releases.getJSONObject(i);String tag=r.getString("tag_name");
   if(r.getBoolean("draft")||!r.getBoolean("prerelease")||!tag.matches("firmware-test-[0-9]+-[0-9]+"))continue;
   String base="https://github.com/"+REPO+"/releases/download/"+tag+"/";
   JSONObject m=new JSONObject(new String(get(base+"manifest.json",8192),StandardCharsets.UTF_8));
   if(m.getInt("schema")!=1||!m.getString("target").equals("RZ-MZD05-N12")||!m.getString("channel").equals("test")||!m.getBoolean("ci_passed"))throw new IOException("Incompatible manifest");
   String name=m.getString("name"),sha=m.getString("sha256");int size=m.getInt("size");
   if(name.contains("..")||!name.matches("[A-Za-z0-9_.-]+\\.upg")||!sha.matches("[a-fA-F0-9]{64}")||size<640||size>28800)throw new IOException("Invalid package metadata");
   if(FirmwareVersion.number(m.getString("version"))<0)continue;
   if(!m.getString("version").equals(FirmwareVersion.fromName(name)))throw new IOException("Version filename mismatch");
   int n=FirmwareVersion.number(m.getString("version"));if(n>highest){highest=n;best=m;bestBase=base;}
  }if(best==null)throw new IOException("No published test firmware");String name=best.getString("name"),sha=best.getString("sha256");byte[] image=get(bestBase+name,28800);N12Update.verify(image,sha,best.getInt("size"));return new Package(image,sha,name,best.getString("version"));
 }
}
