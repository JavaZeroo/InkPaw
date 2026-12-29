#pragma once
// Exercise the same input routing and final, capped layout as the desktop.
// No global input, foreground windows, hooks or user preferences are touched.
struct DesktopTrace {
    App app;
    V at{},center{};
    Pose pose;
    float size=84,px=84;
    DesktopTrace(V target,float heading,float logical=84,float dpi=1,Pet kind=XiaoHei,int mode=1){
        at=target;
        app.test=true;
        app.monitor.dpi=dpi;
        app.monitor.screen=app.monitor.work={-4600,-2700,4600,2700};
        app.config.size=int(logical);app.config.pet=kind;
        app.config.mode=mode;app.config.sound=false;app.config.shake=false;app.config.rest=2;
        app.config.maxSpeed=quickFollow;app.config.response=2;
        app.motion.start(0,at,heading);app.follow.steps.seed=111;
        size=px=logical*dpi;
    }
    void frame(double t,RECT zone={},bool loading=false,TractionMeter* meter=nullptr){
        float zoom=1;
        center=app.advancePet(t,at,size,zoom,loading,zone,pose);
        px=size*zoom*app.space.renderScale;
        if(meter)meter->observe(pose,Pet(app.config.pet),center,px,8,t);
    }
    void press(double t,bool down){app.mouseButton(t,1,down,at);}
};
static int testWheelInterrupts(){
    int burst=0,cut=0;
    float angular=0,tipError=0;
    TractionMeter contacts;
    for(int hz:{30,60,120,165,240,540}){
        V q{280,240};
        for(int scenario=0;scenario<6;scenario++){
            Motion m;m.start(0,q,pi*.5f);m.allowRoll=scenario!=4;
            int rolls=0;bool raised=false;float ear=0;
            for(int i=0;i<=hz*4;i++){
                double t=double(i)/hz;
                if(i%std::max(1,hz/20)==0&&t<2.3){
                    float delta=scenario==0?1:scenario==1?10:scenario==2?(t<1.?120.f:-120.f):120.f;
                    if(scenario==3)delta=(i/std::max(1,hz/20))%2?45.f:-45.f;
                    m.scroll(t,delta,scenario==5);
                }
                auto p=m.update(t,q,1,false,84);
                if(!raised&&p.ball>.1f)rolls++;
                raised=p.ball>.1f;
                ear=std::max(ear,std::abs(p.ear));
                CHECK(std::abs(p.yaw-pi*.5f)<.0001f);
            }
            CHECK(rolls==(scenario==1||scenario==2?1:0)&&ear>.15f);
            m.allowRoll=true;m.scroll(4.1,-120);
            CHECK(m.update(4.42,q).roll>3.f);++burst;
        }
        for(float when:{.032f,.091f,.155f,.277f,.32f,.38f,.53f,.60f}){
            DesktopTrace d(q,.8f);contacts.start();
            d.frame(0);d.app.wheel(.05,120,q);
            int press=std::max(1,rnd((.05f+when)*hz));
            bool landed=false;
            for(int i=1;i<=hz*2;i++){
                double t=double(i)/hz;
                float prev=d.pose.roll;
                if(i==press){d.press(t,true);d.press(t+.0001,false);}
                d.frame(t,{},false,&contacts);
                float rate=hz*std::abs(angleDiff(prev,d.pose.roll));
                angular=std::max(angular,rate);
                CHECK(rate<35);
                if(i==press)CHECK(d.pose.lift>0&&rate<.01f);
                if(i>=press+.16f*hz)CHECK(d.pose.ball==0);
                if(d.pose.hit>.60f&&d.pose.reach==1){
                    V toe=pawOnScreen(Rig(d.pose,XiaoHei),d.center,d.px/56,0);
                    tipError=std::max(tipError,(toe-q).len());landed=true;
                }
            }
            CHECK(landed);++cut;
        }
    }
    printf("Wheel: %d bursts, %d interrupted rolls, peak %.2f rad/s, contact error %.6f px.\n",burst,cut,angular,tipError);
    CHECK(tipError<.001f);
    return contacts.report("Interrupted rolls");
}

