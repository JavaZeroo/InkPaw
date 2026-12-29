#pragma once
// A frame can land in the middle of the 128-message batch drain. Feed
// the desktop packet classifier directly, with only the queue query and
// live cursor/button samples supplied by the test.
static int testInput116(){
    const V origin{400,400};
    TractionMeter meter;
    int clicks=0,drags=0,boundaries=0,pairs=0;
    for(int hz:{1000,4000,8000})for(int up:{127,128,129,130,135,255,256,257,258,263})
    for(float dpi:{1.f,1.25f,1.5f,2.f})for(int dx=4;dx<=12;++dx)for(bool drag:{false,true}){
        DesktopTrace d(origin,0,84,dpi,Ink,0);
        App& a=d.app;
        a.monitor.hz=120;
        for(int i=0;i<120;++i)d.frame(i/120.);
        int down=up-std::min(76,hz*28/1000),total=up+16;
        double arrival=1.+(total+.5)/hz;
        d.at=origin+V{float(dx),0};
        meter.start();
        int hits=0;
        auto paint=[&](double t){
            bool contact=d.pose.reach==1;
            d.frame(t,{},false,&meter);
            if(!contact&&d.pose.reach==1)++hits;
        };
        for(int i=1;i<=total;++i){
            // A click moves at most 1 px while held. A drag leaves the
            // press location and returns before the next frame.
            V pt=origin+V{i<=up?float(i%2):float(dx)*(i-up)/16,0};
            if(i==down||i==up)pt=origin;
            if(drag&&i==down+10)pt.x+=12*dpi;
            WORD flag=i==down?RI_MOUSE_LEFT_BUTTON_DOWN:i==up?RI_MOUSE_LEFT_BUTTON_UP:0;
            double t=arrival+i*.0000001;
            a.mousePacket(t,DWORD(t*1000+.5),DWORD(1000.+1000.*i/hz),point(pt),flag,0);
            if(i==up)CHECK(a.writing.s.clicked==!drag&&a.motion.taps.count==int(!drag));
            if(i%128==0&&i<total){
                a.pollButtons(t,d.at,0,[]{return true;});
                paint(t);
                CHECK((a.motion.prev-d.at).len()<.001f);
                if(i>=down&&i<up){
                    CHECK(a.motion.buttons==1&&a.motion.isDrag==drag);
                    if(!drag&&dx>=5*dpi)++boundaries;
                }
            }
        }
        a.pollButtons(arrival+.001,d.at,0);
        for(int i=1;i<=95;++i)paint(arrival+i/120.);
        CHECK(!a.motion.buttons&&!a.motion.isDrag&&hits==int(!drag));
        if(drag)++drags;else ++clicks;
    }
    CHECK(clicks==1080&&drags==1080&&boundaries==396);

    // The observed mask can match the first press while its release and
    // the next press are both queued. Moving after the second release
    // must not erase the rebound. A real second drag still cancels it.
    for(int bit:{1,2,4})for(float dpi:{1.f,1.25f,1.5f,2.f})
    for(bool drag:{false,true})for(bool firstPending:{false,true}){
        DesktopTrace d(origin,pi,84,dpi,Ink);
        App& a=d.app;
        d.frame(0);d.frame(.78);
        meter.start();
        d.at=origin+V{12*dpi,0};
        auto packet=[&](int ms,V at,WORD flag){
            a.mousePacket(.915,915,ms,point(at),flag,0);
        };
        WORD press=bit==1?RI_MOUSE_LEFT_BUTTON_DOWN:bit==2?RI_MOUSE_RIGHT_BUTTON_DOWN:RI_MOUSE_MIDDLE_BUTTON_DOWN;
        packet(800,origin,press);
        if(firstPending){
            a.pollButtons(.915,d.at,bit,[]{return true;});
            d.frame(.915,{},false,&meter);
            CHECK(!a.motion.isDrag&&a.motion.buttons==bit);
        }
        packet(824,origin,press*2);
        packet(880,origin,press);
        if(!firstPending){
            a.pollButtons(.915,d.at,0,[]{return true;});
            d.frame(.915,{},false,&meter);
            CHECK(!a.motion.isDrag&&a.motion.buttons==bit);
        }
        if(drag)packet(893,d.at,0);
        packet(904,origin,press*2);
        a.pollButtons(.916,d.at,0);
        CHECK(!a.motion.buttons&&a.motion.taps.count==(drag?0:2));
        int hits=0;
        for(int i=1;i<=95;++i){
            bool contact=d.pose.reach==1;
            d.frame(.915+i/120.,{},false,&meter);
            if(!contact&&d.pose.reach==1){
                CHECK((d.pose.pressPoint-origin).len()<.001f);
                ++hits;
            }
        }
        CHECK(hits==(drag?0:2));
        ++pairs;
    }
    // A live held sample still initiates a drag as soon as the queue
    // drains, even without a new button edge or a raw motion packet.
    DesktopTrace d(origin,0);
    d.frame(.7);
    d.press(.8,true);
    d.at.x+=6;
    d.app.pollButtons(.81,d.at,1,[]{return true;});
    d.frame(.81);
    CHECK(!d.app.motion.isDrag);
    d.app.pollButtons(.82,d.at,1);
    d.frame(.82);
    CHECK(d.app.motion.isDrag);
    d.press(.83,false);
    CHECK(!d.app.writing.s.clicked&&!d.app.motion.taps.count);
    printf("Batch boundaries: %d clicks (%d queued over threshold), %d drags, %d split pairs.\n",
           clicks,boundaries,drags,pairs);
    return meter.report("Queued input");
}
