// SPDX-License-Identifier: MIT
package org.onelinux.x540lab;

import android.app.*;
import android.content.*;
import android.graphics.*;
import android.graphics.drawable.GradientDrawable;
import android.os.*;
import android.view.*;
import android.widget.*;
import java.util.Arrays;

public final class MainActivity extends Activity {
    private static final int BG=0xff0b121c,CARD=0xff14202e,LINE=0xff273849,INK=0xfff0f6fc,
        MUTED=0xffadc0d3,FAINT=0xff849bb2,MINT=0xff64e2cb,DARK=0xff0e3639,GOLD=0xffffc786,
        RED=0xffff9a96,FAIL=0xff44272e,BLUE=0xff93bff7;
    private static final int MATCH=-1, WRAP=-2;
    private static final String[] TITLES={"Device info","Buffers & sync","3D cube","Linux X11"};
    private static final String[] DETAILS={"SGPU identity, memory and firmware","GTT USWC, PRIME and GPU copy",
        "Four angles with 24-bit depth","Replay and compare X11 with X4FB"};
    private final TextView[] badges=new TextView[4],indices=new TextView[4];
    private Session s;
    private TextView status,count,console,device,logState;
    private Button run,logs,save,clean;
    private LinearLayout replay;
    private ImageView image;
    private android.graphics.drawable.AnimationDrawable animation;
    private void updateReplay(){
        String frames=s.preview();
        if(frames.length()!=16384 || s.passed()!=4){
            if(animation!=null)animation.stop();
            animation=null;
            image.setImageDrawable(null);
            replay.setVisibility(View.GONE);
            return;
        }
        if(animation==null){
            animation=new android.graphics.drawable.AnimationDrawable();
            int[] colors=new int[4096];
            for(int i:new int[]{0,1,2,3,2,1}){
                for(int j=0;j<4096;j++){
                    char ch=frames.charAt(i*4096+j);
                    colors[j]=ch=='R'?Color.RED:ch=='C'?Color.CYAN:Color.BLUE;
                }
                Bitmap bitmap=Bitmap.createBitmap(colors,64,64,Bitmap.Config.ARGB_8888);
                android.graphics.drawable.BitmapDrawable frame=
                    new android.graphics.drawable.BitmapDrawable(getResources(),bitmap);
                frame.setFilterBitmap(false);
                animation.addFrame(frame,500);
            }
            image.setImageDrawable(animation);
        }
        replay.setVisibility(View.VISIBLE);
        if(!animation.isRunning())animation.start();
    }
    private ScrollView scroll;
    private Runnable listener;
    private final int node=128;
    private boolean supported;
    private long started;
    private final Handler timer=new Handler(Looper.getMainLooper());
    private final Runnable tick=new Runnable(){public void run(){
        if(s.busy){logState.setText("LIVE  "+Math.max(0,(SystemClock.elapsedRealtime()-started)/1000)+"s");timer.postDelayed(this,1000);}
    }};
    private int dp(int x){return Math.round(getResources().getDisplayMetrics().density*x);}
    private LinearLayout box(int direction){
        LinearLayout l=new LinearLayout(this);
        l.setOrientation(direction);
        if(direction==LinearLayout.HORIZONTAL)l.setGravity(Gravity.CENTER_VERTICAL);
        return l;
    }
    private GradientDrawable shape(int color,int radius){
        GradientDrawable d=new GradientDrawable();d.setColor(color);d.setCornerRadius(dp(radius));return d;
    }
    private void pad(View v,int x,int y){v.setPadding(dp(x),dp(y),dp(x),dp(y));}
    private void add(LinearLayout l,View child,int w,int h,int top,float weight){
        LinearLayout.LayoutParams params=new LinearLayout.LayoutParams(w,h,weight);
        params.topMargin=dp(top);l.addView(child,params);
    }
    private void put(LinearLayout l,View v,int gap){add(l,v,MATCH,WRAP,gap,0);}
    private TextView text(String value,int sp,int color,boolean bold){
        TextView t=new TextView(this);t.setText(value);t.setTextSize(sp);t.setTextColor(color);
        if(bold)t.setTypeface(Typeface.create("sans-serif-medium",Typeface.NORMAL));
        t.setGravity(Gravity.CENTER_VERTICAL);return t;
    }
    private TextView tag(String value,int fg,int bg){
        TextView t=text(value,11,fg,true);t.setGravity(Gravity.CENTER);
        t.setLetterSpacing(0.06f);t.setBackground(shape(bg,10));pad(t,9,5);return t;
    }
    private Button button(String value,View.OnClickListener click){
        Button b=new Button(this);b.setText(value);b.setAllCaps(false);b.setTextSize(14);
        b.setMinWidth(0);b.setMinimumWidth(0);b.setMinHeight(dp(48));b.setTextColor(MINT);
        b.setBackground(shape(LINE,13));pad(b,8,7);b.setOnClickListener(click);
        b.setStateListAnimator(null);
        b.setForeground(getDrawable(android.R.drawable.list_selector_background));
        return b;
    }
    private LinearLayout card(){
        LinearLayout c=box(1);c.setBackground(shape(CARD,20));pad(c,17,17);return c;
    }
    private void enable(Button b,boolean yes){b.setEnabled(yes);b.setAlpha(yes?1:.48f);}
    private void note(String msg){Toast.makeText(this,msg,Toast.LENGTH_LONG).show();}
    @Override public void onCreate(Bundle state){
        super.onCreate(state);
        s=Session.get(this);
        supported=LabProtocol.supported(Build.MODEL)&&Arrays.asList(Build.SUPPORTED_64_BIT_ABIS).contains("arm64-v8a");
        started=state==null?SystemClock.elapsedRealtime():state.getLong("started");
        boolean wide=getResources().getConfiguration().screenWidthDp>=870;
        ScrollView page=new ScrollView(this);page.setBackgroundColor(BG);page.setFillViewport(true);
        page.setOnApplyWindowInsetsListener((v,i)->{
            v.setPadding(i.getSystemWindowInsetLeft(),i.getSystemWindowInsetTop(),
                    i.getSystemWindowInsetRight(),i.getSystemWindowInsetBottom());return i;
        });
        LinearLayout main=box(1);int width=getResources().getConfiguration().screenWidthDp;
        pad(main,Math.max(16,(width-(wide?1100:600))/2),22);page.addView(main);
        LinearLayout head=box(0);ImageView chip=new ImageView(this);chip.setImageResource(R.drawable.chip);
        add(head,chip,dp(46),dp(46),0,0);
        LinearLayout name=box(1);name.setPadding(dp(13),0,0,0);
        put(name,text("X540 Lab",25,INK,true),0);put(name,text("RadeonSI  /  exp1.6",13,MUTED,false),0);
        add(head,name,0,WRAP,0,1);add(head,tag("ALPHA  11.1",GOLD,0xff392f26),WRAP,WRAP,0,0);
        put(main,head,0);
        LinearLayout hw=box(0);
        device=text("",14,INK,true);add(hw,device,0,WRAP,0,1);
        put(main,hw,18);
        LinearLayout columns=box(wide?0:1);columns.setGravity(Gravity.TOP);
        put(main,columns,14);
        LinearLayout left=card(),right=card();
        if(wide){
            add(columns,left,0,WRAP,0,1);add(columns,new View(this),dp(16),1,0,0);
            add(columns,right,0,WRAP,0,1);
        }else{put(columns,left,0);put(columns,right,14);}
        LinearLayout title=box(0);add(title,text("Hardware checks",19,INK,true),0,WRAP,0,1);
        count=text("",13,MINT,true);add(title,count,WRAP,WRAP,0,0);put(left,title,0);
        for(int i=0;i<4;i++){
            View divider=new View(this);divider.setBackgroundColor(LINE);add(left,divider,MATCH,dp(1),13,0);
            LinearLayout row=box(0);
            indices[i]=tag("0"+(i+1),FAINT,LINE);pad(indices[i],0,0);
            add(row,indices[i],dp(34),dp(34),0,0);
            LinearLayout label=box(1);pad(label,10,0);
            put(label,text(TITLES[i],15,INK,true),0);put(label,text(DETAILS[i],12,MUTED,false),3);
            add(row,label,0,WRAP,0,1);
            badges[i]=text("",12,MUTED,true);add(row,badges[i],WRAP,WRAP,0,0);put(left,row,13);
        }
        status=text("",14,MUTED,false);status.setLineSpacing(dp(2),1);
        put(left,status,17);
        run=button("",v->confirm());run.setTextSize(16);run.setTypeface(Typeface.DEFAULT_BOLD);
        run.setMinHeight(dp(54));put(left,run,14);
        replay=box(1);
        put(replay,text("X4FB replay  •  4 saved angles",14,MINT,true),0);
        image=new ImageView(this);
        image.setScaleType(ImageView.ScaleType.FIT_CENTER);
        image.setContentDescription("Red and cyan cube on blue, replayed from the Linux framebuffer");
        add(replay,image,MATCH,dp(190),8,0);
        put(left,replay,12);
        replay.setVisibility(View.GONE);
        LinearLayout header=box(0);add(header,text("Session log",19,INK,true),0,WRAP,0,1);
        logState=text("",12,MINT,true);add(header,logState,WRAP,WRAP,0,0);put(right,header,0);
        scroll=new ScrollView(this);scroll.setBackground(shape(BG,13));scroll.setNestedScrollingEnabled(true);
        console=text("",12,0xffc7dae7,false);console.setTypeface(Typeface.MONOSPACE);
        console.setTextIsSelectable(true);pad(console,12,12);scroll.addView(console);
        console.setOnTouchListener((v,e)->{scroll.getParent().requestDisallowInterceptTouchEvent(true);return false;});
        add(right,scroll,MATCH,dp(wide?285:188),14,0);
        LinearLayout buttons=box(0);
        save=button("Export log",v->exportLog());
        logs=button("Recover logs",v->start("logs"));
        add(buttons,save,0,WRAP,0,1);add(buttons,new View(this),dp(9),1,0,0);add(buttons,logs,0,WRAP,0,1);
        put(right,buttons,12);
        clean=button("Remove test environment",v->cleanup());clean.setTextColor(GOLD);
        clean.setBackground(shape(0xff302b29,12));put(right,clean,10);
        put(main,text("Ubuntu 24.04 ARM64  •  Mesa 26.1.0  •  ACO",13,MUTED,true),18);
        TextView footer=text("Use temporary root with SELinux enforcing. Stop after any failure or freeze. Export the log and remove the test environment before uninstalling.",13,FAINT,false);
        put(main,footer,6);
        setContentView(page);listener=this::render;
    }
    @Override protected void onStart(){super.onStart();s.listener=listener;render();}
    @Override protected void onStop(){if(animation!=null)animation.stop();if(s.listener==listener)s.listener=null;timer.removeCallbacks(tick);super.onStop();}
    @Override protected void onSaveInstanceState(Bundle out){
        super.onSaveInstanceState(out);out.putLong("started",started);
    }
    private void render(){
        updateReplay();
        int n=s.passed();boolean stopped=s.blocked()&&!s.busy;
        device.setText(Build.MODEL+"  •  Android "+Build.VERSION.RELEASE+"\nrenderD"+node+"    /    X520XXUBDZJA only");
        count.setText(n+" / 4 passed");
        for(int i=0;i<4;i++){
            boolean active=i==n && supported;
            boolean working=s.busy&&LabProtocol.STAGES[i].equals(s.action);
            int color=i<n?MINT:working?GOLD:active&&s.blocked()?RED:active?BLUE:FAINT;
            badges[i].setText(i<n?"Passed":working?"Running":active&&s.blocked()?"Stopped":active?"Ready":"Locked");
            badges[i].setTextColor(color);indices[i].setTextColor(color);
            indices[i].setBackground(shape(i<n?DARK:active&&stopped?FAIL:LINE,11));
        }
        boolean recheck=s.canRecheck();
        status.setTextColor(recheck?GOLD:stopped?RED:s.busy?GOLD:MUTED);
        status.setText(!supported?"Requires the ARM64 Galaxy Tab S10 FE SM-X520.":
            s.busy?"Running "+s.action+"… Keep the app open.":recheck?"Check the saved Alpha 11 frames once without drawing again.":s.status());
        boolean ready=supported&&!s.busy&&(!stopped||recheck)&&n<4;
        run.setText(!supported?"Unsupported device":s.busy?"Working…":recheck?"Recheck saved cube":stopped?"Session stopped":
                n==4?"Checks complete":new String[]{"Run device info","Test buffers","Test 3D cube","Test Linux X11"}[n]);
        run.setTextColor(ready?BG:MUTED);run.setBackground(shape(ready?MINT:LINE,14));
        enable(run,ready);
        enable(save,s.hasLog());enable(logs,s.exists()&&!s.busy);enable(clean,s.exists()&&!s.busy);
        getWindow().clearFlags(WindowManager.LayoutParams.FLAG_KEEP_SCREEN_ON);
        timer.removeCallbacks(tick);
        if(s.busy){getWindow().addFlags(WindowManager.LayoutParams.FLAG_KEEP_SCREEN_ON);tick.run();}
        else logState.setText(s.hasLog()?"LOCAL":"IDLE");
        String current=s.recent();
        if(current.isEmpty())current="Waiting for device info.\n\nRoot has not been requested.\nYour log stays on this device until you export it.";
        if(!current.contentEquals(console.getText())){
            console.setText(current);scroll.post(()->scroll.scrollTo(0,console.getHeight()));
        }
    }
    private void confirm(){
        if(supported && s.canRecheck()){
            new AlertDialog.Builder(this).setTitle("Recheck saved cube")
                .setMessage("Use temporary root to verify the original exit codes, transcript and pixels. This runs once on the same boot. No GPU work or X11 test will start.")
                .setNegativeButton("Cancel",null).setPositiveButton("Continue",(d,w)->start("recheck")).show();
            return;
        }
        int i=s.passed(); if(i>=4 || s.busy || s.blocked() || !supported)return;
        if(i==0 && getFilesDir().getUsableSpace()<500L*1024*1024){note("Free at least 500 MiB before starting.");return;}
        String[] messages={
            "Allow temporary root to unpack a private Ubuntu environment under /data/local/tmp and query renderD"+node+". This stage does not draw. Save work before starting.",
            "First GPU submission. Copy four bytes on the graphics ring and check the fence and memory. Android may freeze or reboot. Save work and review the info log first.",
            "Draw four cube angles with a depth buffer. This GPU test may freeze or reboot Android. Continue only after a clean buffer test.",
            "Replay the verified frames in a private Linux X window. Check the X11 and X4FB pixels. The preview uses saved frames and makes no new GPU submissions."};
        new AlertDialog.Builder(this).setTitle(TITLES[i]).setMessage(messages[i]+"\n\nOnly this check will run.")
            .setNegativeButton("Cancel",null).setPositiveButton("Continue",(d,w)->start(LabProtocol.STAGES[i])).show();
    }
    private void start(String name){
        started=SystemClock.elapsedRealtime();
        try{s.start(name,node);}catch(RuntimeException e){note(e.getMessage());}
    }
    private void cleanup(){
        new AlertDialog.Builder(this).setTitle("Remove temporary files?")
            .setMessage("Save your log first. Root will remove this session’s Ubuntu directory and device-side results. The app transcript stays here. Do not retry a hung test.")
            .setNegativeButton("Cancel",null).setPositiveButton("Remove",(d,w)->start("cleanup")).show();
    }
    private void exportLog(){
        Intent pick=new Intent(Intent.ACTION_CREATE_DOCUMENT).addCategory(Intent.CATEGORY_OPENABLE)
            .setType("text/plain").putExtra(Intent.EXTRA_TITLE,"x540-logs.txt");
        startActivityForResult(pick,1);
    }
    @Override protected void onActivityResult(int request,int result,Intent data){
        super.onActivityResult(request,result,data);
        if(result!=RESULT_OK||data==null||data.getData()==null)return;
        if(request==1){s.save(data.getData(),this::note);return;}
    }
}