static int testEditingFlow(){
    int runs=0,checks=0,returns=0;
    float moved=0;
    TractionMeter contacts;
    for(int hz:{30,60,120,165,240,540})for(float scale:{1.f,1.5f,2.f})
    for(float logical:{40.f,84.f,208.f})for(int scenario=0;scenario<5;scenario++){
        V origin{-720*scale,420*scale};
        auto at=[&](float x,float y){return origin+V{x,y}*scale;};
        DesktopTrace d(origin,pi*.5f,logical,scale,Pet(runs%PetCount),1+runs%3);
        App& a=d.app;
        a.config.maxSpeed=scenario==1?easyFollow:scenario==2?autoFollow:quickFollow;
        a.monitor.work=a.monitor.screen={rnd(-1440*scale),0,0,rnd(900*scale)};
        int half=rnd(scale*(scenario==3?12:60));
        RECT box{rnd(origin.x-340*scale),rnd(origin.y)-half,rnd(origin.x+340*scale),rnd(origin.y)+half+rnd(scale*54)};
        V waiting{};
        contacts.start();
        for(int i=0;i<=hz*8;++i){
            double t=double(i)/hz;
            auto event=[&](double u){return i==rnd(float(u)*hz);};
            if(event(.20)){a.writing.s.box=box;a.writing.s.owner=(HWND)1;}
            bool focusChange=scenario==1||scenario==3;
            if(event(2.)){waiting=d.center;CHECK(a.space.stage==TextSpace::Parked);}
            if(event(2.1))a.wheel(t,120,d.at);
            if(event(2.4))a.react(Shortcut::Paste,t,false);
            if(event(2.6)){d.at=at(-210,0);d.press(t,true);d.press(t+.0001,false);}
            if(event(3.1))d.press(t,true);
            if(t>=3.12&&t<=3.8)d.at=at(mix(-210,410,sm(3.12f,3.8f,float(t))),0);
            if(event(3.91)){d.at=at(216,0);d.press(t,false);}
            if(event(4.2)){d.at=at(-120,46);d.press(t,true);d.press(t+.0001,false);}
            if(event(4.4))a.wheel(t,4,d.at);
            if(event(4.6))a.react(Shortcut::Copy,t,false);
            if(event(5.11)){
                if(focusChange){a.writing.reset();a.writing.departed=true;}
                else {
                    d.at=at(-480,scenario==0?35:-145);a.writing.mouseAction(t,false);
                    if(scenario==4)d.press(t,true);
                }
            }
            if(scenario==4&&event(5.38)){d.at=at(-500,-133);d.press(t,false);}
            d.frame(t,a.writing.s.box,false,&contacts);
            a.writing.departed=false;
            if(t>=2.01&&t<5.08){
                CHECK(a.space.stage==TextSpace::Parked&&usableField(a.writing.s.box));
                CHECK(!TextSpace::overlaps(d.center,d.px,box)&&!d.pose.paw&&!d.pose.ball);
                CHECK(!a.motion.isDrag&&!a.motion.buttons);
                moved=std::max(moved,(waiting-d.center).len());++checks;
            }
        }
        CHECK(!a.editingButtons&&a.space.stage==TextSpace::Following);
        CHECK(!a.follow.between&&!a.follow.pursuit.behind);
        // A large pet near the top edge can only dock beside the pointer.
        // Compare with an independent fresh placement on the chosen flank.
        Follow dock;dock.edgeSide=a.follow.edgeSide;
        Pose idle;idle.yaw=d.pose.yaw;
        V expected=dock.next(8,d.at,idle,a.monitor,d.px,Pet(a.config.pet));
        if((d.center-expected).len()<.15f*scale)++returns;
        if(scenario<=1)CHECK((a.follow.pursuit.tip-d.at).len()<.15f*scale);
        ++runs;
    }
    printf("Editing: %d fields, %d protected samples, %.7f px drift while parked, %d returns.\n",runs,checks,moved,returns);
    CHECK(moved<.001f&&returns==runs);
    return contacts.report("Editor selection and focus");
}

