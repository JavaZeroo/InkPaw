#pragma once
// The per-frame upper bound applies to every preset, legacy and custom
// profile, including a held button. A target beyond reach stays pending.
static int testPursuit(){
    int trials=0,frames=0,catches=0;
    float peak=0;
    for(int hz:{30,60,120,144,240,360,540})
    for(float size:{40.f,84.f,208.f})for(float dpi:{1.f,1.5f,2.f})
    for(int pref:{easyFollow,autoFollow,quickFollow,0,100,350,1200,1800,2400})
    for(int direction:{0,45,90,-90,180}){
        float dt=1.f/hz,pace=RunningGait::pace(pref,size);
        CHECK(pace<=RunningGait::topPace);
        if(pref>0)CHECK(size*pace<=pref+.001f);
        Pose p;p.yaw=direction*pi/180;
        V axis=forward(p.yaw),start{13,-17};
        float cap=size*RunningGait::travelBudget(pace,dt,axis,axis)*hz;
        V end=start+axis*(cap*dpi*1.8f);
        Pursuit track;track.choose(pref,0,size);
        V last=track.place(start,dt,dpi,p);
        CHECK((last-start).len()==0&&!track.behind);
        float best=0;
        for(int j=1;j<3*hz;j++){
            V c=track.place(end,dt,dpi,p);
            float speed=(c-last).len()/(dt*dpi);
            CHECK(speed<=cap+.7f);
            CHECK((end-c).len()<=(end-last).len()+.001f);
            if(j==1)CHECK(speed<cap*.26f&&track.behind);
            best=std::max(best,speed);++frames;
            last=c;
            if(!track.behind)break;
        }
        CHECK(!track.behind&&(end-last).len()<.002f);
        CHECK(std::abs(best-cap)<.7f);
        if(size==84)peak=std::max(peak,best);
        p.gripping=true;
        V nearTarget=last-axis*(.48f*cap*dt*dpi);
        last=track.place(nearTarget,dt,dpi,p);
        CHECK(!track.behind&&(nearTarget-last).len()<.001f);
        for(int j=0;j<2*hz;j++){
            V c=track.place(start,dt,dpi,p);
            CHECK((c-last).len()/(dt*dpi)<cap+.7f);
            if(j==0)CHECK(track.behind);
            last=c;
            if(!track.behind){++catches;break;}
        }
        CHECK(!track.behind&&(start-last).len()<.002f);
        ++trials;
    }
    printf("Capped pursuit: %d normal jumps and %d held jumps, %d samples. 84px peak %.2f DIP/s.\n",
           trials,catches,frames,peak);
    CHECK(catches==trials&&peak>=1058.f&&peak<1059.f);
    return 0;
}

static int testAdaptiveSpeed(){
    int jumps=0,grips=0,quiet=0,turns=0;
    float speeds[3]{},earliest[3]{10,10,10},latest[3]{};
    for(int hz:{30,60,90,120,165,240,360,540})for(float dpi:{1.f,1.5f,2.f}){
        Monitor mon;mon.dpi=dpi;mon.screen=mon.work={-20000,-20000,20000,20000};
        V a{-321,489};float size=84,px=size*dpi;
        for(int k=0;k<3;++k){
            int pref=speedLimits[k];
            float cap=size*RunningGait::pace(pref,size);
            float achievable=std::min(cap,.322f*size*hz);
            for(int route:{0,1,2,3,4}){
                Motion m;Follow f;m.start(0,a,pi/2);m.allowShake=false;
                V last{};bool caught=false,ran=false;float peak=0;
                for(int i=0;i<=4*hz;++i){
                    double t=double(i)/hz;
                    float u=float(t)-.25f;
                    V at=a;
                    if(route==0&&u>0)at.x+=788*dpi;
                    if(route==1)at.x+=std::clamp(u*1200,0.f,720.f)*dpi;
                    if(route==2)at.x+=(std::clamp(u*2500,0.f,700.f)-std::clamp((u-.41f)*5700,0.f,870.f))*dpi;
                    if(route==3)at.x+=std::clamp(u*4200,0.f,840.f)*dpi;
                    if(route==4)at.x+=std::round(3*std::sin(tau*float(t)*4))*dpi;
                    if(route==3&&i==hz/5)m.button(t,1,true,a);
                    if(route==3&&i==hz*5/2)m.button(t,1,false,at);
                    auto p=f.sample(m,t,at,dpi,false,size,pref);
                    V c=f.next(t,at,p,mon,px,Ink);
                    if(i){
                        float v=(c-last).len()*hz/dpi;
                        peak=std::max(peak,v);
                        CHECK(v<=cap+.65f);
                        if(v>achievable*.92f&&p.run>.6f)ran=true;
                        if(route==0&&u>0&&!f.pursuit.behind&&!caught){
                            CHECK((at-c).len()<px*1.1f);
                            caught=true;
                            if(hz>=60){
                                earliest[k]=std::min(earliest[k],u);
                                latest[k]=std::max(latest[k],u);
                            }
                        }
                        if(route==2&&u>1.6f){
                            CHECK(std::abs(angleDiff(p.yaw,-pi/2))<.02f);
                            ++turns;
                        }
                        if(route==3&&u>.40f&&u<.53f){
                            CHECK(p.gripping&&f.pursuit.behind&&p.drag<.01f);
                            ++grips;
                        }
                        if(route==3&&u>1.95f&&u<2.2f){
                            CHECK(p.gripping&&!f.pursuit.behind&&p.drag>.99f);
                            ++grips;
                        }
                        if(route==4){
                            CHECK(std::abs(angleDiff(p.yaw,pi/2))<.001f&&!f.pursuit.behind);
                            ++quiet;
                        }
                    }
                    if(i==hz*4&&route!=4){
                        CHECK(!f.pursuit.behind&&p.step<.015f);
                        CHECK((c-at+restingTip(forward(p.yaw),size)*(px/56)).len()/dpi<.20f);
                    }
                    last=c;
                }
                if(route<2){
                    CHECK(ran&&peak>.985f*achievable);
                    speeds[k]=std::max(speeds[k],peak);
                }
                if(route==0)CHECK(caught);
                ++jumps;
            }
        }
    }
    CHECK(speeds[0]>528&&speeds[1]>806&&speeds[2]>1058);
    CHECK(latest[2]<earliest[1]&&latest[1]<earliest[0]);
    for(int k=0;k<3;++k){
        CHECK(latest[k]-earliest[k]<.07f);
        printf("Preset %d: peak %.2f DIP/s, 788 DIP jump settled in %.3f to %.3f s at 60 Hz or higher.\n",
               k,speeds[k],earliest[k],latest[k]);
    }
    printf("Integrated pursuit: %d paths, %d drag samples, %d tremor samples, %d reversal samples.\n",
           jumps,grips,quiet,turns);
    return 0;
}
