#pragma once
// Replay desktop packets and polling in process. No hooks, actual pointer
// movement, or changes to the host display configuration are needed.
static int testInput115(){
    TractionMeter meter;
    int seams=0,pairs=0,drags=0;
    const V origin{-360,420};
    for(float scale:{1.25f,1.5f,2.f})for(bool right:{true,false})
    for(bool early:{true,false})for(bool back:{true,false})for(int dx=4;dx<=10;++dx){
        DesktopTrace d({right?-1.f:1.f,560},pi/2,84,1,Ink);
        auto screen=[&](bool high){
            auto& m=d.app.monitor;
            m.screen=m.work=high?RECT{0,0,3840,2160}:RECT{-1920,0,0,1080};
            m.dpi=high?scale:1.f;
            d.size=84*m.dpi;
        };
        screen(!right);
        for(int i=0;i<90;++i)d.frame(i/120.);
        d.at.x=-d.at.x;
        // The first WM_INPUT may arrive before monitor.update(). A
        // null physical monitor forces the one-frame recovery path.
        if(early)d.app.mousePacket(.8,120,120,point(d.at),RI_MOUSE_LEFT_BUTTON_DOWN,0);
        screen(right);
        d.app.pollButtons(.8,d.at,1);
        meter.start();d.frame(.8,{},false,&meter);
        float dpi=right?scale:1.f;
        CHECK(d.app.motion.pressScale==dpi);
        if(back){d.at.x+=right?-dx:dx;screen(!right);}
        else d.at.y+=dx;
        d.frame(.84,{},false,&meter);
        bool drag=dx>=5*dpi;
        CHECK(d.app.motion.isDrag==drag&&d.app.motion.pressScale==dpi);
        d.app.pollButtons(.85,d.at,0);
        CHECK(d.app.writing.s.clicked==!drag);
        int hits=0;bool down=false;
        for(int j=0;j<70;++j){
            d.frame(.854+j/120.,{},false,&meter);
            if(!down&&d.pose.reach==1)++hits;
            down=d.pose.reach==1;
        }
        CHECK(hits==int(!drag));
        ++seams;
    }
    for(int hz:{30,60,120,240})for(int dir=0;dir<8;++dir)for(int button:{1,2,4})
    for(bool collapsed:{false,true})for(int pause:{110,190,270}){
        DesktopTrace d(origin,dir*pi/4,84,1,dir%2?Ink:Tabby);
        for(double t=0;t<.795;t+=1./hz)d.frame(t);
        double wake=.8+.001*pause;
        constexpr DWORD tick=60; // queue straddles the 32-bit tick wrap
        int shift=button==1?0:button==2?2:4;
        for(int ms:{0,24,80,104}){
            bool down=ms==0||ms==80;
            if(ms==80)d.at.x+=3;
            DWORD stamp=collapsed?tick:tick-pause+ms;
            WORD flag=WORD((down?1:2)<<shift);
            d.app.mousePacket(wake,tick,stamp,point(d.at),flag,0);
            d.app.pollButtons(wake,d.at,down?button:0);
            d.app.mousePacket(wake,tick,stamp,point(d.at),flag,0);
        }
        CHECK(!d.app.motion.buttons&&d.app.motion.taps.count==2);
        CHECK(std::abs(d.app.motion.clicked-(collapsed?wake:.88))<.00001);
        meter.start();
        int hits=0;bool down=false;
        for(int j=0;j<hz;++j){
            d.frame(wake+double(j)/hz,{},false,&meter);
            if(!down&&d.pose.reach==1){
                V expected=hits?d.at:origin;
                CHECK((d.pose.pressPoint-expected).len()<.001f);
                ++hits;
            }
            down=d.pose.reach==1;
        }
        CHECK(hits==2&&!d.pose.paw);
        ++pairs;
    }
    for(float dpi:{1.f,1.25f,1.5f,2.f})for(bool back:{true,false}){
        DesktopTrace d(origin,0,84,dpi,Ink);
        auto& a=d.app;
        d.frame(.7);
        a.mousePacket(.91,1000,890,point(origin),RI_MOUSE_LEFT_BUTTON_DOWN,0);
        d.at.x+=12;
        if(back){
            a.mousePacket(.91,1000,936,point(d.at),0,0);
            d.at=origin;
        }
        a.mousePacket(.91,1000,990,point(d.at),RI_MOUSE_LEFT_BUTTON_UP,0);
        a.pollButtons(.91,d.at,0);
        CHECK(!a.writing.s.clicked&&!a.motion.buttons&&!a.motion.taps.count);
        for(int j=0;j<90;++j){d.frame(.91+j/120.);CHECK(!d.pose.hit);}
        ++drags;
    }
    DesktopTrace d(origin,0,84,1,Ink);
    auto& a=d.app;
    a.mousePacket(.9,1000,300,point(origin),RI_MOUSE_LEFT_BUTTON_DOWN,0);
    a.mousePacket(.9,1000,340,point(origin),RI_MOUSE_LEFT_BUTTON_UP,0);
    CHECK(!a.writing.s.clicked&&!a.motion.buttons&&!a.motion.taps.count);
    a.pollButtons(.92,origin,1);
    a.mousePacket(1.31,1500,1160,point(origin),RI_MOUSE_LEFT_BUTTON_UP,0);
    CHECK(!a.writing.s.clicked&&!a.motion.buttons&&!a.motion.taps.count);
    a.config.avoidText=true;
    a.writing.s.box={-390,400,-280,460};
    a.pollButtons(1.4,origin,1);
    a.mousePacket(1.4,1550,1550,point(origin),RI_MOUSE_LEFT_BUTTON_DOWN,0);
    CHECK(a.editingButtons==1&&!a.motion.buttons);
    a.pollButtons(1.5,{100,100},0);
    CHECK(!a.editingButtons&&!a.motion.taps.count&&usableField(a.writing.s.box));
    printf("Input: %d mixed-DPI presses, %d queued pairs, %d between-frame drags.\n",seams,pairs,drags);
    return meter.report("Input transitions");
}
