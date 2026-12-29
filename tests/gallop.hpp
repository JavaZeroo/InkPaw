#pragma once
// Measurements are made from the final, projected paw joints. Count every
// consecutive pair of support frames, not just the nominal stance interval.
struct FootMeasure {
    V previous[4]{},center{};
    bool flat[4]{},raised[4]{};
    int samples=0,airborne=0,contacts[4]{};
    double slip=0,distance=0;
    float peak=0,reach=0;
    void observe(const Rig& rig,V c,float px,float dpi,bool count){
        bool any=false;
        for(const auto& leg:rig.feet){
            int j=(leg.front?0:2)+int(leg.side<0);
            V toe=c+rig.screen(leg.pad)*(px/56.f);
            bool down=std::abs(leg.pad.z-3.42f)<.0005f&&rig.air<.0005f;
            if(count&&down&&!flat[j])++contacts[j];
            if(count&&down&&flat[j]){
                float d=(toe-previous[j]).len()/dpi;
                slip+=d;distance+=(c-center).len()/dpi;
                peak=std::max(peak,d);++samples;
            }
            if(count&&leg.pad.z>4.5f)raised[j]=true;
            if(count)reach=std::max(reach,std::abs(leg.pad.f-leg.root.f));
            previous[j]=toe;flat[j]=down;
            any|=down;
        }
        if(count&&!any)++airborne;
        center=c;
    }
    double ratio()const{return slip/std::max(.00001,distance);}
};
static int testRunPaws(){
    double slip=0,support=0,frames=0;
    int tests=0,pairs=0,bad=0;
    float worst=0,worstCadence=0,fastest=0,maxReach=0,maxSlide=0;
    for(int hz:{30,60,90,120,144,165,240,360,540})
    for(float size:{40.f,84.f,208.f})for(float dpi:{1.f,1.5f,2.f})
    for(int preference:speedLimits)
    for(int angle:{0,35,60,90,135,180,-45,-90})for(float rate:{3.3f,4.5f,5.9f,9.2f,18.f}){
        Monitor mon;mon.dpi=dpi;mon.screen=mon.work={-30000,-30000,30000,30000};
        V origin{-460,211};V axis=forward(angle*pi/180);
        Motion m;Follow f;FootMeasure meter;m.start(0,origin,angle*pi/180);
        float prevPhase=0,peak=0,cycles=0;
        V previous{};double traveled=0;
        for(int j=0;j<=hz*3;++j){
            double t=double(j)/hz;
            V at=vec(point(origin+axis*(size*rate*dpi*float(t))));
            auto p=f.sample(m,t,at,dpi,false,size,preference);
            V c=f.next(t,at,p,mon,size*dpi,Ink);
            Rig rig(p,Ink);
            bool record=j>hz;
            if(record){
                float d=(c-previous).len()/dpi;
                float tick=std::remainder(p.phase-prevPhase,1.f);
                CHECK(tick>=-.0001f&&tick*hz<RunningGait::maxHz+.004f);
                CHECK(d*hz<=size*RunningGait::pace(preference,size)+2.f);
                CHECK(p.step>.93f&&p.run>.30f);
                peak=std::max(peak,d*hz);cycles+=tick;traveled+=d;
                ++frames;
            }
            meter.observe(rig,c,size*dpi,dpi,record);
            previous=c;prevPhase=p.phase;
        }
        for(bool lift:meter.raised)CHECK(lift);
        // A 42 ms stance can fit in a single video frame at 30 Hz.
        // Require a landing for each actual cycle of each leg (one
        // partial cycle at each end), plus measured contact pairs.
        for(int n:meter.contacts)CHECK(n>=int(cycles)-1&&n<=int(cycles)+2);
        CHECK(meter.samples>0&&meter.airborne>.25f*hz);
        float safe=RunningGait::travelBudget(RunningGait::pace(preference,size),1.f/hz,axis,axis)*hz;
        float expected=size*std::min(rate,safe);
        CHECK(std::abs(traveled*.5/expected-1)<.012);
        CHECK(cycles>5&&cycles<=2*RunningGait::maxHz+.003f);
        CHECK(traveled/cycles<=size*RunningGait::maxStride*1.01f);
        maxSlide=std::max(maxSlide,meter.peak);
        if(meter.peak>.004f&&bad++<6)
            std::printf("Excess slip %.4f%% at %d Hz, %d deg, dpi %.1f, size %.0f, pace %.1f.\n",
                    100*meter.ratio(),hz,angle,dpi,size,rate);
        worst=std::max(worst,float(meter.ratio()));
        maxReach=std::max(maxReach,meter.reach);
        worstCadence=std::max(worstCadence,cycles*.5f);
        if(size==84)fastest=std::max(fastest,peak);
        slip+=meter.slip;support+=meter.distance;pairs+=meter.samples;
        ++tests;
    }
    std::printf("Running: %d paths, %.0f frames, %d successive contacts, weighted slip %.4f%%, worst %.4f%% (%d outliers). Max %.3f Hz, 84px peak %.2f DIP/s, reach %.2f.\n",
        tests,frames,pairs,100*slip/support,worst*100,bad,worstCadence,fastest,maxReach);
    printf("Maximum per-contact displacement on straight paths %.7f DIP.\n",maxSlide);
    CHECK(bad==0&&slip<support*.00005&&maxReach<36);
    return 0;
}
static int testRunTransitions(){
    int paths=0,checks=0,outliers=0;
    double slip=0,dist=0;
    float maxSlip=0,maxStep=0,maxExtent=0,maxSlide=0;
    for(int hz:{30,60,120,165,240,540})for(float dpi:{1.f,1.5f,2.f})for(int response:{0,1,2})
    for(float size:{40.f,84.f,208.f})for(int angle:{0,45,90,135,-90})for(int mode:{0,1,2}){
        Monitor mon;mon.dpi=dpi;mon.screen=mon.work={-13000,-10000,13000,10000};
        V origin{-139,300},axis=forward(angle*pi/180);
        Pet kind=(angle==45||angle==135)?Tabby:Ink;
        Motion m;Follow f;m.start(0,origin,angle*pi/180);
        m.response=response;m.allowShake=false;
        FootMeasure meter;
        V last{},to{};float px=size*dpi;
        float everRan=0;
        for(int j=0;j<=hz*4;++j){
            float u=float(j)/hz-.25f;
            float offset=std::clamp(u*14.28f,0.f,8.57f);
            if(mode==1)offset-=std::clamp((u-.895f)*14.4f,0.f,8.f);
            if(mode==2)offset=u<=0?0:9.4f;
            V at=vec(point(origin+axis*(offset*px)));
            double t=double(j)/hz;
            auto p=f.sample(m,t,at,dpi,false,size,autoFollow);
            V c=f.next(t,at,p,mon,px,kind);
            Rig rig(p,kind);
            if(j){
                V delta=(c-last)/dpi;
                float speed=delta.len()*hz;
                CHECK(speed<RunningGait::normalPace*size+.7f);
                if(u>2.98f)CHECK(speed<2);
                maxStep=std::max(maxStep,speed/size);++checks;
            }
            everRan=std::max(everRan,p.run);
            // Keep the full start, reversal, braking and final foot collection.
            // The later deliberate sit moves the paws under the chest.
            meter.observe(rig,c,px,dpi,p.sit<.001f);
            if(j==hz*4){
                CHECK(!f.pursuit.behind&&p.step<.02f&&p.run<.01f);
                float yaw=mode==1?angle*pi/180+pi:angle*pi/180;
                CHECK(std::abs(angleDiff(yaw,p.yaw))<.05f);
                to=at-restingTip(forward(p.yaw),size)*(px/56.f);
                CHECK((to-c).len()/dpi<.2f);
            }
            last=c;
        }
        CHECK(everRan>.88f&&meter.samples>4);
        maxSlide=std::max(maxSlide,meter.peak);
        if(meter.peak>.004f&&outliers++<5)
            printf("Dynamic slip %.2f%% @ %dHz %.1f dpi %.0f px heading %d response %d mode %d\n",100*meter.ratio(),hz,dpi,size,angle,response,mode);
        maxSlip=std::max(maxSlip,float(meter.ratio()));maxExtent=std::max(maxExtent,meter.reach);
        slip+=meter.slip;dist+=meter.distance;++paths;
    }
    printf("Turns and stops: %d paths, %d frames, slip %.3f%%, worst %.3f%%, %d outliers. Peak %.3f sizes/s, toe reach %.1f.\n",
        paths,checks,100*slip/dist,100*maxSlip,outliers,maxStep,maxExtent);
    printf("Maximum per-contact displacement on starts and turns %.7f DIP.\n",maxSlide);
    CHECK(slip<dist*.00005&&outliers==0);
    return 0;
}

