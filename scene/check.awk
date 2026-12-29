# SPDX-License-Identifier: MIT
function reject(reason) {
    print "STOP " reason " at transcript line " NR
    bad=1
    exit 65
}
function step(n) {
    if(pos!=n)reject("order")
    pos++
}
BEGIN { if(stage!="cube" && stage!="window")reject("stage"); frame=0; pos=0 }
/^FAIL |^STOP / { reject("failure") }
stage=="cube" {
    if(/^ELIGIBILITY /){ if($0!="ELIGIBILITY failures=0")reject("eligibility"); step(0) }
    if(/^GL_RENDERER=/){
        if(index($0,"GL_RENDERER=Samsung Xclipse 540 (experimental) (radeonsi, rembrandt, ACO, DRM 3.49,")!=1)reject("renderer")
        step(1)
    }
    if(/^BEGIN RGBA8 D24 framebuffer$/){
        if(pos!=2 || setup)reject("framebuffer order")
        setup=1
    }
    if(/^DEPTH /){
        if(!setup || (recovery && !compute) || $0!="DEPTH bits=24")reject("depth setup")
        step(2)
    }
    if(/^PASS GLSL 330 cube$/)step(3)
    if(/^BEGIN depth frame=/){
        if(frame>=4 || $0!="BEGIN depth frame=" frame)reject("frame")
        step(4)
        cb=submit=waiting=0
    }
    if(/^ARIEL CB0 /){
        if(pos!=5 || cb || $0 !~ /^ARIEL CB0 linear=1 dcc=0 /)reject("color")
        cb=1
    }
    if(/^BEGIN depth fence$/){
        if(pos!=5 || !cb || waiting)reject("fence order")
        waiting=1
    }
    if(/^ARIEL submit/){
        # One observed compute-ring setup event. Never count it as a draw.
        if(pos==2 && setup && !compute && $0=="ARIEL submit ip=1 bos=6 result=0"){
            compute=1
            next
        }
        if(pos!=5 || !waiting || submit || $0 !~ /^ARIEL submit ip=0 bos=[1-9][0-9]* result=0$/)reject("graphics submission")
        submit=1
    }
    if(/^FENCE /){
        if(!submit || !cb || $0 !~ /^FENCE depth result=0x911[ac]$/)reject("fence")
        step(5)
    }
    if(/^BEGIN depth read$/)step(6)
    if(/^ARIEL map /){
        if($0!="ARIEL map linear=1 staging=0 stride=256 format=PIPE_FORMAT_R8G8B8A8_UNORM box=64x64")reject("map")
        step(7)
    }
    if(/^PASS depth /){
        if($0!="PASS depth frame=" frame " pixels=4096")reject("pixels")
        step(8)
        frame++
        pos=4
    }
    if(/^PASS cube complete$/){ if(frame!=4)reject("completion"); step(4); done=1 }
}
stage=="window" {
    if(/^ARIEL / || /^GL_RENDERER=/)reject("unexpected rendering")
    if(/^Private Xvfb :[0-9]+ CPU copy$/)step(0)
    if(/^PASS source frames=4 bytes=65536$/)step(1)
    if(/^BEGIN window /){
        if(frame>=4 || $0!="BEGIN window frame=" frame)reject("window order")
        step(2)
    }
    if(/^PASS XGetImage /){
        if($0!="PASS XGetImage frame=" frame " pixels=3317760")reject("X11 pixels")
        step(3)
    }
    if(/^PASS X4FB /){
        if($0!="PASS X4FB frame=" frame " pixels=3317760")reject("X4FB pixels")
        step(4)
    }
    if(/^FRAME /){
        if(NF!=3 || $2!=frame || length($3)!=4096 || $3 ~ /[^BRC]/)reject("preview")
        step(5)
        frame++
        pos=2
    }
    if(/^PASS window complete$/){ if(frame!=4)reject("completion"); step(2); done=1 }
}
END { if(bad || !done || frame!=4)exit 65 }
