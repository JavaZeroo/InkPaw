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

    int path(Pet kind,int hz,float size,int degrees,float rate){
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
        for(int j=0;j<=7*hz;++j){
            double t=double(j)/hz;
            V at=vec(point(origin+forward(heading)*(float(t)*size*rate)));
            Pose p=follow.sample(motion,t,at,1,false,size,quickFollow);
            V center=follow.next(t,at,p,mon,size,kind);
            // Check both drawn pads and reported anchors from pickup onward.
            meter.observe(p,kind,center,size,paths,t);
            if(first<0&&p.gripping&&p.drag>.999f)first=j;
            bool steady=first>=0&&j>=first+hz;
            for(int i=0;i<2;++i){
                bool down=p.ground.contact[i+2].support;
                if(steady&&down&&!held[i]){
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
            if(steady){
                CHECK(p.gripping&&p.drag>.99f);
                if(!held[0]&&!held[1])++unsupported;
                ++frames;
            }
        }
        CHECK(first>=0&&last>=0);
        ++paths;
        return 0;
    }
    int report(const char* label){
        CHECK(gaps>0);
        printf("%s: %d paths, %d steady frames, %d landings, %d unsupported frames, %d repeats, %d short steps. "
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
    // At this scale the x and y reports frequently land on different frames.
    for(Pet kind:{Ink,Brown})for(int hz:{60,120,240,540})
    for(int deg=0;deg<180;deg+=15)
    for(float rate:{.4f,.7f,1.f,1.1f,1.16f,1.18f,1.2f,1.3f,1.4f,1.5f,1.51f,1.6f})
        CHECK(!sweep.path(kind,hz,40,deg,rate));
    return sweep.report("Diagonal");
}

int main(int argc,char** argv){
    const std::string_view command=argc==1?"all":argv[1];
    const struct {const char* name;int(*run)();} suites[]={
        {"desktop",testPullTransitions},{"diagonal",diagonal},{"vertical",vertical},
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
