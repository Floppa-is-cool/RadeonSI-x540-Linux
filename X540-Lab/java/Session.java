// SPDX-License-Identifier: MIT
package org.onelinux.x540lab;

import android.content.Context;
import android.content.SharedPreferences;
import android.os.Build;
import android.os.Handler;
import android.os.Looper;
import java.io.*;
import java.nio.charset.StandardCharsets;
import java.util.Date;
import java.util.UUID;
import java.util.concurrent.*;
import java.util.function.Consumer;

/** Process-wide state. An activity recreation never starts or duplicates a test. */
final class Session {
    private static Session instance;
    static Session get(Context c) {
        if (instance==null) instance=new Session(c.getApplicationContext());
        return instance;
    }
    private final Context app;
    private final SharedPreferences prefs;
    private final Handler ui=new Handler(Looper.getMainLooper());
    private final ExecutorService worker=Executors.newSingleThreadExecutor();
    private final File log;
    private final StringBuilder tail=new StringBuilder();
    Runnable listener;
    boolean busy;
    String action="";
    byte[] cookie;
    private boolean updatePosted;

    private Session(Context c) {
        app=c;
        prefs=app.getSharedPreferences("private-run",Context.MODE_PRIVATE);
        log=new File(c.getFilesDir(),"x540-logs.txt");
        if (log.exists()) {
            try (RandomAccessFile f=new RandomAccessFile(log,"r")) {
                int n=(int)Math.min(16000,f.length());
                byte[] b=new byte[n]; f.seek(f.length()-n); f.readFully(b);
                tail.append(new String(b,StandardCharsets.UTF_8));
            } catch(IOException e) {tail.append("Previous transcript unavailable. Use Recover logs.\n");}
        }
    }
    String id(){return prefs.getString("id","");}
    boolean exists(){return !id().isEmpty();}
    int node(){return prefs.getInt("node",128);}
    int[] preview;
    int passed(){return prefs.getInt("passed",0);}
    boolean blocked(){return prefs.getBoolean("stop",false);}
    boolean hasLog(){return log.length()>0;}
    String status(){return prefs.getString("status","No tests run. Root is requested only when you continue.");}
    synchronized String recent(){return tail.toString();}
    private void refresh(){if(listener!=null)listener.run();}
    synchronized void write(String line) throws IOException {
        byte[] bytes=(line+"\n").getBytes(StandardCharsets.UTF_8);
        try(FileOutputStream file=new FileOutputStream(log,true)) {
            file.write(bytes);
            if(line.startsWith("BEGIN ") || line.startsWith("START ") || line.startsWith("END ") ||
               line.startsWith("==") || line.startsWith("STOP")) file.getFD().sync();
        }
        tail.append(line).append('\n');
        if(tail.length()>16000) tail.delete(0,tail.length()-16000);
        if(!updatePosted){
            updatePosted=true;
            ui.postDelayed(()->{synchronized(Session.this){updatePosted=false;}refresh();},130);
        }
    }
    void save(android.net.Uri target,Consumer<String> complete){
        new Thread(()->{
            try(InputStream in=new FileInputStream(log);
                OutputStream out=app.getContentResolver().openOutputStream(target,"wt")){
                if(out==null)throw new IOException("No output file");
                copy(in,out);
            }catch(Exception e){ui.post(()->complete.accept("Export failed. "+e.getMessage()));return;}
            ui.post(()->complete.accept("Transcript saved"));
        },"export").start();
    }
    private static void copy(InputStream in,OutputStream out)throws IOException{
        byte[] buf=new byte[65536];
        for(int n;(n=in.read(buf))!=-1;)out.write(buf,0,n);
    }
    private String script()throws IOException{
        try(InputStream in=app.getAssets().open("root.sh");ByteArrayOutputStream b=new ByteArrayOutputStream()){
            copy(in,b);return b.toString("UTF-8");
        }
    }
    void start(String name,int number,int display){
        if(busy || !LabProtocol.allowed(name,passed(),blocked(),exists()))return;
        final boolean aux=name.equals("logs")||name.equals("cleanup");
        final byte[] auth=name.equals("x11")?cookie:null;
        final String sid=exists()?id():UUID.randomUUID().toString().replace("-","");
        final int chosen=exists()?node():number;
        String args=LabProtocol.command("",name,sid,chosen,display,auth!=null);
        if(!aux){
            // Commit a stop record BEFORE asking su. Only a verified success clears it.
            if(!prefs.edit().putString("id",sid).putInt("node",chosen).putBoolean("stop",true)
                    .putString("status","Interrupted during "+name+". Save logs. Do not retry.").commit()){
                throw new IllegalStateException("Could not save start marker");
            }
        }
        busy=true; action=name; cookie=null; refresh();
        worker.execute(()->{
            LabProtocol.Result result=new LabProtocol.Result(name);
            int code=-1;
            try{
                write("===== "+new Date()+"   "+name+"   X540 Lab alpha 6 =====");
                write(Build.MODEL+"  "+Build.DISPLAY+"  renderD"+chosen);
                if(name.equals("x11"))write("Local display :"+display);
                write("Requesting temporary root");
                code=run(args+script(),result,auth);
                write("Root exit="+code+"   evidence="+result.checked);
            }catch(Exception e){
                code=-1;
                try{write("STOP "+e.getClass().getSimpleName()+" "+e.getMessage());}catch(IOException ignored){}
            }finally{
                if(auth!=null)java.util.Arrays.fill(auth,(byte)0);
            }
            final int rc=code;
            ui.post(()->{
                boolean ok=result.ok(rc);
                SharedPreferences.Editor edit=prefs.edit();
                if(ok && name.equals("bridge"))preview=result.preview;
                if(ok && name.equals("cleanup"))preview=null;
                if(!aux && ok){
                    edit.putInt("passed",passed()+1).putBoolean("stop",false);
                }
                if(name.equals("cleanup") && ok)edit.clear();
                String message;
                if(!ok){
                    message=name+" stopped • exit "+rc+". "+(aux?"See the transcript.":"Export logs. Do not retry.");
                }else if(name.equals("cleanup"))message="Temporary files removed. Your transcript is retained.";
                else if(name.equals("logs"))message="Device logs appended. Export the transcript.";
                else if(name.equals("info"))message="Device info passed. Review the log before continuing.";
                else if(name.equals("buffers"))message="Buffers passed. GPU drawing is still untested.";
                else if(name.equals("offscreen"))message="Upload, clear and draw passed. Review before worker testing.";
                else if(name.equals("threads"))message="Worker upload passed. Test the private display next.";
                else if(name.equals("bridge"))message="Frame verified. Look for red and green above magenta and cyan. Save logs here. Skip external GLX unless configured.";
                else message="GLX swap and X11 window pixels passed.";
                if(!edit.putString("status",message).commit()){
                    prefs.edit().putBoolean("stop",true).putString("status","Cannot save results. Stop testing.").apply();
                }
                busy=false; action="";refresh();
            });
        });
    }