static int testEditorTurns(){
    TractionMeter feet;
    int routes=0,backward=0;
    float yawRate=0,headRate=0;
    for(int hz:{30,60,120,240,540})for(float size:{40.f,84.f,208.f})
    for(int heading=0;heading<8;heading++)for(int path=0;path<7;path++){
        V a{440,323};
        DesktopTrace d(a,heading*pi/4,size);
        RECT box{110,210,780,462};
        feet.start();
        for(int i=0;i<6*hz;++i){
            double t=double(i)/hz;
            if(i==hz/5)d.app.writing.s.box=box;
            Pose last=d.pose;V prior=d.center;
            if(i==hz*2){
                d.app.writing.reset();
                if(path==4)d.app.writing.departed=true;
                else{
                    d.at=a+forward((path%4)*pi/2)*455;
                    if(path==5)d.press(t,true);
                    if(path==6)d.app.wheel(t,120,d.at);
                }
            }
            if(i==hz*2+4&&path==5)d.press(t,false);
            d.frame(t,d.app.writing.s.box,false,&feet);d.app.writing.departed=false;
            if(!i)continue;
            if(i==hz*2-1)CHECK(d.app.space.stage==TextSpace::Parked);
            Rig r(d.pose,XiaoHei),prev(last,XiaoHei);
            yawRate=std::max(yawRate,std::abs(angleDiff(last.yaw,d.pose.yaw))*hz);
            headRate=std::max(headRate,(r.head-prev.head).len()*hz);
            V dc=d.center-prior;
            if(dc.len()*hz>size&&dc.dot(forward(d.pose.yaw))<-.35f*dc.len())++backward;
        }
        CHECK(d.app.space.stage==TextSpace::Following&&!d.app.follow.between&&!d.app.follow.pursuit.behind);
        ++routes;
    }
    printf("Editor turns: %d routes, peak %.3f rad/s, head %.2f units/s, %d reverse runs.\n",routes,yawRate,headRate,backward);
    CHECK(!backward&&yawRate<12.002f&&headRate<560);
    return feet.report("Editor trajectories");
}

static int testClickRange(){
    int distant=0,medium=0,close=0,hidden=0,visible=0;
    double worst=0;
    float error=0;
    TractionMeter contacts;
    for(int hz:{30,60,120,165,240,540})for(float dpi:{1.f,1.5f,2.f})
    for(int dir=0;dir<8;dir++)for(int style:{1,3}){
        V q{400,480},axis=forward(pi*dir*.25f);
        DesktopTrace d(q,pi*dir*.25f,84,dpi,XiaoHei,style),control(q,pi*dir*.25f,84,dpi,XiaoHei,style);
        double contact=-1,arrival=-1;
        bool signaled=false;
        contacts.start();
        for(int i=0;i<=hz*3;i++){
            double t=double(i)/hz;
            d.at=control.at=vec(point(q+axis*(720.f*dpi*sat(float(t/.20)))));
            if(i==rnd(.30f*hz))d.press(t,true);
            if(i==rnd(.375f*hz))d.press(t,false);
            if(i==rnd(1.92f*hz)){d.press(t,true);d.press(t+.00001,false);}
            d.frame(t,{},false,&contacts);control.frame(t);
            if(i==rnd(.30f*hz)){
                CHECK(d.app.motion.clickResponse==Motion::Distant&&d.app.cue.down);
                ++distant;
            }
            if(t>.31&&t<.52){
                CHECK(d.pose.paw==0&&d.pose.hit==0&&d.app.cue.mode);
                if(d.pose.attention>.7f&&d.app.cue.pulse>0)signaled=true;
                ++visible;
            }
            if(t>=.30&&contact<0&&!d.app.follow.pursuit.behind)contact=t;
            if(t>=.30&&arrival<0&&!control.app.follow.pursuit.behind)arrival=t;
            if(t>2.55&&style==3){CHECK(!d.app.cue.mode);++hidden;}
            if(i==rnd(1.92f*hz)){
                CHECK(d.app.motion.clickResponse==Motion::Strike&&d.pose.lift>0);
                ++close;
            }
            if(d.pose.hit>.6f&&d.pose.reach==1){
                V toe=pawOnScreen(Rig(d.pose,XiaoHei),d.center,d.px/56,d.pose.left>0?0:1);
                error=std::max(error,(toe-d.at).len());
            }
        }
        CHECK(signaled&&arrival>0&&contact>0);
        worst=std::max(worst,contact-arrival);
        d.at=d.at+axis*(.32f*d.size);
        d.press(3.1,true);d.press(3.1001,false);d.frame(3.101);
        CHECK(d.app.motion.clickResponse==Motion::InStride);
        d.frame(3.19);CHECK(d.pose.scoop>.98f&&d.pose.paw==0);++medium;
    }
    printf("Range: %d far, %d medium, %d near. Extra chase %.3f ms, contact error %.6f px. Cue %d visible / %d hidden.\n",distant,medium,close,worst*1000,error,visible,hidden);
    CHECK(worst<.05001&&error<.001f);
    return contacts.report("Click range");
}

