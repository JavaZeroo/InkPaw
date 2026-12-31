#pragma once

// The test's candidate rectangle comes from the layout fixture, never
// from protectedText. Use the actual alpha of all eight built-in pets.
static int testUpperCandidates(){
    TractionMeter meter;
    int cases=0,picks=0,neighbors=0;
    std::vector<Color> pixels;
    for(float dpi:{1.f,1.5f,2.f})for(int size:{40,84,208})
    for(Pet pet:petOrder)for(int dir=0;dir<8;++dir){
        auto x=[&](int p){return LONG(rnd((p-(dir%2?1280:0))*dpi));};
        auto y=[&](int p){return LONG(rnd((p-90)*dpi));};
        RECT work{x(0),y(0),x(1280),y(720)};
        FieldInfo info;info.edit=true;
        info.field={x(320),y(670),x(960),y(712)};
        info.caret={x(640),y(680),x(642),y(702)};
        RECT candidate{x(620),y(562),x(940),y(670)};
        const V initial=vec({x(640),y(691)}),neighbor=vec({x(400),y(644)});
        DesktopTrace d(initial,dir*pi/4,float(size),dpi,pet);
        auto& a=d.app;
        a.config.avoidText=true;a.monitor.screen=a.monitor.work=work;
        meter.start();
        for(int i=0;i<96;++i)d.frame(i/120.,{},false,&meter);
        auto& edit=a.writing.s;
        edit.line=readingLine(info,point(initial),dpi);
        edit.box=protectedText(info,point(initial),work,dpi,d.size,&edit.targets);
        V parked{};
        for(int i=0;i<=300;++i){
            const double t=.8+i/120.;
            if(i==192||i==260){
                d.at=vec({x(i==192?720:908),y(i==192?644:580)});
                CHECK(a.busyEditing(d.at)&&!a.busyEditing(neighbor));
                d.press(t,true);
                CHECK(a.editingButtons==1&&!a.motion.buttons);
                d.press(t+.0001,false);
                CHECK(!a.editingButtons&&!a.motion.taps.count);
                a.wheel(t+.0002,120,d.at);++picks;
            }
            if(i==208||i==276)d.at=initial;
            d.frame(t,edit.box,false,&meter);
            if(i==180)parked=d.center;
            if(i>=180){
                CHECK(a.space.stage==TextSpace::Parked&&(parked-d.center).len()<.001f);
                CHECK(!d.pose.ball&&!d.pose.paw);
            }
        }
        const int n=std::max(256,rnd(3*d.px));
        POINT origin=point(d.center-V{n*.5f,n*.5f});
        pixels.resize(n*n);
        a.artist.paint(pixels.data(),n,n,d.px,d.center-vec(origin),d.pose,a.config.style());
        int visible=0;
        for(int row=0;row<n;++row)for(int col=0;col<n;++col){
            if((pixels[row*n+col]>>24)<128)continue;
            POINT p{origin.x+col,origin.y+row};
            CHECK(col&&row&&col<n-1&&row<n-1);
            CHECK(!PtInRect(&info.field,p)&&!PtInRect(&candidate,p));
            ++visible;
        }
        CHECK(visible>0);
        // A click beside the choices must still use the ordinary paw.
        d.at=neighbor;d.press(3.31,true);
        CHECK(a.motion.buttons==1&&!a.editingButtons);
        d.press(3.32,false);
        CHECK(a.motion.taps.count==1&&!a.motion.buttons);
        for(int i=0;i<150;++i)d.frame(3.33+i/120.,edit.box,false,&meter);
        CHECK(a.space.stage==TextSpace::Following);
        ++neighbors;++cases;
    }
    CHECK(cases==576&&picks==1152&&neighbors==576);
    printf("Upward IME: %d parked layouts clear, %d selections without recall, %d neighbor taps.\n",
           cases,picks,neighbors);
    return meter.report("Upward IME");
}