    private int run(String cmd,LabProtocol.Result result,byte[] cookieBytes)throws Exception {
        Process process=new ProcessBuilder("su","-c",cmd).redirectErrorStream(true).start();
        ExecutorService pipes=Executors.newFixedThreadPool(2);
        try{
            Future<Void> reader=pipes.submit(()->{
                try(BufferedReader in=new BufferedReader(new InputStreamReader(process.getInputStream(),StandardCharsets.UTF_8))){
                    for(String line;(line=in.readLine())!=null;){
                        if(!line.startsWith("FRAME "))write(line);
                        result.line(line);
                    }
                }
                return null;
            });
            Future<Void> writer=pipes.submit(()->{
                try(OutputStream out=process.getOutputStream()){
                    if(result.stage.equals("info")){
                        try(InputStream in=app.getAssets().open("bundle.tar")){copy(in,out);}
                    }else if(cookieBytes!=null) out.write(cookieBytes);
                }
                return null;
            });
            int limit=result.stage.equals("info")?210:105;
            if(!process.waitFor(limit,TimeUnit.SECONDS)){
                write("STOP Root client timed out. A kernel operation may still be running. Do not retry.");
                return 124;
            }
            int rc=process.exitValue();
            reader.get(6,TimeUnit.SECONDS);
            if(rc==0)writer.get(6,TimeUnit.SECONDS);
            return rc;
        }finally{
            if(process.isAlive())process.destroyForcibly();
            pipes.shutdownNow();
        }
    }
}
