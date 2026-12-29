"""Run the real Session class on a host JVM. Android storage and su are local test doubles."""
import os,subprocess as sp,tempfile
from pathlib import Path
assert os.geteuid()!=0
src={
'android/os/Handler.java':'''package android.os;
public class Handler {
 public Handler(Looper l){}
 public void post(Runnable r){r.run();}
 public void postDelayed(Runnable r,int ms){r.run();}
}''',
'android/os/Looper.java':'package android.os; public class Looper {public static Looper getMainLooper(){return null;}}',
'android/os/Build.java':'package android.os; public class Build {public static String MODEL="SM-X520",DISPLAY="fixture";}',
'android/net/Uri.java':'package android.net; public class Uri {}',
'android/content/Context.java':'''package android.content;
import java.io.*;
public class Context {
 public static final int MODE_PRIVATE=0;
 public final SharedPreferences p=new SharedPreferences();
 public Context getApplicationContext(){return this;}
 public SharedPreferences getSharedPreferences(String k,int x){return p;}
 public File getFilesDir(){return new File(".");}
 public Context getAssets(){return this;}
 public Context getContentResolver(){return this;}
 public InputStream open(String name)throws IOException{return new FileInputStream("assets/"+name);}
 public OutputStream openOutputStream(android.net.Uri u,String flags)throws IOException{return new FileOutputStream("export.txt");}
}''',
'android/content/SharedPreferences.java':'''package android.content;
import java.util.*;
public class SharedPreferences {
 Map<String,Object> data=new HashMap<>();
 public String getString(String k,String d){return (String)data.getOrDefault(k,d);}
 public boolean getBoolean(String k,boolean d){return (Boolean)data.getOrDefault(k,d);}
 public int getInt(String k,int d){return (Integer)data.getOrDefault(k,d);}
 public Editor edit(){return new Editor();}
 public class Editor{
  Map<String,Object> edits=new HashMap<>();boolean clear=false;
  public Editor putString(String k,String v){edits.put(k,v);return this;}
  public Editor putBoolean(String k,boolean v){edits.put(k,v);return this;}
  public Editor putInt(String k,int v){edits.put(k,v);return this;}
  public Editor clear(){clear=true;return this;}
  public boolean commit(){if(clear)data.clear();data.putAll(edits);return true;}
  public void apply(){commit();}
 }
}''',
'Check.java':'''package org.onelinux.x540lab;
import android.content.Context;
import java.nio.file.*;
import java.util.concurrent.*;
public final class Check {
 static void require(boolean v){if(!v)throw new AssertionError();}
 static void run(Session s,String stage)throws Exception {
  CountDownLatch latch=new CountDownLatch(1);
  s.listener=()->{if(!s.busy)latch.countDown();};
  s.start(stage,128);
  require(latch.await(20,TimeUnit.SECONDS));
 }
 public static void main(String[] args)throws Exception{
  Context ctx=new Context();
  Session s=Session.get(ctx);
  s.start("buffers",128);require(!s.busy && !s.exists());
  run(s,"info");
  require(s.exists() && s.passed()==1 && !s.blocked());
  run(s,"buffers");require(s.passed()==2);
  run(s,"cube");require(s.blocked() && s.passed()==2);
  require(!s.canRecheck());s.start("recheck",128);require(!s.busy);
  s.start("window",128);require(!s.busy);
  s.start("cube",128);require(!s.busy);
  run(s,"logs");require(s.blocked() && s.recent().contains("fixture-device-log"));
  CountDownLatch export=new CountDownLatch(1);
  s.save(null,msg->export.countDown());
  require(export.await(5,TimeUnit.SECONDS));
  require(Files.readString(Path.of("export.txt")).contains("Root exit=124"));
  run(s,"cleanup");require(!s.exists() && s.passed()==0 && s.hasLog());
  require(Files.readAllLines(Path.of("calls")).equals(java.util.List.of("info","buffers","cube","logs","cleanup")));
  System.out.println("PASS JVM controller, full binary pipe, failure lockout, no retries, recovery, export and cleanup");
  ctx.getSharedPreferences("private-run",0).edit().putString("id","0123456789abcdef0123456789abcdef")
    .putInt("passed",2).putBoolean("stop",true).putString("status","cube stopped • exit 65. Export logs. Do not retry.").commit();
  require(s.canRecheck());
  run(s,"recheck");
  require(!s.blocked() && !s.canRecheck() && s.passed()==3);
  require(Files.readAllLines(Path.of("calls")).equals(java.util.List.of("info","buffers","cube","logs","cleanup","recheck")));
  System.out.println("PASS JVM recovery only from audit stop, stage advanced without another cube");
  System.exit(0);
 }
}'''
}
with tempfile.TemporaryDirectory() as tmp:
    t=Path(tmp)
    (t/'assets').symlink_to(Path('build/assets').resolve())
    for name,value in src.items():
        p=t/name;p.parent.mkdir(parents=True,exist_ok=True);p.write_text(value)
    exe=t/'su'
    exe.write_text("""#!/usr/bin/env python3
# Never evaluate a root command. Record only the action and validate its binary stream.
import re,sys,hashlib
from pathlib import Path
assert sys.argv[1]=='-c'
stage=re.search(r'^stage=([a-z0-9]+)$',sys.argv[2],re.M)[1]
with open('calls','a') as f:f.write(stage+'\\n')
data=sys.stdin.buffer.read()
if stage=='info':
 assert len(data)>38000000
 assert hashlib.sha256(data).hexdigest() in sys.argv[2]
elif stage=='recheck':
 assert data==Path('assets/audit.tar').read_bytes() and hashlib.sha256(data).hexdigest() in sys.argv[2]
 print('PASS recheck complete')
else:assert not data
if stage=='cube':print('STOP simulated timeout');sys.exit(124)
if stage=='logs':print('fixture-device-log');print('LOGS end')
elif stage=='cleanup':print('CLEAN done')
else:print('END '+stage+' exit=0');print('CHECKED '+stage)
""")
    exe.chmod(0o700)
    sp.run(['java','-m','jdk.compiler/com.sun.tools.javac.Main','-d',tmp,'java/Session.java','java/LabProtocol.java',*[str(t/n) for n in src]],check=True)
    sp.run(['java','-cp',tmp,'org.onelinux.x540lab.Check'],cwd=tmp,env=dict(os.environ,PATH=tmp+':'+os.environ['PATH']),check=True,timeout=40)
