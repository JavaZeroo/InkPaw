#include "../src/render.hpp"
#include <array>
#include <cassert>
#include <cmath>
#include <cstdio>
#include <vector>
#include <set>
using namespace ink;
#define REQUIRE(v) do{if(!(v)){std::fprintf(stderr,"Check failed on line %d: %s\n",__LINE__,#v);return 1;}}while(false)

#include "shortcuts.hpp"
#include "turning.hpp"

int testMotion(){
    for(int fps:{30,60,90,119,144,165,240,360,540}){
        Motion m;
        V q{20,30};m.start(0,q);Pose p;
        for(int i=1;i<=16*fps;++i){
            p=m.update(i/double(fps),q);
            if(i==3*fps)REQUIRE(p.sit>.98f&&p.down<.01f);
            if(i==15*fps)REQUIRE(p.down>.99f&&p.sleep>.99f);
        }
        p=m.update(16.015,{22,30});
        REQUIRE(p.down>.95f&&p.sleep>.95f&&m.woken<0);
        p=m.update(16.06,{26,30});REQUIRE(p.down>.95f&&m.woken>0);
        p=m.update(17.65,{27,30});REQUIRE(p.stretch>.75f);
        p=m.update(18.88,{27,30});REQUIRE(p.down==0&&p.stretch==0&&p.sleep==0);
        m.start(0,q);m.rest=0;
        p=m.update(140,q);REQUIRE(p.sleep==0&&p.down==0);
        m.start(0,q);
        for(int i=1;i<=fps;i++){
            p=m.update(double(i)/fps,q+V{180.f*i/fps,0});
        }
        REQUIRE(p.step>.99f&&p.run<.01f&&std::abs(p.yaw-pi*.5f)<.02f);
        for(int i=fps+1;i<=2*fps;i++)p=m.update(double(i)/fps,q+V{180+1400.f*(i-fps)/fps,0});
        REQUIRE(p.step>.99f&&p.run>.985f);
        REQUIRE(m.shaken<0);
        for(int i=2*fps+1;i<=3*fps;i++)p=m.update(double(i)/fps,q+V{1580,0});
        REQUIRE(p.step<.005f&&p.run<.005f);
        m.start(0,q);m.button(.01,1,true,q);m.button(.018,1,false,q);
        p=m.update(.115,q);REQUIRE(p.left&&!p.right&&p.lift>.96f);
        p=m.update(.193,q);REQUIRE(p.left&&p.hit>.95f);
        p=m.update(.5,q);REQUIRE(!p.left&&!p.right);
        m.button(.61,2,true,q);p=m.update(.721,q);REQUIRE(!p.left&&p.right&&p.lift>.96f);
        m.button(.78,1,true,q);p=m.update(.91,q);REQUIRE(p.left&&p.right&&p.lift>.96f);
        m.button(1.,2,false,q);m.button(1.,1,false,q);
        m.button(1.21,4,true,q);p=m.update(1.35,q);REQUIRE(p.left&&p.right);
        m.button(1.42,4,false,q);
        m.start(0,q);m.button(.025,1,true,q);
        for(int i=1;i<=fps;i++)p=m.update(.03+double(i)/fps,q+V{float(i)*.9f,6});
        REQUIRE(p.drag>.99f&&p.stretch>.99f&&m.isDrag);
        m.button(1.1,1,false,q);
        for(int i=0;i<fps;i++)p=m.update(1.1+double(i)/fps,q);
        REQUIRE(p.drag<.005f&&!m.isDrag);
        m.start(0,q);m.scroll(0,120);p=m.update(.32,q);REQUIRE(p.ball>.99f&&std::abs(p.roll+pi)<.01f);
        m.scroll(.42,-120);m.update(.641,q);p=m.update(.95,q);REQUIRE(p.ball>.99f&&p.roll>0);
        p=m.update(1.7,q);REQUIRE(p.ball==0);
        m.start(0,q);
        for(int i=1;i<=fps;i++)p=m.update(double(i)/fps,q,1,true);
        REQUIRE(p.load>.98f&&p.sit>.97f);
        for(int i=fps+1;i<=2*fps;i++)p=m.update(double(i)/fps,q);
        REQUIRE(p.load<.001f&&p.sit<.01f);
        m.voice(2.2);p=m.update(2.5,q);REQUIRE(p.say>.93f&&p.meow>.73f&&m.wantSound);
        for(int test:{0,1,2,3,4}){
            m.start(0,q);m.allowShake=test!=4;
            if(test==3)m.button(0,1,true,q);
            for(int i=1;i<=fps*2;i++){
                float t=float(i)/fps;
                float amp=test==0?2.f:test==1?19.f:103.f;
                p=m.update(t,q+V{amp*std::sin(t*tau*4.18f),0});
            }
            if(test==0||test>=3)REQUIRE(m.shaken<0);
            if(test==1)REQUIRE(m.shaken>0&&m.shakeClip==Purr);
            if(test==2)REQUIRE(m.shaken>0&&m.shakeClip==Dizzy);
        }
    }
    std::puts("PASS: idle, sleep, wake, walk, run, short clicks, three buttons, drag, roll queue, load, voice and shake across 9 update rates.");
    return 0;
}
int testStability(){
    int stationary=0,slow=0,reverse=0;
    float maxError=0, maxTurn=0;
    for(int hz:{30,60,90,120,144,165,240,360,540}){
        for(float scale:{1.f,1.25f,1.5f,2.f})for(float size:{40.f,84.f,208.f}){
            Motion pet,reference;V initial{-660,448};
            pet.start(0,initial);reference.start(0,initial);
            pet.rest=reference.rest=6;
            Pose p;
            for(int i=1;i<=9*hz;++i){
                float t=float(i)/hz;
                V noise{std::round(1.85f*std::sin(7*tau*t)),std::round(1.7f*std::cos(4*tau*t))};
                V at=initial+noise*scale;
                p=pet.update(t,at,scale,false,size);
                Pose noNoise=reference.update(t,initial,scale,false,size);
                V center=at-p.trail*(size*scale/56);
                maxError=std::max(maxError,(center-initial).len()/scale);
                REQUIRE((center-initial).len()/scale<.002f);
                REQUIRE(std::abs(p.yaw-noNoise.yaw)<.0002f&&p.step<.001f);
                REQUIRE(p.sit==noNoise.sit&&p.down==noNoise.down&&p.sleep==noNoise.sleep);
                REQUIRE(pet.shaken<0&&pet.woken<0);
                stationary++;
            }
            REQUIRE(p.sleep>.99f);
            // A click at the last exact mouse position still wakes it.
            pet.button(9.002,1,true,initial);
            pet.button(9.006,1,false,initial);
            p=pet.update(9.18,initial,scale,false,size);
            REQUIRE(p.hit>.65f&&p.sleep==0);
            for(float rate:{8.f,22.f,90.f}){
                pet.start(0,initial);
                for(int i=1;i<=4*hz;++i){
                    float t=float(i)/hz;
                    V at=initial+V{std::floor(rate*t),std::round(.95f*std::sin(tau*4.f*t))}*scale;
                    p=pet.update(t,at,scale,false,size);
                    if(i>3*hz){
                        REQUIRE(std::abs(angleDiff(p.yaw,pi*.5f))<.24f);
                        REQUIRE(p.sit<.1f&&p.trail.len()*size/56<13);
                    }
                    slow++;
                }
            }
            pet.start(0,initial);
            float yaw=pet.angle;
            for(int i=1;i<=hz*2;++i){
                float t=float(i)/hz;
                V at=initial+V{(t<1?t:2-t)*530,std::sin(67*t)}*scale;
                p=pet.update(t,at,scale,false,size);
                float rate=std::abs(angleDiff(yaw,p.yaw))*hz;
                maxTurn=std::max(maxTurn,rate);
                REQUIRE(rate<16.23f);
                if(t>.55&&t<1)REQUIRE(std::abs(angleDiff(p.yaw,pi/2))<.12f);
                if(t>1.46)REQUIRE(std::abs(angleDiff(p.yaw,-pi/2))<.12f);
                if(t>.6&&t<1)REQUIRE(p.trail.len()*size/56<19);
                yaw=p.yaw;reverse++;
            }
        }
    }
    for(int hz:{30,60,120,165,240,540}){
        float lag[3]{};
        for(int response:{0,1,2}){
            Motion m;m.start(0,{});m.response=response;m.rest=2;
            Pose p;
            for(int i=1;i<=hz*5;++i){
                double t=double(i)/hz;
                V at{float(160*std::min(1.,t)),0};
                p=m.update(t,at,1,false,84);
                if(i==hz)lag[response]=p.trail.x;
                if(i==hz*2)REQUIRE(p.sleep==0&&p.down==0&&p.step<.01f);
            }
            REQUIRE(p.sleep>.99f);
            p=m.update(5.02,{161,1},1,false,84);
            REQUIRE(p.sleep>.99f&&m.woken<0);
            p=m.update(5.05,{180,0},1,false,84);
            REQUIRE(m.woken>5);
        }
        REQUIRE(lag[0]>lag[1]+.88f&&lag[1]>lag[2]+.88f);
    }
    std::printf("PASS: %d tremor, %d slow, %d direction samples, max noise displacement %.4f px, max turn %.2f rad/s.\n",
                stationary,slow,reverse,maxError,maxTurn);
    return 0;
}
int testGait(){
    // Measure screen-space foot slip, not just a phase variable.
    float slip=0;
    int checks=0;
    for(auto clip:{Walk,Run}){
        float stride=clip==Walk?walkStride:runStride;
        float duty=clip==Walk?walkContact:runContact;
        for(auto animal:{Ink,Tabby})for(bool front:{false,true})for(float side:{-1.f,1.f}){
            float phase=clip==Walk?-(front?0:.552f)-(side>0?0:.5f):
                         (front?.53f:.085f)-side*.014f;
            float at=0;
            for(int i=0;i<=80;i++){
                float u=duty*i/80;
                auto p=sample(clip,fract(phase+u)*lengths[clip],pi/2);
                Rig r(p,animal);
                for(auto& leg:r.feet)if(leg.front==front&&leg.side==side){
                    float x=r.screen(leg.pad).x+56*stride*u;
                    if(i==0)at=x;
                    slip=std::max(slip,std::abs(x-at));
                    REQUIRE(std::abs(leg.pad.z-3.42f)<.001f);
                    REQUIRE(r.air<.001f);
                    checks++;
                }
            }
        }
    }
    REQUIRE(slip<.001f);
    int flights=0;bool lifted=false;
    for(int i=0;i<720;++i){
        Rig r(sample(Run,i*lengths[Run]/720,pi/2),Ink);
        if(r.air>.1f&&!lifted)flights++;
        lifted=r.air>.1f;
        auto walk=Rig(sample(Walk,i*lengths[Walk]/720,pi/2),Ink);
        int stands=0;
        for(auto& f:walk.feet)if(f.pad.z<3.421f)stands++;
        REQUIRE(stands>=2);
    }
    REQUIRE(flights==3); // The gathered phase crosses the cycle boundary.
    auto at=[](Clip c,float u){return sample(c,lengths[c]*u,-pi/4);};
    REQUIRE(at(Lie,0).sit==0&&at(Lie,.31f).sit>.99f&&at(Lie,.31f).down==0);
    REQUIRE(at(Lie,.71f).down>.79f&&at(Lie,.71f).sleep==0);
    REQUIRE(at(Lie,.99f).sleep>.99f);
    REQUIRE(at(Wake,.17f).down>.98f&&at(Wake,.17f).peek>.97f&&at(Wake,.17f).sleep<.01f);
    REQUIRE(at(Wake,.55f).stretch>.99f&&at(Wake,.96f).stretch<.01f);
    std::printf("PASS: %d stance samples (walk & run), maximum drift %.6f, flight and rest transitions.\n",checks,slip);
    return 0;
}
int testChase(){
    int totals=0;
    for(int hz:{30,60,90,120,144,165,240,360,540}){
        for(float scale:{1.f,1.25f,1.5f,2.f})for(float size:{40.f,84.f,208.f}){
            Motion m;m.start(0,{});Pose p;
            for(int i=1;i<=hz;i++){
                float t=float(i)/hz;
                p=m.update(t,{3*size*scale*t,0},scale,false,size);
                REQUIRE(p.trail.x>=0&&p.trail.x<20);
                totals++;
            }
            // Effective time constant at constant speed, plus the spatial
            // deadband. Check the same physical lag at all sizes and DPIs.
            float radius=std::clamp(.045f*size,3.45f,4.5f);
            float cut=std::clamp(1.82f+.0115f*3*size,1.82f,7.8f);
            REQUIRE(std::abs(p.trail.x-56*(radius/size+3/(tau*cut)))<.03f);
            auto prev=p.trail.x;
            for(int i=1;i<=hz;i++){
                p=m.update(1.+double(i)/hz,{3*size*scale,0},scale,false,size);
                REQUIRE(p.trail.x<=prev+.001f);prev=p.trail.x;
            }
            REQUIRE(p.trail.x<.01f&&p.step<.008f);
            p=m.update(2.004,{9*size*scale,0},scale,false,size);
            REQUIRE(p.trail.len()<=126.01f);
            m.button(2.009,1,true,{9*size*scale,0});
            p=m.update(2.019,{9*size*scale+13,0},scale,false,size);
            REQUIRE(p.trail.len()<=5.05f&&m.isDrag);
            m.start(0,{});m.precise=true;
            p=m.update(.014,{size*scale,0},scale,false,size);
            REQUIRE(p.trail.len()<=15.13f);
        }
        Motion m;Pose p;m.start(0,{});
        p=m.update(15,{});REQUIRE(p.sleep>.99f);
        for(int i=1;i<=hz;i++)p=m.update(15.+double(i)/hz,{float(880*i)/hz,0});
        REQUIRE(p.down==0&&p.stretch==0&&p.run>.98f);
        m.start(0,{});m.scroll(0,120);
        for(int i=1;i<=hz*3;i++){
            double t=double(i)/hz;
            if(i%std::max(1,hz/12)==0)m.scroll(t,t>1.1?-120:120);
            p=m.update(t,{});
            if(t>.14&&t<.50)REQUIRE(p.ball>.999f);
            if(t>.64)REQUIRE(p.ball==0);
        }
        m.button(3.02,1,true,{});p=m.update(3.13,{});
        REQUIRE(p.ball==0&&p.left);
    }
    std::printf("PASS: %d chase samples, 4 scales, high-speed wake, continuous wheel, precise grip, interrupted roll.\n",totals);
    return 0;
}
int testPull(){
    int framesTested=0;
    for(int hz:{30,60,90,120,144,165,240,360,540}){
        for(float size:{40.f,84.f,208.f}){
            Motion m;m.start(0,{});m.button(0,1,true,{});
            bool raised[2]={};float phase=0,cycles=0;
            for(int i=1;i<=hz*3;++i){
                double t=i/double(hz);
                auto p=m.update(t,{float(t)*size,0},1,false,size);
                if(i>hz){
                    REQUIRE(p.pull>.985f&&p.drag>.985f&&p.step<.01f);
                    Rig r(p,Ink);int planted=0;
                    for(auto& leg:r.feet){
                        if(leg.front){
                            REQUIRE(std::abs(leg.pad.f-24.5f)<.025f);
                            REQUIRE(std::abs(leg.pad.z-3.42f-gripLift)<.015f);
                        }else{
                            if(leg.pad.z<3.46f)planted++;
                            if(leg.pad.z>9)raised[leg.side>0]=true;
                        }
                    }
                    REQUIRE(planted>=1);
                    cycles+=fract(p.pullPhase-phase);
                    framesTested++;
                }
                phase=p.pullPhase;
            }
            REQUIRE(raised[0]&&raised[1]);
            REQUIRE(std::abs(cycles-2.f/pullStride)<.012f);
            Pose stopped;
            for(int i=1;i<=hz;i++)
                stopped=m.update(3+i/double(hz),{3*size,0},1,false,size);
            REQUIRE(stopped.drag>.999f&&stopped.pull<.001f);
            for(auto& leg:Rig(stopped,Ink).feet)
                REQUIRE(std::abs(leg.pad.z-3.42f-(leg.front?gripLift:0))<.01f);
            for(int i=1;i<=hz;++i)
                stopped=m.update(4+i/double(hz),{(3.f-2.f*i/hz)*size,0},1,false,size);
            REQUIRE(stopped.pull>.99f&&stopped.yaw<-1.5f);
            // Tremor at the end of a drag can move the pointer by a few
            // pixels. The stationary hind feet must not keep cycling.
            for(int i=1;i<=2*hz;++i){
                float q=float(i)/hz;
                stopped=m.update(5.+i/double(hz),{size+std::round(1.8f*std::sin(29*q)),std::round(1.7f*std::cos(17*q))},1,false,size);
                if(i>hz)REQUIRE(stopped.drag>.999f&&stopped.pull<.02f);
            }
            m.button(7.001,1,false,{size,0});
            for(int i=1;i<=hz;++i)stopped=m.update(7+i/double(hz),{size,0},1,false,size);
            REQUIRE(stopped.pull<.001f&&stopped.drag<.001f);
        }
    }
    float worstSlip=0;
    for(int item=0;item<petCatalog.size();item++){
        Pet pet=petCatalog[item];
        for(float side:{-1.f,1.f}){
            float x0=0;
            for(int i=0;i<=40;i++){
                auto p=sample(Drag,0,pi/2);
                float u=pullContact*i/40;
                p.pullPhase=fract(u+(side>0?0.f:.5f));
                Rig r(p,pet);
                for(auto& leg:r.feet)if(!leg.front&&leg.side==side){
                    float x=r.screen(leg.pad).x+56.f*pullStride*u;
                    if(i==0)x0=x;
                    worstSlip=std::max(worstSlip,std::abs(x-x0));
                    REQUIRE(std::abs(leg.pad.z-3.42f)<.01f);
                }
            }
        }
    }
    REQUIRE(worstSlip<.001f);
    std::printf("PASS: %d drag frames, front grip, step timing, both rear contacts, stop and reversal. Worst stance slip %.6f units.\n",framesTested,worstSlip);
    return 0;
}
// Compare physical silhouette extents at the same scale as the replay.
// Measure the rendered coat, excluding glow, shadow, signals and white trim.
int testCatShapes(){
    constexpr int w=320,h=320;
    std::vector<Color> pixels(w*h);
    Artist art;
    struct View{Clip clip;float angle,phase;int minW,maxW,minH,maxH;};
    const View views[]={
        {Idle,0,.03f,71,77,154,176},
        {Idle,pi*.25f,.03f,81,93,159,176},
        {Idle,pi*.5f,.03f,127,146,145,161},
        {Idle,pi,.03f,71,77,155,170},
        {Sit,.99f,.03f,139,155,145,161},
        {Sleep,.99f,.03f,109,123,81,101},
        {Run,pi*.5f,.50f,194,218,132,153}
    };
    int count=0;
    for(auto pet:{Ink,Tabby})for(auto v:views)for(int dir:{-1,1}){
        Pose p=sample(v.clip,lengths[v.clip]*v.phase,v.angle*dir);
        art.paint(pixels.data(),w,h,126,{160,160},p,Style{pet,false,false},false);
        int l=w,t=h,r=-1,b=-1;
        int n[2]={},sum[2]={},ySum=0;
        for(int y=0;y<h;++y)for(int x=0;x<w;++x){
            Color c=pixels[w*y+x];
            if((c>>24)<175)continue;
            l=std::min(l,x);t=std::min(t,y);r=std::max(r,x);b=std::max(b,y);
            if(pet==Ink&&((c>>16)&255)>130&&((c>>8)&255)>90){
                n[x>=160]++;sum[x>=160]+=x;ySum+=y;
            }
        }
        int width=r-l+1,height=b-t+1;
        if(width<v.minW||width>v.maxW||height<v.minH||height>v.maxH)
            std::printf("Unexpected shape, pet %d clip %d yaw %.2f: %d x %d\n",pet,v.clip,p.yaw,width,height);
        REQUIRE(width>=v.minW&&width<=v.maxW&&height>=v.minH&&height<=v.maxH);
        if(pet==Ink&&v.clip==Idle&&v.angle==0){
            REQUIRE(n[0]>66&&n[1]>66);
            float distance=float(sum[1])/n[1]-float(sum[0])/n[0];
            REQUIRE(distance>25&&distance<31);
            float eyeHeight=b-float(ySum)/(n[0]+n[1]);
            REQUIRE(eyeHeight>61&&eyeHeight<79);
        }
        ++count;
    }
    std::printf("PASS: %d rendered cat proportions, front eye spacing and height at 150%% scale.\n",count);
    return 0;
}
// Exercise the entire onset, hold and recovery, including the idle timeout
// after an action. A wheel turn is around the viewing axis. Only the two
// shake gestures include intentional turns in the ground plane.
int testActionHeading(){
    int checks=0,cuts=0;float worst=0;
    V point{620,424};
    for(int hz:{30,60,90,120,144,165,240,360,540})for(int dir=-8;dir<8;++dir){
        float heading=dir*pi/8;
        for(int scene=0;scene<9;++scene){
            Motion m;m.start(0,point,heading);m.rest=scene==0?2:12;
            if(scene>=1&&scene<=6){
                // An unfinished turn is the worst case for a stationary action.
                m.steer.desired=heading+.86f;m.steer.angularSpeed=3;
            }
            if(scene==1)m.voice(0);
            if(scene==2)m.scroll(0,120);
            if(scene==3||scene==4)m.shake(0,scene==3?Purr:Dizzy);
            if(scene==5)m.trigger(0,Stretch);
            if(scene==7)m.button(0,1,true,point);
            V at=point;
            bool woke=false,acted=false;
            int frames=(scene==0?8:scene==3||scene==4?5:3)*hz;
            for(int i=1;i<=frames;++i){
                double t=double(i)/hz;
                if(scene==0&&i==4*hz){at=point+V{6,0};m.rest=12;}
                if(scene==2&&i==hz/3)m.scroll(t,-120);
                if(scene==7&&i<=hz)at=point+forward(heading)*float(163*t);
                if(scene==7&&i==hz+1)m.button(t,1,false,at);
                if(scene==8&&i==hz)m.resume(t,at);
                auto p=m.update(t,at,1,scene==6&&i<=hz,84);
                Rig r(p,Ink);
                float error=std::abs(angleDiff(heading+p.spin,r.yaw));
                worst=std::max(worst,error);
                REQUIRE(error<.0006f);
                // Looking over a shoulder belongs to rest only. Tapping,
                // loading, rolling and speaking never initiate that turn.
                if(t<1.1||(scene==6&&t<=2.1))REQUIRE(p.gaze.amount==0);
                if(i%5==1&&p.gaze.amount==0){
                    Pose reference;reference.yaw=heading+p.spin;
                    reference.look=p.look;reference.bank=p.bank;
                    REQUIRE(std::abs(angleDiff(Rig(reference,Ink).face,r.face))<.0006f);
                }
                acted|=scene==0?p.sleep>.9f:scene==1?p.say>.9f:scene==2?p.ball>.99f:
                       scene==3?p.hearts>.9f:scene==4?p.fall>.9f:scene==5?p.stretch>.9f:
                       scene==6?p.load>.9f:scene==7?p.drag>.9f:p.sit>.9f;
                woke|=scene==0&&i>4*hz&&p.stretch>.88f;
                ++checks;
            }
            REQUIRE(acted&&(scene!=0||woke));
            // Genuine movement still reacquires a new direction.
            for(int i=1;i<=hz;++i){
                auto q=at+forward(heading+pi*.5f)*(215.f*i/hz);
                m.update(double(frames+i)/hz,q);
            }
            REQUIRE(std::abs(angleDiff(m.angle,heading+pi*.5f))<.035f);
        }
        for(auto action:{Purr,Dizzy})for(int kind=0;kind<3;++kind){
            Motion m;m.start(0,point,heading);m.shake(0,action);
            double t=action==Purr?.93:.66;
            Rig before(m.update(t,point),Ink);
            if(kind==0)m.button(t,1,true,point);
            if(kind==1)m.scroll(t,-120);
            if(kind==2)m.resume(t,point);
            Rig after(m.update(t+1./hz,point),Ink);
            REQUIRE(std::abs(angleDiff(before.yaw,after.yaw))<.0001f);
            ++cuts;
        }
    }
    std::printf("PASS: %d action samples, %d interrupted spins, max extra turn %.5f deg; free steering after recovery.\n",
                checks,cuts,worst*180/pi);
    return 0;
}
// The cat looks over one shoulder without changing the ground pose. Sample
// the actual live timing, including +/-pi, an interrupted sit and a wake.
int testRestGaze(){
    int samples=0,cuts=0;
    float maxRate=0,interrupted=0,spread=0;
    float reference[11]={};
    V at{630,440};
    auto same=[](V a,V b){return (a-b).len()<.00001f;};
    for(int hz:{30,60,90,120,144,165,240,360,540})for(int d=-8;d<=8;d++){
        float heading=d*pi/8;
        Motion m;m.start(0,at,heading);m.rest=2;
        Rig prev(m.update(0,at),Ink);
        for(int j=1;j<=hz*4;j++){
            double t=double(j)/hz;
            Pose p=m.update(t,at);
            Rig r(p,Ink);
            REQUIRE(p.gaze.amount>=prev.p.gaze.amount-.00001f&&p.gaze.amount<=1);
            REQUIRE(std::abs(angleDiff(r.yaw,heading))<.0001f);
            REQUIRE(std::abs(angleDiff(r.yaw,r.face))<2.23f);
            float rate=std::abs(angleDiff(prev.face,r.face))*hz;
            maxRate=std::max(maxRate,rate);
            REQUIRE(rate<6.5f);
            if(t<=1.1)REQUIRE(!p.gaze.amount);
            if(t>=2.23)REQUIRE(p.gaze.amount>.998f);
            if(d==0&&j>hz&&j<=2*hz&&(10*j)%hz==0){
                int k=10*j/hz-10;
                if(hz==30)reference[k]=p.gaze.amount;
                else spread=std::max(spread,std::abs(p.gaze.amount-reference[k]));
            }
            if(j%6==0||j==4*hz){
                Pose neutral=p;neutral.gaze={};
                for(Pet cat:{Ink,Tabby}){
                    Rig a(p,cat),b(neutral,cat);
                    REQUIRE(a.yaw==b.yaw&&same(a.breast,b.breast)&&same(a.hip,b.hip)&&same(a.body,b.body));
                    for(int i=0;i<4;i++){
                        REQUIRE(same(a.screen(a.feet[i].pad),b.screen(b.feet[i].pad)));
                        REQUIRE(same(a.screen(a.feet[i].knee),b.screen(b.feet[i].knee)));
                    }
                    for(int i=0;i<Rig::NT;i++)REQUIRE(same(a.tail[i],b.tail[i]));
                    REQUIRE(std::abs(angleDiff(a.face,r.face))<.0001f);
                }
                Rig other(p,Brown),original(neutral,Brown);
                REQUIRE(other.face==original.face&&same(other.head,original.head));
            }
            if(j==hz*2||j==hz*4){
                bool asleep=j==hz*4;
                REQUIRE(asleep?p.sleep>.99f:p.sit>.98f);
                if(std::abs(d)==4){
                    REQUIRE(r.face*heading>0);
                    REQUIRE(std::abs(std::abs(r.face)-(asleep?.115f:.502f))<.04f);
                }
                if(!d)REQUIRE(std::abs(r.face)<.04f);
                if(std::abs(d)>=6)REQUIRE(r.fc>.5f&&std::abs(r.glance)>1.8f);
            }
            // Fork at the start and middle of a glance, at rest, halfway
            // down, and asleep. No action can reset or flip the neck.
            if(j==hz*13/10||j==hz*15/10||j==hz*2||j==hz*29/10||j==hz*4){
                for(int act=0;act<7;act++){
                    Motion copy=m;
                    if(act==0)copy.button(t,1,true,at);
                    if(act==1)copy.scroll(t,120);
                    if(act==2)copy.voice(t);
                    if(act==3)copy.shake(t,Purr);
                    Rig before=r;
                    for(int i=1;i<=hz;i++){
                        double age=double(i)/hz;
                        V q=at;
                        if(act==5||act==6)q=at+forward(heading)*(act==5||age<.5?6.f:135.f);
                        Pose cut=copy.update(t+age,q,1,act==4,84);
                        Rig now(cut,Ink);
                        if(i==1&&act==0)REQUIRE(cut.left&&cut.lift>0);
                        if(act==0&&age>=.18)REQUIRE(!cut.sleep&&!cut.down);
                        float delta=std::abs(angleDiff(before.face-before.yaw,now.face-now.yaw))*hz;
                        interrupted=std::max(interrupted,delta);
                        REQUIRE(std::abs(angleDiff(heading+cut.spin,now.yaw))<.0006f);
                        REQUIRE(delta<14.7f&&(now.head-before.head).len()*hz<475.f);
                        if(i==hz&&(act==0||act==1||act==3))REQUIRE(cut.gaze.amount<.001f);
                        before=now;
                    }
                    ++cuts;
                }
            }
            prev=r;++samples;
        }
        // With the two-second timer, finish the stretch before sitting again.
        V q=at+forward(heading)*6;
        for(int i=1;i<=6*hz;i++){
            Pose p=m.update(4.+double(i)/hz,q);
            Rig r(p,Ink);
            REQUIRE(std::abs(angleDiff(prev.face,r.face))*hz<7.1f);
            if(i==3*hz)REQUIRE(p.gaze.amount<.001f&&p.sit<.001f&&p.down<.001f);
            if(i==6*hz)REQUIRE(p.gaze.amount>.99f&&p.sleep>.99f);
            prev=r;
        }
    }
    REQUIRE(spread<.002f);
    REQUIRE(RestGaze::bearing(pi)==RestGaze::bearing(-pi));
    std::printf("PASS: %d rest samples, %d interruptions, peak %.2f rad/s resting, %.2f interrupted, max weight difference %.5f.\n",
                samples,cuts,maxRate,interrupted,spread);
    return 0;
}
static int testAppearance(){
    // Verify visible changes on the same pose. In particular a working UI
    // switch must not silently fall through to a coat's fixed eye color.
    Artist art;
    constexpr int w=208,h=208;
    std::vector<Color> base(w*h),other(w*h);
    for(int item=0;item<petCatalog.size();++item){
        Style original{petCatalog[item]};
        Pose pose=sample(Idle,.64f,0);
        auto render=[&](Style style,std::vector<Color>& frame){
            art.paint(frame.data(),w,h,84,{104,104},pose,style);
        };
        auto different=[&](Style style){
            render(style,other);
            int count=0;
            for(int i=0;i<w*h;++i)count+=base[i]!=other[i];
            return count;
        };
        render(original,base);
        Style variant=original;variant.outline=false;REQUIRE(different(variant)>50);
        variant=original;variant.shadow=false;REQUIRE(different(variant)>50);
        variant=original;variant.mail=true;REQUIRE(different(variant)>50);
        variant=original;
        for(size_t i=0;i<std::size(irises);++i){
            variant.eyes=irises[i];render(variant,base);
            for(size_t j=0;j<i;++j){
                variant.eyes=irises[j];
                REQUIRE(different(variant)>10);
            }
        }
    }
    std::printf("PASS: %d pets, outline, shadow, mail and all iris pairs change rendered pixels.\n",petCatalog.size());
    return 0;
}
int testArt(){
    Artist art;
    int w=144,h=156;
    std::vector<Color> pixels(w*h),fresh(w*h);
    int count=0,clipped=0,badAlpha=0,missing=0,changed=0;
    for(int i=0;i<petCatalog.size();++i)for(bool outfit:{false,true})
    for(int clip=0;clip<ClipCount;++clip){
        Style costume{petCatalog[i]};costume.mail=outfit;
        unsigned long long h0=0;
        for(int dir=0;dir<8;dir++)for(int j=0;j<9;j++){
            float u=float(j+.2f)/9;
            Pose p=sample(Clip(clip),lengths[clip]*u,dir*pi*.25f);
            art.paint(pixels.data(),w,h,68,{72,90},p,costume);
            // Rendering on a reused canvas must exactly match a blank one.
            Artist{}.paint(fresh.data(),w,h,68,{72,90},p,costume);
            REQUIRE(fresh==pixels);
            int opaque=0;bool hit=false;
            unsigned long long digest=12671;
            for(int k=0;k<w*h;k++){
                Color v=pixels[k];
                if(!v)continue;
                unsigned a=v>>24;
                if((v&255)>a||((v>>8)&255)>a||((v>>16)&255)>a)badAlpha++;
                if(a>210)opaque++;
                if(a>15&&(k<w||k>=w*(h-1)||k%w==0||k%w==w-1))hit=true;
                digest=digest*257+v;
            }
            if(opaque<220)missing++;
            if(hit){
                clipped++;
                if(clipped<6)std::printf("edge pet=%d clip=%d dir=%d step=%d\n",i,clip,dir,j);
            }
            if(dir==0&&j==0)h0=digest;
            if(dir==0&&j==4&&h0!=digest)changed++;
            count++;
        }
    }
    std::printf("%d poses, %d changed clips, missing=%d, clipped=%d, invalid premultiplied pixels=%d\n",
                count,changed,missing,clipped,badAlpha);
    REQUIRE(!missing&&!clipped&&!badAlpha);
    REQUIRE(changed==2*petCatalog.size()*ClipCount);
    return 0;
}
static int testReusedCanvas(){
    // Compare to an independent blank surface. Exercise shrinking, clipping,
    // disappearing props, species changes and both transparent margin sizes.
    int frames=0;
    Artist live;
    std::vector<Color> retained;
    for(int w:{240,284,240}){
        int h=w+26;
        retained.assign(w*h,0xdeadbeef);
        std::vector<Color> fresh(w*h);
        ShortcutPlayer keys;
        keys.play(Shortcut::Copy,0,1);
        for(int i=0;i<168;++i){
            double t=i/60.;
            if(i==59||i==82)keys.play(Shortcut::Paste,t,-1);
            if(i==113)keys.play(Shortcut::SelectAll,t,-1);
            Style style{petCatalog[i%petCatalog.size()],i%5!=1,i%3!=2};
            style.mail=(i/petCatalog.size())%2;
            style.eyes=irises[i%std::size(irises)];
            Pose p=sample(Clip(i%ClipCount),lengths[i%ClipCount]*fract(i*.179f),i*.37f);
            if(i%4)p.keys=keys.frame(t);
            float px=i%7==1?208.f:i%3==1?42.f:93.f;
            V center{w*.5f+54.f*std::sin(i*.67f),h*.5f+44.f*std::cos(i*.76f)};
            live.paint(retained.data(),w,h,px,center,p,style,i%6!=0,true);
            Artist{}.paint(fresh.data(),w,h,px,center,p,style,i%6!=0);
            REQUIRE(retained==fresh);
            ++frames;
        }
    }
    std::printf("PASS: %d reused frames exactly match full clears.\n",frames);
    return 0;
}
int main(){
    if(testAppearance()||testReusedCanvas())return 1;
    if(testMotion()||testStability()||testSmallTurns()||testGait()||testChase()||testPull()||testCatShapes()||testActionHeading()||testRestGaze()||testShortcuts()||testArt())return 1;
    std::puts("PASS: all motion and renderer checks.");return 0;
}
