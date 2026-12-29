// g++ -std=c++17 -O2 -static -s -municode tests/bench-desktop.cpp -o build/bench-desktop.exe -luser32
// build\bench-desktop.exe build\candidate\InkPaw.exe [seconds] [rounds] [Hz] [pixels] [scalePercent]
// Runs the actual portable program on a private desktop. No SwitchDesktop,
// synthetic Windows input, pointer guard, production profile or panel.
#define NOMINMAX
#include <windows.h>
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cwchar>
#include <string>

struct Handle {
    HANDLE value=nullptr;
    Handle()=default;
    Handle(const Handle&)=delete;
    Handle& operator=(const Handle&)=delete;
    void close(){
        if(value&&value!=INVALID_HANDLE_VALUE)CloseHandle(value);
        value=nullptr;
    }
    ~Handle(){close();}
};

static bool run(const wchar_t* exe,wchar_t* desk,int seconds,int hz,int pixels,int marker,int scale){
    SECURITY_ATTRIBUTES sa{sizeof(sa),nullptr,TRUE};
    Handle input,reader,writer,child;
    input.value=CreateFileW(L"NUL",GENERIC_READ,FILE_SHARE_READ|FILE_SHARE_WRITE,&sa,OPEN_EXISTING,0,nullptr);
    if(input.value==INVALID_HANDLE_VALUE||!CreatePipe(&reader.value,&writer.value,&sa,8192)||
       !SetHandleInformation(reader.value,HANDLE_FLAG_INHERIT,0))return false;
    STARTUPINFOW startup{};startup.cb=sizeof(startup);startup.lpDesktop=desk;
    startup.dwFlags=STARTF_USESTDHANDLES;
    startup.hStdInput=input.value;startup.hStdError=startup.hStdOutput=writer.value;
    PROCESS_INFORMATION pi{};
    std::wstring cmd=L"\""+std::wstring(exe)+L"\" --benchmark "+std::to_wstring(hz)+L" "+
        std::to_wstring(pixels)+L" "+std::to_wstring(seconds)+L" ink "+std::to_wstring(marker);
    if(scale)cmd+=L" "+std::to_wstring(scale);
    if(!CreateProcessW(exe,cmd.data(),nullptr,nullptr,TRUE,CREATE_NO_WINDOW,nullptr,nullptr,&startup,&pi)){
        std::fprintf(stderr,"Benchmark launch failed (%lu).\n",GetLastError());
        return false;
    }
    child.value=pi.hProcess;CloseHandle(pi.hThread);writer.close();
    if(WaitForSingleObject(child.value,(seconds+15)*1000)!=WAIT_OBJECT_0){
        std::fprintf(stderr,"Private benchmark did not finish.\n");
        TerminateProcess(child.value,1);
        return false;
    }
    // The benchmark writes two short key=value lines. Reject an older
    // program without marker or foot-contact measurements.
    DWORD rc=1,n=0;
    if(!GetExitCodeProcess(child.value,&rc))return false;
    std::string log;char part[1024];
    while(ReadFile(reader.value,part,sizeof(part),&n,nullptr)&&n)log.append(part,n);
    log.erase(std::remove(log.begin(),log.end(),'\r'),log.end());
    std::fputs(log.c_str(),stdout);std::fflush(stdout);
    auto field=[&](const char* key){
        auto i=log.find(key);
        if(i==std::string::npos)return -1.;
        const char* begin=log.c_str()+i+std::char_traits<char>::length(key);
        char* end=nullptr;
        double value=std::strtod(begin,&end);
        return end!=begin&&std::isfinite(value)?value:-1.;
    };
    double slip=field("maxSlipPx=");
    return rc==0&&field("target=")==hz&&field("pixels=")==pixels&&field("marker=")==marker&&
        field("frames=")>0&&field("failed=")==0&&field("supportPairs=")>0&&slip>=0&&slip<=.0025&&
        field("fps=")>0&&field("p95WorkMs=")>0&&field("p99IntervalMs=")>0&&
        (!scale||std::abs(field("scale=")*100-scale)<.01);
}

int wmain(int argc,wchar_t** argv){
    int args[]={5,2,120,84,0};
    constexpr int low[]={1,1,30,32,100},high[]={30,10,540,432,500};
    bool valid=argc>=2&&argc<=7;
    for(int i=0;valid&&i<argc-2;i++){
        wchar_t* end=nullptr;
        long n=std::wcstol(argv[i+2],&end,10);
        valid=end!=argv[i+2]&&!*end&&n>=low[i]&&n<=high[i];
        args[i]=int(n);
    }
    if(!valid){
        std::fprintf(stderr,"Usage: bench-desktop.exe InkPaw.exe [seconds 1-30] [rounds 1-10] [Hz 30-540] [pixels 32-432] [scale 100-500]\n");
        return 2;
    }
    wchar_t path[4096]{},desk[128]{};
    DWORD n=GetFullPathNameW(argv[1],4096,path,nullptr);
    if(!n||n>=4096||GetFileAttributesW(path)==INVALID_FILE_ATTRIBUTES){
        std::fprintf(stderr,"InkPaw.exe not found.\n");return 2;
    }
    HDESK previous=GetThreadDesktop(GetCurrentThreadId());
    swprintf(desk,128,L"InkPaw.Bench.%lu.%llu",GetCurrentProcessId(),GetTickCount64());
    HDESK local=CreateDesktopW(desk,nullptr,nullptr,0,DESKTOP_CREATEWINDOW|DESKTOP_CREATEMENU|
        DESKTOP_READOBJECTS|DESKTOP_WRITEOBJECTS|DESKTOP_ENUMERATE,nullptr);
    if(!previous||!local||!SetThreadDesktop(local)){
        if(local)CloseDesktop(local);
        std::fprintf(stderr,"SKIP: private desktop unavailable, no benchmark launched.\n");return 77;
    }
    bool ok=true;
    for(int round=1;round<=args[1];round++)for(int marker=0;marker<=2;marker++){
        std::printf("round=%d mode=%s seconds=%d\n",round,marker==0?"system":marker==1?"dot":"paw",args[0]);
        if(!run(path,desk,args[0],args[2],args[3],marker,args[4])){
            std::fprintf(stderr,"FAIL: round=%d marker=%d\n",round,marker);
            ok=false;
        }
    }
    SetThreadDesktop(previous);CloseDesktop(local);
    return ok?0:1;
}