// A narrow field can have a much wider popup. Check edge clipping, the
// no-native-caret fallback and the exact boundary for an unchanged route.
static int testCandidateBounds(){
    int count=0;
    for(int left:{-1920,0})for(int top:{-1080,0})for(float dpi:{1.f,1.25f,1.5f,2.f})
    for(bool caret:{false,true})for(int edge:{0,1,2}){
        auto x=[&](int p){return LONG(left+rnd(p*dpi));};
        auto y=[&](int p){return LONG(top+rnd(p*dpi));};
        RECT work{x(0),y(0),x(1600),y(900)};
        int at=edge==0?20:edge==1?800:1580;
        int start=std::clamp(at-64,0,1472);
        FieldInfo field;field.edit=true;
        field.field={x(start),y(850),x(start+128),y(892)};
        if(caret)field.caret={x(at),y(862),x(at+1),y(880)};
        EditTargets hit;
        RECT zone=protectedText(field,{x(at),y(873)},work,dpi,84*dpi,&hit);
        CHECK(hit.above.left>=work.left&&hit.above.right<=work.right);
        CHECK(hit.contains(zone,{x(at),y(774)})&&hit.contains(zone,{x(at),y(872)}));
        CHECK(!hit.contains(zone,{x(1599-at),y(720)}));
        if(edge!=1)CHECK(hit.contains(zone,{x(edge?1300:300),y(810)}));
        field.field={x(start),y(750),x(start+128),y(792)};
        field.caret={};
        RECT ordinary=protectedText(field,{x(at),y(770)},work,dpi,84*dpi,&hit);
        CHECK(!usableField(hit.above)&&ordinary.top==y(750)-rnd(13*dpi));
        CHECK(hit.contains(ordinary,{x(at),y(826)})&&!hit.contains(ordinary,{x(at),y(718)}));
        ++count;
    }
    printf("Candidate bounds: %d edge, fallback and threshold cases.\n",count);
    return 0;
}

// Replace a disconnected display's geometry, retaining the actual springs,
// drag state, speed limits and final contact solver. No real display changes.
static int testRemovedDisplay(){
    TractionMeter feet;
    int routes=0;float jump=0;
    for(int distance:{1,80})for(int dir:{-1,1})for(int hz:{60,240})
    for(int src:{1,2})for(float sz:{40.f,84.f,208.f})for(bool held:{false,true})
    for(int yaw=0;yaw<8;++yaw){
        const float from=float(src),to=3-from;
        const float x=dir>0?0.f:1920.f;
        DesktopTrace d({x-dir*210.f,530.f},yaw*pi/4,sz,from);
        d.app.config.rest=12;
        auto& m=d.app.monitor;
        auto& scale=d.app.bodyScale;
        m.screen=m.work=dir>0?RECT{-2560,0,0,1440}:RECT{1920,0,4480,1440};
        m.hz=300-hz;feet.start();
        for(int i=0;i<m.hz;++i){
            double t=double(i)/m.hz;
            if(i==m.hz/2&&held)d.press(t,true);
            d.frame(t,{},false,&feet);
        }
        Monitor previous=m;
        m.screen=m.work={0,0,1920,1080};m.dpi=to;m.hz=hz;d.size=sz*to;
        scale.checkLayout(m,[](RECT){return true;});
        CHECK(EqualRect(&scale.screen,&previous.screen));
        CHECK(!d.app.displayChanged(previous,[](RECT){return false;}));
        CHECK(EqualRect(&scale.screen,&m.screen));
        d.at={x+dir*float(distance),530.f};
        for(int i=0;i<=5*hz;++i){
            double t=1.+double(i)/hz;
            if(i==hz&&held)d.press(t,false);
            float last=d.px;
            d.frame(t,{},false,&feet);
            CHECK(d.app.motion.buttons==int(held&&i<hz));
            jump=std::max(jump,std::abs(d.px-last)/last);
            if(i>=hz)CHECK(std::abs(d.px-d.size)<.01f);
        }
        CHECK(!scale.moving()&&!d.app.motion.isDrag);
        ++routes;
    }
    CHECK(routes==768&&jump>0&&jump<.043f);
    printf("Removed display: %d paths converged within 1 second, peak scale step %.4f%%.\n",routes,100*jump);
    return feet.report("Removed display");
}

