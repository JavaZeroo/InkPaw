#pragma once

// Equal *integer* pointer reports, translated without changing their shape.
// Large or negative virtual-desktop coordinates must not cast a deciding vote
// for a U-turn after the physical mouse has already stopped.
static int testTranslatedCourse(){
    TractionMeter meter;
    int paths=0;
    const V starts[]={{160,160},{950,740},{2490,1760},{-1290,-980}};
    for(int hz:{60,120,240})for(float dpi:{1.f,1.5f,2.f})
    for(int dir=0;dir<8;++dir)for(int len:{40,45,46,64}){
        int first=-1;
        for(V start:starts){
            float angle=std::remainder(dir*pi/4+pi,tau);
            DesktopTrace d(start,angle,84,dpi);
            V delta=vec(point(forward(dir*pi/4)*(len*dpi)));
            int turned=0;
            meter.start();
            for(int i=0;i<=hz*1.65f;++i){
                d.at=start+vec(point(delta*sm(0,hz*.1f,float(i-hz/4))));
                d.frame(double(i)/hz,{},false,&meter);
                if(std::abs(angleDiff(angle,d.pose.yaw))>pi*.5f)turned=1;
            }
            if(first<0)first=turned;
            CHECK(first==turned);
            if(len==40)CHECK(!turned);
            if(len==64)CHECK(turned);
            CHECK((d.app.follow.pursuit.tip-d.at).len()<dpi*.16f);
            ++paths;
        }
    }
    printf("Heading stability: %d translated strokes.\n",paths);
    return meter.report("Translated strokes");
}

static int testArrivalTap(){
    TractionMeter meter;
    int singles=0,interruptions=0;
    float latest=0,miss=0;
    for(int hz:{30,60,90,120,144,165,240,540})for(int button:{1,2})
    for(int mode=0;mode<7;++mode){
        // Release between frames, ordinary up, drag, move, tap again, wheel,
        // or move again just after a catch. No stale strike at the old point.
        V start{950,740},goal{950,772};
        DesktopTrace d(start,0);
        int n=rnd(hz*.1f),press=hz/4+n;
        auto& m=d.app.motion;
        int hits=0;bool touching=false,joined=false;
        meter.start();
        for(int j=0;j<=hz*1.4f;++j){
            int k=j-press;
            double t=double(j)/hz;
            d.at=start+vec(point((goal-start)*sm(0,float(n),float(k+n))));
            auto event=[&](bool down){d.app.mouseButton(t,button,down,d.at);};
            if(!k){
                event(true);
                if(mode!=1&&mode!=2)event(false);
            }
            if(k==rnd(.067f*hz)&&mode==1)event(false);
            if(k>=1&&(mode==2||mode==3||(mode==6&&joined)))d.at.x+=40;
            if(mode==2&&k==rnd(.38f*hz))event(false);
            if(k==1&&mode==4){event(true);event(false);}
            if(k==1&&mode==5)d.app.wheel(t,120,d.at);
            unsigned prior=d.app.follow.pursuit.support;
            d.frame(t,{},false,&meter);
            if(!k)CHECK(m.clickResponse==Motion::InStride);
            if(m.joined>=0&&!joined){
                CHECK(prior&~unsigned(button));
                CHECK(m.joined-m.clicked<=.1421);
                CHECK((m.clickedAt-goal).len()==0);
                joined=true;latest=std::max(latest,float(m.joined-m.clicked));
            }
            if(mode<2)CHECK(std::abs(d.pose.yaw)<.0001f);
            bool down=d.pose.hit>.60f&&d.pose.reach==1;
            if(down){
                if(!touching)++hits;
                V toe=pawOnScreen(Rig(d.pose,XiaoHei),d.center,d.px/56,button-1);
                miss=std::max(miss,(toe-goal).len());
            }
            touching=down;
        }
        CHECK(!m.buttons&&!m.isDrag&&!m.finishingStep&&d.pose.paw==0);
        if(mode<2){CHECK(joined&&hits==1);++singles;}
        else{
            if(mode==4)CHECK(hits<=1);
            else CHECK(!hits);
            if(mode==6)CHECK(joined);
            ++interruptions;
        }
    }
    printf("Arrival tap: %d hits, %d interruptions. Longest handoff %.1f ms, worst miss %.6f px.\n",
           singles,interruptions,1000*latest,miss);
    CHECK(miss<.002f);
    return meter.report("Arrival tap");
}

