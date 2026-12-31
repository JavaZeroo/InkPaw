#include "application.hpp"
#include "instance.hpp"
#include "benchmark.hpp"
#include "local-plugin.hpp"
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
    LocalPlugin plugin;
    bool requested=arg(L"--plugin");
    if(prod){
        if(!runtime.token)return 1;
        auto result=instance.enter(0,arg(L"--quiet"));
        if(result==Instance::Declined||result==Instance::Reopened){
            if(requested&&result==Instance::Reopened)
                MessageBoxW(nullptr,L"墨爪正在运行。请先从托盘退出，再启动本地插件。",APP_NAME,MB_OK);
            return 0;
        }
        if(result!=Instance::Owned){
            if(!arg(L"--quiet"))MessageBoxW(nullptr,L"无法安全切换版本。请从托盘退出正在运行的墨爪后重试。",APP_NAME,MB_OK|MB_ICONWARNING);
            return 2;
        }
    }
    bool extension=requested&&plugin.request(argc==3?argv[2]:L"");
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
            int duration=argc>=5?std::clamp(_wtoi(argv[4]),1,600):4;
            app.config.pet=Ink;
            app.config.mode=argc>=7?std::clamp(_wtoi(argv[6]),0,2):0;
            if(argc>=8)app.monitor.dpi=std::clamp(_wtoi(argv[7]),100,500)/100.f;
            code=benchmark(app,hz,px,duration,argc>=6&&!wcscmp(argv[5],L"run"));
        }else{
            if(extension)app.doPanel(Panel::Pet1+LocalPet);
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
