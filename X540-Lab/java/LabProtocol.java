// SPDX-License-Identifier: MIT
package org.onelinux.x540lab;

import java.util.Arrays;

final class LabProtocol {
    static final String[] STAGES = {"info", "buffers", "offscreen", "threads", "bridge", "x11"};
    static boolean supported(String model) {
        return "SM-X520".equals(model) || model.matches("SM-A566[A-Za-z0-9]*");
    }
    static boolean allowed(String stage, int passed, boolean stopped, boolean hasSession) {
        if (stage.equals("cleanup") || stage.equals("logs")) return hasSession;
        int pos = Arrays.asList(STAGES).indexOf(stage);
        return !stopped && pos >= 0 && pos == passed && hasSession == (pos > 0);
    }
    static String command(String script, String stage, String id, int node, int display, boolean cookie) {
        if (!id.matches("[0-9a-f]{32}") || node<128 || node>191 || display<0 || display>999 ||
            (!Arrays.asList(STAGES).contains(stage) && !stage.equals("logs") && !stage.equals("cleanup")) ||
            (cookie && !stage.equals("x11"))) throw new IllegalArgumentException("Invalid session parameters");
        return "sid="+id+"\nstage="+stage+"\nnumber="+node+"\ndisplay=:"+display+
                "\nhas_cookie="+(cookie?1:0)+"\n"+script;
    }
    static final class Result {
        final String stage;
        boolean end, checked;
        int[] preview;
        Result(String s) {stage=s;}
        void line(String s) {
            if(stage.equals("bridge") && s.startsWith("FRAME ") && s.length()==2566){
                int[] colors={0xffff0000,0xff00ff00,0xffff00ff,0xff00ffff};
                int[] data=new int[2560];
                for(int i=0;i<data.length;i++){
                    int k="RGMC".indexOf(s.charAt(i+6));
                    if(k<0)return;
                    data[i]=colors[k];
                }
                preview=data;
            }
            if (s.equals("END "+stage+" exit=0")) end=true;
            if (s.equals("CHECKED "+stage) && end) checked=true;
            if (stage.equals("cleanup") && (s.equals("CLEAN done") || s.equals("CLEAN absent"))) checked=true;
            if (stage.equals("logs") && s.equals("LOGS end")) checked=true;
        }
        boolean ok(int code) {return code == 0 && checked && (!stage.equals("bridge") || preview!=null);}
    }
}
