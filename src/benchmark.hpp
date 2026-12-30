#pragma once
#include "application.hpp"
#include <psapi.h>

namespace ink {
static int benchmark(App& app,int hz,int pixels,int duration){
    Timer timer;
    std::vector<double> intervals,costs;
    const size_t capacity=size_t(hz)*duration+1;
    intervals.reserve(capacity);costs.reserve(capacity);
    auto percentile=[](std::vector<double>& x,double p){
        if(x.empty())return -1.;
        std::sort(x.begin(),x.end());return x[std::min(x.size()-1,size_t(x.size()*p))];
    };
    DWORD gdiBefore=GetGuiResources(GetCurrentProcess(),GR_GDIOBJECTS);
    PROCESS_MEMORY_COUNTERS before{sizeof(before)},after{sizeof(after)};
    GetProcessMemoryInfo(GetCurrentProcess(),&before,sizeof(before));
    Pet kind=Pet(app.config.pet);
    POINT initial=mousePoint();
    float scale=app.monitor.dpi;
    // Drive the complete desktop pipeline with a local synthetic path.
    // The first half is a walk, the second a fast sweep and reversal.
    RECT work=app.monitor.work;
    float radius=std::min(1.54f*pixels,.156f*(work.right-work.left));
    float margin=std::min(1.55f*pixels+radius+35,.5f*(work.right-work.left));
    V c{work.left+margin,std::max(work.top+pixels*1.2f,work.bottom-pixels*1.37f-30)};
    if((c-vec(initial)).len()<pixels*2+radius+80)c.x=work.right-margin;
    int contacts=0,running=0;
    float maxSlip=0;
    bool down[4]{};V footprint[4]{};
    double t0=now(),last=t0,next=0,end=0;
    app.motion.start(t0,c,pi/2);app.config.shake=false;app.config.rate=hz;
    int submitted=0,failures=0,overBudget=0;double totalCost=0,firstFrame=-1;
    FILETIME creation,exit,kr,ur;
    GetProcessTimes(GetCurrentProcess(),&creation,&exit,&kr,&ur);
    auto cpu=[](FILETIME v){return double((UINT64(v.dwHighDateTime)<<32)|v.dwLowDateTime)*1e-7;};
    double first=cpu(kr)+cpu(ur);
    while(app.running){
        MSG msg;while(PeekMessageW(&msg,nullptr,0,0,PM_REMOVE)){TranslateMessage(&msg);DispatchMessageW(&msg);}
        double t=now();
        if(t<next){timer.restUntil(next);continue;}
        end=t;
        if(t>=t0+duration)break;
        if(submitted)intervals.push_back((t-last)*1000);
        last=t;
        float k=float(t-t0),half=duration*.50f;
        float a=tau*(.213f*std::min(k,half)+1.42f*std::max(0.f,k-half));
        V at=vec(point(c+V{std::sin(a)*radius,std::cos(a)*radius*.27f}));
        app.config.maxSpeed=k<half?autoFollow:quickFollow;
        Pose p;float zoom=1;
        V center=app.advancePet(t,at,float(pixels),zoom,false,{},p);
        RECT rect{};
        bool good=app.paintPet(center,float(pixels),p)&&GetWindowRect(app.pet.window,&rect);
        // Render the marker on the same simulated path. Benchmarking
        // never hides or moves the user's actual system cursor.
        int marker=app.config.mode;
        if(marker)good=good&&app.mark.draw(point(at),marker,scale,false,1,0,app.config.marker(marker));
        if(!good)failures++;
        else{
            if(p.run>.5f)++running;
            Rig rig(p,kind);
            V origin{float(rect.left),float(rect.top)};
            for(auto& leg:rig.feet){
                int i=(leg.front?0:2)+int(leg.side<0);
                if(p.ground.contact[i].support){
                    V pt=origin+app.artist.canvas.pix(rig.screen(leg.pad));
                    if(down[i]){
                        maxSlip=std::max(maxSlip,(pt-footprint[i]).len());
                        ++contacts;
                    }else footprint[i]=pt;
                    down[i]=true;
                }else down[i]=false;
            }
        }
        double cost=(now()-t)*1000;costs.push_back(cost);
        if(good&&firstFrame<0)firstFrame=(now()-t0)*1000;
        if(cost>1000./hz)++overBudget;
        totalCost+=cost;submitted++;
        FrameClock::advance(next,t,hz);
    }
    GetProcessTimes(GetCurrentProcess(),&creation,&exit,&kr,&ur);
    double used=cpu(kr)+cpu(ur)-first;
    bool ok=end>=t0+duration&&app.pet.visible&&failures==0&&contacts>0&&maxSlip<=.0025f;
    DWORD gdiAfter=GetGuiResources(GetCurrentProcess(),GR_GDIOBJECTS);
    GetProcessMemoryInfo(GetCurrentProcess(),&after,sizeof(after));
    app.hideLayers();
    double span=end-t0;
    if(!submitted||span<.01)return 3;
    std::printf("target=%d screen=%d scale=%.2f pixels=%d highRes=%d frames=%d failed=%d elapsed=%.3f fps=%.3f "
         "meanWorkMs=%.4f p95WorkMs=%.4f p99WorkMs=%.4f p50IntervalMs=%.4f p95IntervalMs=%.4f "
         "p99IntervalMs=%.4f worstMs=%.4f oneCorePct=%.2f runFrames=%d supportPairs=%d maxSlipPx=%.7f\n",
         hz,app.monitor.hz,scale,pixels,int(timer.fast),submitted,failures,span,(submitted-failures)/span,
         totalCost/submitted,percentile(costs,.95),percentile(costs,.99),percentile(intervals,.5),
         percentile(intervals,.95),percentile(intervals,.99),percentile(intervals,1.),100*used/span,running,contacts,maxSlip);
    std::printf("marker=%d firstSubmitMs=%.4f overWorkBudget=%d gdi=%lu->%lu workingKiB=%llu->%llu\n",
         app.config.mode,firstFrame,overBudget,gdiBefore,gdiAfter,
         static_cast<unsigned long long>(before.WorkingSetSize/1024),static_cast<unsigned long long>(after.WorkingSetSize/1024));
    std::fflush(stdout);return ok?0:4;
}
} // namespace ink
