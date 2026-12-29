// Optional, headless pull replay. From the repository root with MinGW-w64:
// New-Item -ItemType Directory -Force build | Out-Null
// g++ -std=c++17 -O3 -ffast-math -static -DUNICODE -D_UNICODE -DNOMINMAX -D_WIN32_WINNT=0x0A00 -DWINVER=0x0A00 -Isrc tools/validate-pulls.cpp -o build/validate-pulls.exe -lgdiplus -lgdi32 -luser32 -lshell32 -lshcore -lole32 -luuid -lwinmm -ldwmapi -ladvapi32
// .\build\validate-pulls.exe diagonal
// Omit the argument to run all suites. Input never goes to Windows.
#include "application.hpp"
#include <cstdio>
#include <string_view>
using namespace ink;
#define CHECK(v) do{if(!(v)){std::fprintf(stderr,"%s:%d failed: %s\n",__FILE__,__LINE__,#v);return 1;}}while(false)
#include "../tests/traction.hpp"
#include "../tests/desktop-trace.hpp"
#include "../tests/slow-pull.hpp"
#ifndef INKPAW_ORIGINAL
#include "../tests/transfer.hpp"
#endif

struct PullSweep {
    TractionMeter meter;
    int paths=0,frames=0,unsupported=0,repeats=0,early=0,steps=0,gaps=0;
    double jitter=0;
    float minGap=10;

    int path(Pet kind,int hz,float size,int degrees,float rate,bool pickup=false){
        Monitor mon;mon.screen=mon.work={-7000,-3000,7000,3000};
        Motion motion;Follow follow;
        V origin{-100,0};
        float heading=degrees*pi/180;
        motion.start(0,origin,heading);
        motion.rest=0;motion.response=2;motion.allowShake=false;
        motion.button(0,1,true,origin);
        meter.start();
        bool held[2]{};
        int first=-1,last=-1,landed=-1,priorGap=-1;
        // We observe the first frame after each landing. A half-cycle at
        // the cadence limit spans 5.36 frames at 60 Hz, so 5 and 6 are
        // both valid observations. At 540 Hz at least 48 are required.
        const int minFrames=int(std::floor(.5f*hz/RunningGait::maxHz));
        int end=pickup?3:7;
        for(int j=0;j<=end*hz;++j){
            double t=double(j)/hz;
            V at=vec(point(origin+forward(heading)*(float(t)*size*rate)));
            Pose p=follow.sample(motion,t,at,1,false,size,quickFollow);
            V center=follow.next(t,at,p,mon,size,kind);
            // Check both drawn pads and reported anchors from pickup onward.
            meter.observe(p,kind,center,size,paths,t);
            if(first<0&&p.gripping&&p.drag>.999f)first=j;
            // Evaluate the first fully attached grip immediately. The
            // former one-second exclusion hid handoff errors and brief
            // double landings when a slow stroke inherited a running paw.
            bool attached=first>=0&&(!pickup||j<first+hz);
            for(int i=0;i<2;++i){
                bool down=p.ground.contact[i+2].support;
                if(attached&&down&&!held[i]){
                    if(last==i&&++repeats<=5)
                        printf("Repeat: pet %d, %d Hz, %.0f px, %d degrees, %.3f sizes/s, t=%.5f, leg %d.\n",
                               kind,hz,size,degrees,rate,t,i);
                    if(landed>=0){
                        int gap=j-landed;
                        minGap=std::min(minGap,float(gap)/hz);
                        if(gap<minFrames&&++early<=5)
                            printf("Short step: pet %d, %d Hz, %.0f px, %d degrees, %.3f sizes/s, t=%.5f, %d frames.\n",
                                   kind,hz,size,degrees,rate,t,gap);
                        if(priorGap>=0){
                            jitter+=std::abs(gap-priorGap)/double(hz);
                            ++gaps;
                        }
                        priorGap=gap;
                    }
                    landed=j;last=i;++steps;
                }
                held[i]=down;
            }
            if(attached){
                CHECK(p.gripping&&p.drag>.99f);
                if(!held[0]&&!held[1])++unsupported;
                ++frames;
            }
        }
        CHECK(first>=0&&last>=0&&(!pickup||first+hz<=end*hz));
        ++paths;
        return 0;
    }
    int report(const char* label){
        CHECK(gaps>0);
        printf("%s: %d paths, %d attached frames, %d landings, %d unsupported frames, %d repeats, %d short steps. "
               "Shortest step %.3f ms, mean change between step intervals %.3f ms.\n",
               label,paths,frames,steps,unsupported,repeats,early,minGap*1000,1000*jitter/gaps);
        int slips=meter.report(label);
        CHECK(!unsupported&&!repeats&&!early&&!slips);
        CHECK(meter.peak<.001f&&meter.flatPeak<.001f);
        return 0;
    }
};

