#pragma once
// One pixel at a time, including frames without a new mouse report.
// Cover both sides of the pull gait change as well as deep slow steps.
static int testPullTransitions(){
    struct Path {int hz;float speed;V start{-100,0};};
    const Path cases[]={
        {60,48,{640,180}},{120,48,{640,180}},{144,48},{240,48},{540,16},{540,48},
        {30,-46},{90,46.4f},{120,-46.4f},{165,46.8f},{240,47.2f},{60,-51.2f},
        {360,59.2f},{240,-60},{120,60.4f},{144,61.2f},{480,-62}
    };
    TractionMeter contacts;
    int paths=0,frames=0,repeats=0,unsupported=0;
    float minGap=10;
    for(int pet=0;pet<PetCount;++pet)for(auto path:cases){
        DesktopTrace d(path.start,path.speed<0?pi:0,40,1,Pet(pet));
        d.app.monitor.hz=path.hz;
        d.press(0,true);
        contacts.start();
        int first=-1,last=-1,landed=-1,steps[2]{};
        bool held[2]{};
        for(int j=0;j<=10*path.hz;++j){
            double t=double(j)/path.hz;
            d.at=vec(point(path.start+V{0,float(t)*path.speed}));
            d.frame(t,{},false,&contacts);
            if(first<0&&d.pose.gripping&&d.pose.drag>.999f)first=j;
            bool steady=first>=0&&j>=first+path.hz;
            for(int i=0;i<2;++i){
                bool down=d.pose.ground.contact[i+2].support;
                if(steady&&down&&!held[i]){
                    if(i==last&&++repeats<=5)
                        printf("Repeated landing: pet %d, %d Hz, %.2f px/s, %.5f s, leg %d.\n",
                               pet,path.hz,path.speed,t,i);
                    // A one-frame support swap can still alternate perfectly.
                    if(landed>=0)minGap=std::min(minGap,float(j-landed)/path.hz);
                    landed=j;last=i;++steps[i];
                }
                held[i]=down;
            }
            if(steady){
                CHECK(d.pose.gripping&&d.pose.drag>.99f);
                if(!held[0]&&!held[1])++unsupported;
                ++frames;
            }
        }
        CHECK(first>=0&&steps[0]>=2&&steps[1]>=2);
        ++paths;
    }
    printf("Pull transitions: %d paths, %d steady frames, %d unsupported frames, %d repeated landings, shortest interval %.3f ms.\n",
           paths,frames,unsupported,repeats,1000*minGap);
    CHECK(minGap>=.5f/RunningGait::maxHz);
    CHECK(!unsupported&&!repeats&&contacts.peak<.001f&&contacts.flatPeak<.001f);
    return contacts.report("Pull transitions");
}

// Measure *every* sustained drag frame. Perfect locking by itself would
// not catch feet that both become airborne on each 1-pixel report.
static int testSlowPull(){
    int paths=0,samples=0,unsupported=0,repeats=0;
    float maxSlip=0,maxAirMs=0;
    for(int hz:{30,60,120,240,540})for(float size:{40.f,84.f,208.f})
    for(int deg:{90,45,0,180,135})for(float rate:{.05f,.08f,.12f,.18f,.28f,.40f,.70f,1.f}){
        Monitor mon;mon.screen=mon.work={-7000,-3000,7000,3000};
        V a{-100,0};float angle=deg*pi/180;
        Motion m;Follow f;m.start(0,a,angle);m.rest=0;m.response=2;m.allowShake=false;
        m.button(0,1,true,a);
        int start=-1,airFrames=0,first=-1,last=-1,landings[2]{};
        V pin[2]{};bool held[2]{};
        for(int j=0;j<=hz*16;j++){
            double t=double(j)/hz;
            V at=vec(point(a+forward(angle)*(float(t)*size*rate)));
            Pose p=f.sample(m,t,at,1,false,size,quickFollow);
            V c=f.next(t,at,p,mon,size,releasePet(8));
            // The drag threshold can take several seconds to cross at
            // 2 px/s. Exclude any walking before the pickup actually begins.
            if(start<0&&p.gripping)start=j;
            if(start>=0&&j<=start+hz){
                bool supported=p.ground.contact[2].support||p.ground.contact[3].support;
                airFrames=supported?0:airFrames+1;
                maxAirMs=std::max(maxAirMs,1000.f*airFrames/hz);
            }
            if(first<0&&p.gripping&&p.drag>.999f)first=j;
            bool settled=first>=0&&j>=first+hz;
            if(first>=0&&j>first+9*hz)break;
            Rig r(p,releasePet(8));
            int support=0;
            for(auto& l:r.feet)if(!l.front){
                int i=int(l.side<0);
                V q=c+r.screen(l.pad)*(size/56.f);
                bool down=p.ground.contact[i+2].support;
                if(down&&!held[i]){
                    pin[i]=q;
                    if(settled){
                        if(i==last)++repeats;
                        last=i;++landings[i];
                    }
                }
                if(down&&settled){
                    maxSlip=std::max(maxSlip,(q-pin[i]).len());
                    ++support;
                }
                held[i]=down;
            }
            if(settled){
                CHECK(p.gripping&&p.drag>.99f);
                if(!support)++unsupported;
                ++samples;
            }
        }
        CHECK(first>=0&&landings[0]>=2&&landings[1]>=2);
        ++paths;
    }
    std::printf("Slow pull: %d paths, %d samples, %d unsupported frames, %d non-alternating steps, max displacement %.7f physical px, longest pickup flight %.2f ms.\n",
                paths,samples,unsupported,repeats,maxSlip,maxAirMs);
    CHECK(!unsupported&&!repeats&&maxSlip<.001f&&maxAirMs<135.f);
    return testPullTransitions();
}