// Exercise the real entry point with the default speed mode. On a wake,
// strike or release the body must not run ahead of the recovering feet.
static int testRunInterruptions(){
    int trials=0,grips=0;
    float still=0,peak=0;
    for(int hz:{30,60,120,165,240,540})for(int mode:{0,1,2,3})
    for(float dpi:{1.f,1.5f,2.f})for(float size:{40.f,84.f,208.f}){
        Monitor mon;mon.dpi=dpi;mon.screen=mon.work={-11000,-7000,11000,7000};
        float px=size*dpi;
        V a{91,-308},b=a+V{9.f*px,0},last{};
        Motion m;Follow f;m.start(0,a,pi/2);m.rest=2;
        int start=mode==0?hz*2:mode==1?hz*5:hz/3;
        int event=hz/3,release=hz/2;
        bool alert=false,ran=false;
        float slide=0;
        for(int j=-start;j<=3*hz;++j){
            double t=double(start+j)/hz;
            V pt=j>0?b:a;
            if(mode==2&&j==event){
                m.button(t,1,true,pt);m.button(t+.0001,1,false,pt);
            }
            if(mode==3){
                if(j==0)m.button(t,1,true,a);
                if(j>0&&j<release)pt=a+V{float(j)*px*6/hz,0};
                if(j==release)m.button(t,1,false,a+V{px*3,0});
                if(j>=release)pt=a;
            }
            auto p=f.sample(m,t,pt,dpi,false,size,autoFollow);
            V c=f.next(t,pt,p,mon,px,Ink);
            CHECK(p.maxPace==RunningGait::normalPace);
            if(j==0&&mode==0)CHECK(p.sit>.96f);
            if(j==0&&mode==1)CHECK(p.sleep>.96f&&p.down>.96f);
            if(j>0){
                float d=(c-last).len()/dpi;
                if(p.gripping){
                    CHECK(mode==3&&j<release&&d*hz/size<RunningGait::normalPace+.025f);
                    if(j>hz/3){
                        CHECK(!f.pursuit.behind&&p.drag>.99f&&std::abs(d*hz/size-6)<.15f);
                        ++grips;
                    }
                }else{
                    float v=d*hz/size;
                    CHECK(v<RunningGait::normalPace+.025f);
                    peak=std::max(peak,v);
                    if(p.paw>=.985f||p.down>=.11f||p.sit>=.19f||p.stretch>=.075f)slide+=d;
                }
                if(mode==2&&j>=event&&j<event+.32f*hz){
                    CHECK(m.clickResponse==Motion::Distant&&p.paw==0&&p.lift==0&&p.hit==0);
                    CHECK(std::abs(angleDiff(p.yaw,pi/2))<.001f);
                    if(p.attention>.6f&&p.step>.8f)alert=true;
                }
                if(j>.6f*hz&&p.run>.91f&&p.ground.weight>.99f)ran=true;
            }
            if(j==3*hz){
                CHECK(!f.pursuit.behind&&p.step<.01f&&p.run<.01f);
                CHECK((c-pt+restingTip(forward(p.yaw),size)*(px/56.f)).len()/dpi<.15f);
            }
            last=c;
        }
        CHECK(ran&&(mode!=2||alert));
        still=std::max(still,slide);
        ++trials;
    }
    printf("Waking, rising, swatting and releasing: %d paths, %d grips. Maximum supported slide %.4f DIP. Peak %.3f sizes/s.\n",
        trials,grips,still,peak);
    CHECK(grips>0&&still<.2f);
    return 0;
}

