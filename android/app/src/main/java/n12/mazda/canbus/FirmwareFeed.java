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
   if(!u.getProtocol().equals("https")||!(host.equals("api.github.com")||host.equals("github.com")||host.equals("release-assets.githubusercontent.com")||host.equals("objects.githubusercontent.com")||host.equals("nightly.link")||host.endsWith(".blob.core.windows.net")||host.equals("actions.githubusercontent.com")))throw new IOException("Untrusted URL");
   HttpURLConnection c=(HttpURLConnection)u.openConnection();c.setInstanceFollowRedirects(false);c.setConnectTimeout(15000);c.setReadTimeout(20000);c.setRequestProperty("User-Agent","Mazda-CANbus");
   try{int code=c.getResponseCode();if(code>=300&&code<400){url=new URL(u,c.getHeaderField("Location")).toString();continue;}if(code!=200)throw new IOException("HTTP "+code);
    try(InputStream in=c.getInputStream();ByteArrayOutputStream out=new ByteArrayOutputStream()){byte[] buf=new byte[4096];int n;while((n=in.read(buf))!=-1){if(out.size()+n>max)throw new IOException("Download too large");out.write(buf,0,n);}return out.toByteArray();}
   }finally{c.disconnect();}
  }throw new IOException("Too many redirects");
 }
 static Package latest()throws Exception{
  String api="https://api.github.com/repos/"+REPO+"/actions/";
  JSONArray runs=new JSONObject(new String(get(api+"workflows/minimal-trip.yml/runs?branch=main&status=success&per_page=20",524288),StandardCharsets.UTF_8)).getJSONArray("workflow_runs");
  for(int i=0;i<runs.length();i++){
   long run=runs.getJSONObject(i).getLong("id");
   JSONArray artifacts=new JSONObject(new String(get(api+"runs/"+run+"/artifacts?per_page=100",262144),StandardCharsets.UTF_8)).getJSONArray("artifacts");
   for(int j=0;j<artifacts.length();j++){
    JSONObject a=artifacts.getJSONObject(j);String name=a.getString("name");
    if(a.getBoolean("expired")||!name.matches("Minimal-Trip-[0-9]\\.[0-9]\\.[0-9]-test"))continue;
    String version=name.substring(13,18),upg="Minimal_Trip_"+version+".upg";
    byte[] zip=get("https://nightly.link/"+REPO+"/actions/artifacts/"+a.getLong("id")+".zip",131072);
    byte[] image=null;String sha=null;
    try(java.util.zip.ZipInputStream in=new java.util.zip.ZipInputStream(new ByteArrayInputStream(zip))){
     java.util.zip.ZipEntry e;
     while((e=in.getNextEntry())!=null){
      if(!e.getName().equals(upg)&&!e.getName().equals(upg+".sha256"))continue;
      ByteArrayOutputStream out=new ByteArrayOutputStream();byte[] buf=new byte[4096];int n;
      while((n=in.read(buf))!=-1){if(out.size()+n>28800)throw new IOException("Artifact entry too large");out.write(buf,0,n);}
      if(e.getName().equals(upg)){if(image!=null)throw new IOException("Duplicate UPG");image=out.toByteArray();}
      else{if(sha!=null)throw new IOException("Duplicate SHA");sha=new String(out.toByteArray(),StandardCharsets.US_ASCII).trim().split("\\s+")[0];}
     }
    }
    if(image==null||sha==null||!sha.matches("[a-fA-F0-9]{64}"))throw new IOException("Missing artifact package or SHA");
    N12Update.verify(image,sha,image.length);return new Package(image,sha,upg,version);
   }
  }
  throw new IOException("No successful firmware artifact");
 }
}
