#pragma once
#include "traction.hpp"
#include "desktop-trace.hpp"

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

// Keep the same desktop state through a fast chase, abrupt stop, jitter
// while braking and a sustained reversal. Sample the final presented pose.
static int testBrakeReversal(){
    TractionMeter feet;
    int paths=0,jitters=0,turns=0;
    float maxJitter=0,maxDelay=0,maxExcess=0;
    constexpr double stop=.55,reverse=1.65,finish=2.40;
    for(int hz:{30,60,120,165,240,540})for(int pref:speedLimits)
    for(float dpi:{1.f,1.5f,2.f})for(float size:{40.f,84.f,208.f})
    for(int response:{0,1,2})for(bool held:{false,true})for(float sign:{-1.f,1.f}){
        V start{-321,489};
        float yaw=sign*pi/2,pace=RunningGait::pace(pref,size),px=size*dpi;
        DesktopTrace d(start,yaw,size,dpi);
        d.app.monitor.hz=hz;d.app.config.maxSpeed=pref;d.app.config.response=response;
        feet.start();
        bool ran=false,reversed=false;
        float arc=0;
        V stopped{};
        int locks=0,flats=0;
        for(int j=0;j<=4*hz;++j){
            double t=double(j)/hz;
            // Hold still for 100 ms, then alternate one physical pixel
            // around the stop for one second, independent of display DPI.
            float x=5.5f*sat(float((t-.25)/(stop-.25)))-8.f*sat(float((t-reverse)/(finish-reverse)));
            d.at=start+V{sign*std::round(px*x),0};
            if(t>stop+.10&&t<=reverse){d.at.x+=j%2?1.f:-1.f;++jitters;}
            if(held&&j==hz/8)d.press(t,true);
            V last=d.center;
            float prior=d.pose.yaw;
            d.frame(t,{},false,&feet);
            V delta=d.center-last;
            float span=delta.len();
            if(j&&span>.0001f){
                float cap=px*RunningGait::travelBudget(pace,1.f/hz,forward(d.pose.yaw),delta/span);
                maxExcess=std::max(maxExcess,span-cap);
                CHECK(span<=cap+.003f);
                if(t<=stop&&d.app.follow.pursuit.behind&&d.pose.step>.8f&&sign*delta.x>.95f*cap)ran=true;
            }
            if(t<=reverse){
                float error=std::abs(angleDiff(yaw,d.pose.yaw));
                CHECK(error<.001f);
                if(t>stop+.10)maxJitter=std::max(maxJitter,error);
                if(t>reverse-.10){
                    CHECK(d.pose.step<.05f&&d.app.follow.pursuit.support);
                    CHECK(!held||(d.pose.gripping&&d.pose.drag>.90f));
                }
                stopped=d.center;locks=feet.locks;flats=feet.flats;
            }else{
                // A final yaw alone would miss a second turn or a full spin.
                float step=std::abs(angleDiff(prior,d.pose.yaw));
                CHECK(step<=12.f/hz+.001f);
                arc+=step;
                bool back=sign*std::sin(d.pose.yaw)<0;
                if(back&&!reversed){
                    reversed=true;++turns;
                    maxDelay=std::max(maxDelay,float(t-reverse));
                    CHECK(t-reverse<.45);
                }
                CHECK(!reversed||back);
                if(t>=finish){
                    CHECK(std::abs(angleDiff(-yaw,d.pose.yaw))<.05f);
                    CHECK(sign*(stopped.x-d.center.x)>1.5f*px);
                    CHECK(feet.locks>locks&&feet.flats>flats);
                }
            }
        }
        CHECK(ran&&reversed&&std::abs(arc-pi)<.02f);
        CHECK(!d.app.follow.between&&!d.app.follow.pursuit.behind);
        ++paths;
    }
    printf("Brake and reverse: %d paths, %d jitter frames, peak yaw error %.6f rad, "
           "%d turns, latest heading crossing %.3f s, maximum travel excess %.6f px.\n",
           paths,jitters,maxJitter,turns,maxDelay,maxExcess);
    CHECK(jitters>0&&turns==paths);
    return feet.report("Brake and reverse");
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
                        CHECK((c-at+restingTip(forward(p.yaw))*(px/56)).len()/dpi<.20f);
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
    return testBrakeReversal();
}