// Inspect real alpha both before and after the local fallback. A good dock
// must clear solid fur by placement alone on a normal desktop.
static int testSafeDock(){
    int poses=0,ordinary=0,occupied=0,obstructed=0,clipped=0,turns=0;
    int nearEdge=0,small=0;
    std::vector<Color> pixels;
    float shake=0;
    for(Pet kind:petOrder)for(float logical:{40.f,68.f,84.f,132.f,208.f})
    for(int dir=0;dir<8;++dir)for(int station=0;station<7;++station){
        int index=(int(kind)+dir+station+int(logical))%4;
        float dpi=1+index*.25f;
        float size=logical*dpi;
        int W=rnd((station==6?500:1920)*dpi),H=rnd((station==6?340:1080)*dpi);
        RECT screen{-W,-H,0,0};
        V stops[]={{-float(W/2),-float(H/2)},{float(-W+5),float(-H+5)},{-3,float(-H+3)},
                   {-2,-3},{float(-W+2),-3},{float(-W/2),float(-H)+.71f*size},
                   {float(-W/2),float(-H/2)}};
        V at=vec(point(stops[station]));
        DesktopTrace d(at,dir*pi/4,logical,dpi,kind,3);
        d.app.monitor.work=d.app.monitor.screen=screen;
        d.frame(0);
        int side=d.app.follow.edgeSide;
        V settled=d.center;
        for(int i=1;i<=36;i++){
            d.at=at+V{float(i%3-1),float((i/3)%3-1)};
            d.frame(i/120.);
            if(side&&side!=d.app.follow.edgeSide)++turns;
            shake=std::max(shake,(d.center-settled).len()/dpi);
        }
        d.at=at;
        int half=int(std::ceil(57.f*size/56))+5,up=int(std::ceil(70.f*size/56))+4;
        int w=2*half,h=up+int(std::ceil(58.f*size/56+15*dpi))+4;
        pixels.resize(w*h);
        for(double t:{1.,2.,5.}){
            // Fill in the rest transition, including its independent gaze.
            while(d.app.motion.t0<t-.011)d.frame(d.app.motion.t0+.01);
            d.frame(t);
            V origin=vec(point(d.center))-V{float(half),float(up)};
            d.app.artist.paint(pixels.data(),w,h,d.px,d.center-origin,d.pose,d.app.config.style());
            auto overlap=[&](unsigned opacity){
                int radius=int(std::ceil(12*dpi));
                int cx=rnd(at.x-origin.x),cy=rnd(at.y-origin.y);
                for(int y=std::max(cy-radius,0);y<std::min(cy+radius,h);++y)
                    for(int x=std::max(cx-radius,0);x<std::min(cx+radius,w);++x)
                        if((pixels[y*w+x]>>24)>=opacity)return true;
                return false;
            };
            if(station==0)++ordinary;
            else if(station==6)++small;
            else ++nearEdge;
            if(overlap(128)){
                if(station==0){
                    if(occupied++<5)printf("Dock %d %.0f dir %d %.2fx t %.1f\n",kind,logical,dir,dpi,t);
                }else ++clipped;
            }
            d.app.cue.clearTarget(pixels.data(),w,h,point(origin),dpi);
            if(overlap(1))++obstructed;
            ++poses;
        }
    }
    printf("Dock: %d poses (%d center, %d edge, %d compact), %d central / %d constrained overlaps before fallback, %d after. %.5f DIP tremor, %d flank flips.\n",poses,ordinary,nearEdge,small,occupied,clipped,obstructed,shake,turns);
    CHECK(!occupied&&!obstructed&&!turns&&shake<.001f);
    return 0;
}