static int vertical(){
    PullSweep sweep;
    for(Pet kind:petOrder)for(int hz:{60,90,120,144,165,240,360,480,540})
    for(float size:{40.f,52.f,68.f,84.f})for(int deg:{0,180})
    for(float rate:{.12f,.18f,.28f,.4f,.7f,1.f})
        CHECK(!sweep.path(kind,hz,size,deg,rate));
    return sweep.report("Vertical");
}

static int diagonal(){
    PullSweep sweep;
    // At small scales the x and y reports frequently land on different frames.
    for(Pet kind:petOrder)for(int hz:{30,60,120,144,240,540})for(int size:{40,84,208})
    for(int deg=0;deg<180;deg+=15)
    for(float rate:{.4f,.7f,1.f,1.1f,1.16f,1.18f,1.2f,1.3f,1.4f,1.5f,1.51f,1.6f})
        CHECK(!sweep.path(kind,hz,size,deg,rate));
    return sweep.report("Diagonal");
}

static int pickup(){
    PullSweep sweep;
    for(Pet kind:petOrder)for(int hz:{30,60,120,144,240,540})for(int size:{40,84,208})
    for(int deg=0;deg<180;deg+=45)
    for(float rate:{.4f,.7f,1.16f,1.2f,1.5f})
        CHECK(!sweep.path(kind,hz,size,deg,rate,true));
    return sweep.report("First second");
}