static int testRunCurves(){
    int trials=0,frames=0,rotations=0;
    double slip=0,dist=0;
    float reach=0,maxSlide=0;
    for(int hz:{30,60,120,165,240,540})for(float size:{40.f,84.f,208.f})
    for(float dpi:{1.f,1.5f,2.f})for(int route:{0,1,2,3}){
        Monitor mon;mon.screen=mon.work={-2300,-1300,2300,1300};mon.dpi=dpi;
        Motion m;Follow f;FootMeasure meter;
        V a{235,-120},prev{};
        m.start(0,a,pi/2);m.allowShake=false;
        for(int j=0;j<=hz*8;j++){
            double t=double(j)/hz;
            float u=std::max(0.f,float(t)-.25f);
            V delta{};
            if(route==0)delta={350*std::sin(tau*u*.73f),308*(1-std::cos(tau*u*.73f))};
            if(route==1)delta={162*std::sin(tau*u*.47f),132*std::sin(tau*u*.83f)};
            if(route==2)delta={std::min(760.f,u*140),35*std::sin(tau*u*.45f)};
            if(route==3)delta={13*std::sin(tau*u*1.3f),0};
            V at=vec(point(a+delta*dpi));
            Pose p=f.sample(m,t,at,dpi,false,size,autoFollow);
            V c=f.next(t,at,p,mon,size*dpi,Ink);
            if(j>0)CHECK((c-prev).len()*hz/(size*dpi)<RunningGait::normalPace+.035f);
            if(route==3)CHECK(std::abs(angleDiff(p.yaw,pi/2))<.0001f);
            if(route==0&&j>hz&&p.run>.8f)++rotations;
            meter.observe(Rig(p,Ink),c,size*dpi,dpi,j>hz/4&&p.sit<.001f);
            prev=c;++frames;
        }
        CHECK(meter.samples>0);
        slip+=meter.slip;dist+=meter.distance;
        reach=std::max(reach,meter.reach);maxSlide=std::max(maxSlide,meter.peak);++trials;
    }
    printf("Curves: %d paths, %d frames, %d fast arc samples, slip %.3f%%, reach %.2f.\n",
            trials,frames,rotations,100*slip/dist,reach);
    printf("Maximum per-contact displacement on curves %.7f DIP.\n",maxSlide);
    CHECK(rotations>.06*frames&&slip<dist*.00005&&reach<37&&maxSlide<.004f);

    int previews=0;
    for(int k=0;k<PetCount;k++)for(int angle=0;angle<16;angle++){
        V dir=forward(angle*pi/8);
        float len=56*RunningGait::maxStride*RunningGait::projection(dir);
        FootMeasure meter;
        for(int j=0;j<=120;j++){
            float cycle=float(j)/120;
            Pose p=sample(Run,cycle*lengths[Run],angle*pi/8);
            Gallop::preview(p,Pet(k));
            meter.observe(Rig(p,Pet(k)),dir*(cycle*len),56,1,j>0);
            ++previews;
        }
        CHECK(meter.samples>45&&meter.ratio()<.001f&&meter.airborne>18);
        for(int n:meter.contacts)CHECK(n==1);
    }
    printf("PASS: %d natural run preview poses, four independent touchdowns per stride.\n",previews);
    return 0;
}
