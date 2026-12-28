# SPDX-License-Identifier: MIT
function reject(reason) {
    print "STOP " reason " at transcript line " NR " " $0
    bad=1
    exit 65
}
BEGIN {
    if(stage!="texture" && stage!="target")reject("stage")
    count=stage=="texture"?2:1
}
/^FAIL |^STOP / { reject("failure") }
/^GL_RENDERER=/ {
    if(index($0,"GL_RENDERER=Samsung Xclipse 540 (experimental) (radeonsi, rembrandt, ACO, DRM 3.49")!=1 || renderer++)reject("renderer")
}
/^PASS GLSL 330 sampler$/ { sampler=1 }
/^PASS GLSL 330 producer$/ { producer=1 }
/^BEGIN image / {
    n=(stage=="texture" && !images)?64:256
    if(!renderer || !sampler || image || images>=count || $0!="BEGIN image " stage " size=" n)reject("image")
    image=1
    tile=ready=draw=submit=cb=0
}
/^BEGIN producer draw$/ {
    if(!image || stage!="target" || !producer || ready || draw)reject("producer")
    draw=1
}
/^ARIEL CB0 / {
    if($0 !~ /^ARIEL CB0 linear=1 dcc=0 /)reject("color surface")
    cb=1
}
/^ARIEL submit / {
    if($0 !~ /^ARIEL submit ip=0 bos=[1-9][0-9]* result=0$/)reject("graphics submission")
    if(active || draw)submit=1
}
/^FENCE / {
    if(!image || $3 !~ /^result=0x911[ac]$/)reject("fence")
    if($2=="sample"){
        if(!active || fence)reject("sample")
        fence=1
    }else{
        if(ready || (stage=="texture" ? $2!="upload" : ($2!="producer" || !draw || !cb || !submit)))reject("source")
        ready=1
    }
}
/^BEGIN tile=/ {
    if(!image || !ready || active || tile>=n*n/4096 ||
       $0!="BEGIN tile=" tile " x=" (tile*64%n) " y=" (int(tile*64/n)*64))reject("tile order")
    active=1
    submit=fence=mapped=0
}
/^ARIEL map / {
    if(!active || !fence || $0 !~ /^ARIEL map linear=1 staging=0 stride=256 .* box=64x64$/)reject("readback")
    mapped=1
}
/^PASS tile=/ {
    if(!active || !mapped || !submit || !cb || $0!="PASS tile=" tile " pixels=4096")reject("tile evidence")
    tile++
    active=0
}
/^PASS image / {
    if(!image || active || tile!=n*n/4096 || $0!="PASS image " stage " size=" n " pixels=" (n*n))reject("image completion")
    image=0
    images++
}
$0=="PASS " stage " complete" { if(images!=count || done++)reject("summary") }
END { if(bad || !done || image || active || images!=count)exit 65 }