// Abrupt turns and releases use the final desktop rig at both sides of
// a mixed-DPI seam. Include every frame from the initial approach.
static int testGrabAndTurn(){
    TractionMeter meter;
    int paths=0,grips=0,returns=0,crossings=0,taps=0;
    float fastest=0,wiggle=0,largest=0,heel=0;
    int swings=0;
    for(Pet pet:petOrder)for(int hz:{30,60,120,144,240,540})
    for(float size:{40.f,84.f,208.f})for(float scale:{1.25f,1.5f,2.f})
    for(int sign:{-1,1}){
        V from{-size*sign,340};
        float heading=pi*sign*.5f;
        DesktopTrace d(from,heading,size,1,pet);
        d.app.monitor.hz=hz;d.app.config.rest=12;
        d.app.config.maxSpeed=speedLimits[paths%3];
        d.app.config.response=(paths/3)%3;
        meter.start();
        int edge=-1;
        bool holding=false,hit=false;
        float startYaw=0,stopYaw=0;
        auto index=[&](float time){return rnd(time*hz);};
        for(int j=0;j<=7*hz;++j){
            double t=double(j)/hz;
            float u=float(t);
            // Press, move, abruptly reverse, stop with a mild tremor, release,
            // grab again while still returning and cross back to the other screen.
            float x=std::clamp((u-.28f)*1.55f,0.f,2.4f)
                  -std::clamp((u-1.83f)*2.5f,0.f,.63f)
                  -std::clamp((u-3.98f)*3.55f,0.f,2.14f);
            d.at=vec(point(from+V{sign*x*size,.38f*x*size}));
            if(j>=index(3.38f)&&j<index(3.78f))d.at.x+=j%2?1:-1;
            auto& m=d.app.monitor;
            int screen=d.at.x>=0;
            if(edge!=screen&&edge>=0)++crossings;
            edge=screen;
            m.screen=m.work=screen?RECT{0,0,2560,1440}:RECT{-1920,0,0,1440};
            m.dpi=screen?scale:1;
            d.size=size*m.dpi;
            if(j==index(.18f)||j==index(3.93f))d.press(t,true);
            if(j==index(3.86f)||j==index(4.68f))d.press(t,false);
            if(j==6*hz){
                startYaw=d.pose.yaw;
                d.press(t,true);d.press(t+.00001,false);
            }
            float prev=d.pose.yaw;
            V before[4];
            for(int i=0;i<4;++i)before[i]=meter.feet[i].last;
            d.frame(t,{},false,&meter);
            if(j){
                fastest=std::max(fastest,std::abs(angleDiff(prev,d.pose.yaw))*hz);
                // Report pad travel in body lengths per frame. Do not
                // exclude the 30-144 Hz samples or the release frame.
                for(int i=0;i<4;++i){
                    float step=(meter.feet[i].last-before[i]).len()/d.px;
                    largest=std::max(largest,step);
                    if(i>=2&&d.pose.gripping&&d.pose.drag>.965f&&!d.pose.ground.contact[i].support){
                        heel=std::max(heel,step);++swings;
                    }
                    // Keep the mixed-input 0.22 limit through 6 ms.
                    // Longer samples include additional real travel.
                    CHECK(step<=.22f+20*std::max(0.f,1.f/hz-.006f));
                }
            }
            if(d.pose.gripping&&!holding)++grips;
            holding=d.pose.gripping;
            if(j==index(3.38f))stopYaw=d.pose.yaw;
            if(j>=index(3.38f)&&j<index(3.78f))
                wiggle=std::max(wiggle,std::abs(angleDiff(stopYaw,d.pose.yaw)));
            if(j>=6*hz){
                CHECK(std::abs(angleDiff(startYaw,d.pose.yaw))<.001f);
                if(!hit&&d.pose.reach==1)++taps;
                hit=d.pose.reach==1;
            }
        }
        if(!holding&&!d.app.motion.buttons&&!d.app.follow.pursuit.behind)++returns;
        ++paths;
    }
    std::printf("Re-grab: %d paths, %d grips, %d crossings, %d returns, %d taps. Max turn %.4f rad/s, tremor %.4f rad, pad %.4f lengths.\n",
                paths,grips,crossings,returns,taps,fastest,wiggle,largest);
    CHECK(grips==2*paths&&crossings==2*paths&&returns==paths&&taps==paths);
    std::printf("Re-grab: %d airborne rear samples, largest free heel interval %.5f lengths.\n",swings,heel);
    CHECK(swings>0&&heel<.36f);
    CHECK(fastest<12.1f&&wiggle<.001f);
    return meter.report("Re-grab");
}

int main(int argc,char** argv){
    const std::string_view command=argc==1?"all":argv[1];
    const struct {const char* name;int(*run)();} suites[]={
        {"pickup",pickup},{"regrab",testGrabAndTurn},{"desktop",testPullTransitions},
        {"diagonal",diagonal},{"vertical",vertical},
#ifndef INKPAW_ORIGINAL
        // The existing staggered-report test also exercises the guest character.
        {"irregular",testPixelReports},
#endif
    };
    int result=0;
    bool ran=false;
    if(argc<=2)for(auto suite:suites)if(command=="all"||command==suite.name){
        ran=true;result|=suite.run();std::fflush(stdout);
    }
    if(!ran){
        std::fprintf(stderr,"Usage: validate-pulls [all");
        for(auto suite:suites)std::fprintf(stderr,"|%s",suite.name);
        std::fprintf(stderr,"]\n");return 2;
    }
    return result;
}