static int testRemovedEditor(){
    TractionMeter meter;
    for(int hz:{60,120,240})for(float dpi:{1.f,2.f}){
        DesktopTrace d({-140,670},.4f,84,dpi);
        auto& a=d.app;
        a.monitor.screen=a.monitor.work={-1720,0,0,900};
        a.monitor.hz=hz;
        a.config.avoidText=true;
        meter.start();
        for(int i=0;i<hz;++i)d.frame(double(i)/hz,{},false,&meter);
        // The old field straddles the seam. Its right-hand end survives
        // on the remaining display and would otherwise suppress taps.
        RECT oldBox{-600,540,210,785};
        a.writing.s.box=oldBox;
        for(int i=hz;i<3*hz;++i)d.frame(double(i)/hz,oldBox,false,&meter);
        CHECK(a.space.stage==TextSpace::Parked);
        d.at={1,671};CHECK(a.busyEditing(d.at));
        Monitor before=a.monitor;
        a.monitor.screen=a.monitor.work={0,0,1920,1080};
        a.monitor.dpi=3-dpi;d.size=a.monitor.dpi*84;
        a.writing.departed=a.displayChanged(before,[](RECT){return false;});
        CHECK(a.writing.departed&&!a.busyEditing(d.at));
        for(int i=3*hz;i<=7*hz;++i){
            d.frame(double(i)/hz,{},false,&meter);
            a.writing.departed=false;
        }
        CHECK(a.space.stage==TextSpace::Following&&std::abs(d.px-d.size)<.01f);
        CHECK((a.follow.pursuit.tip-d.at).len()<.35f);
    }
    return meter.report("Editor display removed");
}

// A change notification is not a release. Drain pending reports before
// reconciling the missing left up. A duplicate late up must be harmless.
static int testDisplayButtons(){
    int cases=0;
    for(int rate:{1000,4000,8000})for(int backlog:{127,128,129,255,256,257})
    for(int other:{2,4})for(bool lost:{false,true}){
        DesktopTrace d({320,310},0);
        auto& a=d.app;
        d.frame(0);d.frame(.65);
        auto packet=[&](int i,WORD flags){
            DWORD stamp=700+DWORD(i*1000/rate);
            a.mousePacket(1.01+.0000001*i,700+DWORD((backlog+5)*1000/rate),stamp,point(d.at),flags,0);
        };
        packet(0,RI_MOUSE_LEFT_BUTTON_DOWN);
        d.at.x+=18;
        packet(1,other==2?RI_MOUSE_RIGHT_BUTTON_DOWN:RI_MOUSE_MIDDLE_BUTTON_DOWN);
        CHECK(a.motion.isDrag&&a.motion.buttons==(1|other));
        a.redisplay=true;
        for(int i=2;i<backlog;++i){
            packet(i,0);
            if(!(i%128))a.pollButtons(1.011,d.at,other,[]{return true;});
        }
        a.pollButtons(1.012,d.at,other,[]{return true;});
        CHECK(a.motion.buttons==(1|other));
        if(!lost)packet(backlog,RI_MOUSE_LEFT_BUTTON_UP);
        a.pollButtons(1.013,d.at,other,[]{return false;});
        CHECK(a.motion.buttons==other&&a.motion.isDrag);
        packet(backlog+1,RI_MOUSE_LEFT_BUTTON_UP);
        CHECK(a.motion.buttons==other&&!a.writing.s.clicked&&!a.motion.taps.count);
        a.pollButtons(1.014,d.at,0,[]{return false;});
        CHECK(!a.motion.buttons&&!a.motion.isDrag&&!a.motion.taps.count);
        ++cases;
    }
    printf("Display input: %d queued or missing releases, independent buttons, no replayed taps.\n",cases);
    return 0;
}

static int testWorkspace118(){
    CHECK(testCandidateBounds()==0);
    CHECK(testUpperCandidates()==0);
    CHECK(testRemovedDisplay()==0);
    CHECK(testRemovedEditor()==0);
    CHECK(testDisplayButtons()==0);
    return 0;
}
