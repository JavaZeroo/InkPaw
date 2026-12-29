#include "application.hpp"
#include "instance.hpp"
#include <psapi.h>
namespace ink {
struct Runtime {
    ULONG_PTR token=0;HRESULT result=E_FAIL;
    Runtime(){
        SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
        result=CoInitializeEx(nullptr,COINIT_APARTMENTTHREADED);
        gd::GdiplusStartupInput input;gd::GdiplusStartup(&token,&input,nullptr);
    }
    ~Runtime(){if(token)gd::GdiplusShutdown(token);if(SUCCEEDED(result))CoUninitialize();}
};

static int benchmark(App& app,int hz,int pixels,int duration){
    Timer timer;
    std::vector<double> intervals,costs;
    intervals.reserve(16384);costs.reserve(16384);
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
        app.schedule(next,t,hz);
    }
    GetProcessTimes(GetCurrentProcess(),&creation,&exit,&kr,&ur);
    double used=cpu(kr)+cpu(ur)-first;
    bool ok=app.pet.visible&&failures==0&&contacts>0&&maxSlip<=.0025f;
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
static int execute(int argc,wchar_t** argv){
    auto arg=[&](const wchar_t* s){return argc>=2&&_wcsicmp(argv[1],s)==0;};
    if(arg(L"--pointer-guard")&&argc==5){
        auto from=[](wchar_t* s){return reinterpret_cast<HANDLE>(std::wcstoull(s,nullptr,10));};
        return watchCursor(from(argv[2]),from(argv[3]),from(argv[4]));
    }
    bool bench=arg(L"--benchmark"),demo=arg(L"--panel-test");
    bool prod=!(bench||demo);
    if(arg(L"--quit")){
        auto ctrl=FindWindowW(CTRL_CLASS,APP_NAME);
        if(ctrl)PostMessageW(ctrl,WM_QUIT_INK,0,0);
        return 0;
    }
    Runtime runtime;
    Instance instance;
    if(prod){
        WPARAM action=0;
#ifndef INKPAW_ORIGINAL
        if(arg(L"--xiaohei"))action=1;
#endif
        if(!runtime.token)return 1;
        auto result=instance.enter(action,arg(L"--quiet"));
        if(result==Instance::Declined||result==Instance::Reopened)return 0;
        if(result!=Instance::Owned){
            if(!arg(L"--quiet"))MessageBoxW(nullptr,L"无法安全切换版本。请从托盘退出正在运行的墨爪后重试。",APP_NAME,MB_OK|MB_ICONWARNING);
            return 2;
        }
    }
    int code=0;
    {
        App app;
        app.test=bench;app.isolated=demo;
        bool first=prod&&GetFileAttributesW(Settings::source().c_str())==INVALID_FILE_ATTRIBUTES;
        if(first){app.panel.tab=5;app.panel.focus=Panel::Continue;}
        bool show=demo||instance.switched||arg(L"--settings")||(!arg(L"--quiet")&&first);
        if(!runtime.token||!app.init(show)){
            if(prod)MessageBoxW(nullptr,L"无法创建透明窗口。请在交互式 Windows 桌面中运行墨爪。",APP_NAME,MB_OK|MB_ICONERROR);
            code=1;
        }else if(bench){
            int hz=argc>=3?std::clamp(_wtoi(argv[2]),30,540):144;
            int px=argc>=4?std::clamp(_wtoi(argv[3]),32,432):68;
            int duration=argc>=5?std::clamp(_wtoi(argv[4]),1,30):4;
#ifndef INKPAW_ORIGINAL
            if(argc>=6&&_wcsicmp(argv[5],L"xiaohei")==0)app.config.pet=XiaoHei;
#endif
            app.config.mode=argc>=7?std::clamp(_wtoi(argv[6]),0,2):0;
            if(argc>=8)app.monitor.dpi=std::clamp(_wtoi(argv[7]),100,500)/100.f;
            code=benchmark(app,hz,px,duration);
        }else{
#ifndef INKPAW_ORIGINAL
            if(!demo&&arg(L"--xiaohei"))app.doPanel(Panel::Pet1+XiaoHei);
#endif
            app.panel.refresh=app.monitor.hz;app.run();
        }
    }
    return code;
}
}
int WINAPI wWinMain(HINSTANCE,HINSTANCE,PWSTR,int){
    int argc=0;
    auto argv=CommandLineToArgvW(GetCommandLineW(),&argc);
    int code=ink::execute(argc,argv);
    if(argv)LocalFree(argv);
    return code;
}