static int testMonitorSeams(){
    TractionMeter meter;
    float jump=0,jitter=0;
    int paths=0,walk=0;
    for(int hz:{60,120,240})for(float dpi:{1.25f,1.5f,2.f})for(int size:{40,84,208})
    for(bool vertical:{false,true})for(int dir:{1,-1})for(int route=0;route<5;++route){
        // Cross once, slowly, with a held grip, reverse mid-transition,
        // or oscillate one pixel each way while standing at the seam.
        auto axis=[&](float x){return vertical?V{500,x}:V{x,500};};
        bool wiggle=route==4;
        float distance=route==0?560.f:300.f;
        V start=axis(wiggle?(dir>0?-1.f:0.f):-dir*distance);
        DesktopTrace d(start,vertical?(dir>0?0:pi):dir*pi/2,float(size));
        d.app.config.rest=12;
        float lastPx=0;V last{};
        meter.start();
        for(int i=0;i<=hz*4;++i){
            double t=double(i)/hz;
            int j=i-hz/2;
            float u=float(j)/hz;
            if(wiggle){
                if(j>=0&&j<hz)d.at=axis((int(std::floor(j*8./hz))%2)^(dir<0)?-1.f:0.f);
                else d.at=start;
            }else{
                float progress=sm(0,route==0?.2f:1.f,u);
                if(route==3)progress-=sm(.72f,1.32f,u);
                d.at=axis(float(rnd(dir*distance*(2*progress-1))));
            }
            if(route==2&&(i==hz/4||i==hz*2))d.press(t,i==hz/4);
            auto& m=d.app.monitor;
            bool positive=(vertical?d.at.y:d.at.x)>=0;
            m.screen=m.work=positive?RECT{0,0,2304,1536}:
                vertical?RECT{0,-1440,1920,0}:RECT{-1920,0,0,1440};
            m.dpi=positive?dpi:1.f;
            d.size=size*m.dpi;
            d.frame(t,{},false,&meter);
            if(i){
                float travel=(d.center-last).len();
                jump=std::max(jump,std::abs(d.px-lastPx)/lastPx);
                if(wiggle){
                    CHECK(std::abs(d.px-lastPx)<.001f);
                    jitter=std::max(jitter,travel);
                }
                Rig rig(d.pose,XiaoHei);
                if(travel*hz>.5f&&d.pose.run<.15f&&d.pose.down<.01f&&d.pose.sit<.01f){
                    CHECK(rig.air<.001f);
                    CHECK(d.app.follow.pursuit.support!=0);
                    ++walk;
                }
            }
            last=d.center;lastPx=d.px;
        }
        CHECK(!d.app.bodyScale.moving());
        if(!wiggle)CHECK(std::abs(d.px-d.size)<.001f);
        CHECK((d.app.follow.pursuit.tip-d.at).len()<.15f*dpi);
        ++paths;
    }
    printf("Monitor seams: %d routes, %d walking frames, jitter %.6f px, peak scale step %.3f%%.\n",
           paths,walk,jitter,100*jump);
    CHECK(jitter<.001f&&jump<.043f&&walk>paths);
    return meter.report("Monitor seams");
}

static int testInterruptedStroke(){
    // One input interval is long enough for a tap to have reached the floor.
    // The press turns into a drag during that interval. Do not synthesize an
    // impact at the new pointer position, even if no intermediate frame ran.
    TractionMeter meter;
    int paths=0;
    for(float dpi:{1.f,1.5f,2.f})for(int dir=0;dir<8;++dir)
    for(int button:{1,2})for(double age:{.027,.062,.11,.19})for(int n:{12,64,240}){
        V start{160,450};
        DesktopTrace d(start,dir*pi/4,84,dpi);
        meter.start();
        for(int j=0;j<30;++j)d.frame(j/120.,{},false,&meter);
        d.app.mouseButton(.25,button,true,start);
        d.frame(.25,{},false,&meter);
        d.frame(.25+age,{},false,&meter);
        Pose last=d.pose;
        d.at=start+vec(point(forward(dir*pi/4+1.7f)*(n*dpi)));
        double next=.25+age+.15;
        d.frame(next,{},false,&meter);
        CHECK(d.app.motion.isDrag&&d.pose.fixedPress);
        CHECK(d.pose.hit<=last.hit+.0001f&&d.pose.reach<=last.reach+.0001f);
        CHECK((d.pose.pressPoint-start).len()<.0001f);
        for(int j=1;j<=90;++j){
            double t=next+j/120.;
            if(j==47)d.app.mouseButton(t,button,false,d.at);
            d.frame(t,{},false,&meter);
            if(j>=10)CHECK(!d.pose.paw&&!d.pose.hit);
        }
        ++paths;
    }
    printf("Tap becoming a drag: %d interrupted strokes after 150 ms stalls.\n",paths);
    return meter.report("Interrupted strokes");
}

static int testLiveResize(){
    // Include a temporary stall while the user changes the size, and a
    // second reversal before the first size transition has completed.
    TractionMeter meter;
    int paths=0;
    for(int hz:{30,60,120,240})for(float dpi:{1.f,1.5f,2.25f})
    for(int dir=0;dir<8;++dir)for(bool drag:{false,true}){
        DesktopTrace d({-900,700},dir*pi/4,208,dpi,Pet(paths%PetCount));
        d.app.config.rest=12;
        meter.start();
        float last=0;
        for(int j=0;j<=hz*5;j++){
            double t=double(j)/hz;
            if(t>.92&&t<1.025)continue;
            int size=t<.45?208:t<1.25?40:t<1.47?132:t<1.81?52:208;
            d.app.config.size=size;
            d.size=std::min(432.f,size*dpi);
            d.at=vec(point(V{-900,700}+forward(dir*pi/4)*(420.f*sm(.29f,2.53f,float(t)))));
            if(drag&&(j==hz/4||j==3*hz))d.press(t,j==hz/4);
            d.frame(t,{},false,&meter);
            if(j)CHECK(std::abs(d.px-last)<.043f*last);
            CHECK(d.px<=d.app.bodyScale.pixels.reserve+.001f);
            last=d.px;
        }
        CHECK(!d.app.bodyScale.moving()&&std::abs(d.size-d.px)<.001f);
        ++paths;
    }
    printf("Live resize: %d running and dragging paths.\n",paths);
    CHECK(meter.stretch<37);
    return meter.report("Live resize");
}
