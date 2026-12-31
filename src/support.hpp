#pragma once
#include "platform.hpp"
#include <commdlg.h>
#include <wtsapi32.h>

namespace ink {
// Keep only timings. Each display/target combination owns independent
// rings so time spent idle, paused or on another screen can't age out a
// run of active samples. Sort only when the user opens the preview.
struct FrameStats {
    enum State { Active, Resting, Asleep };
    struct Times {
        std::array<float,600> values{};
        unsigned pos=0,count=0;
        void add(double ms){
            values[pos]=float(ms);
            pos=(pos+1)%values.size();count=std::min(count+1,unsigned(values.size()));
        }
        std::wstring percentiles()const{
            if(!count)return L"—";
            auto sorted=values;
            std::sort(sorted.begin(),sorted.begin()+count);
            wchar_t text[72]{};
            swprintf(text,std::size(text),L"%.2f / %.2f ms",sorted[(count*95-1)/100],sorted[(count*99-1)/100]);
            return text;
        }
    };
    struct Series {
        Times gaps;
        unsigned long long late=0;
        double worst=0;
        void add(double ms,int hz){
            gaps.add(ms);
            if(ms>1500./hz)++late;
            worst=std::max(ms,worst);
        }
    };
    struct Group {
        HMONITOR screen=nullptr;
        int hz=0,scale=0,cap=0;
        unsigned id=0;
        double used=0;
        Series frames[3];
        Times work,tap;
    };
    static constexpr int capacity=3;
    std::vector<Group> groups;
    unsigned serial=0;
    int current=-1;
    State previous=Active;
    double lastStroke=-1;
    void interrupt(){current=-1;}
    int select(const Monitor& m,int cap){
        int scale=rnd(100*m.dpi),oldest=0;
        unsigned id=0;
        for(int i=0;i<int(groups.size());++i){
            auto& g=groups[i];
            if(g.used<groups[oldest].used)oldest=i;
            if(g.screen==m.which){
                if(g.hz==m.hz&&g.cap==cap&&g.scale==scale)return i;
                id=g.id;
            }
        }
        if(groups.size()<capacity){
            if(groups.empty())groups.reserve(capacity);
            oldest=int(groups.size());
            groups.emplace_back();
        }else{
            if(current==oldest)interrupt();
            groups[oldest]=Group{};
        }
        auto& g=groups[oldest];
        g.screen=m.which;g.hz=m.hz;g.scale=scale;g.cap=cap;g.id=id?id:++serial;
        return oldest;
    }
    // submitted is the end of a successfully submitted frame. A state
    // change starts a fresh interval, as does leaving the visible desktop.
    void push(double submitted,double cost,const Monitor& m,int cap,State state,int target,double stroke=-1){
        int i=select(m,cap);
        auto& g=groups[i];
        if(current==i&&previous==state&&submitted>g.used){
            g.frames[state].add((submitted-g.used)*1000,target);
            if(state==Active)g.work.add(cost*1000);
        }
        if(stroke>=0&&stroke>lastStroke&&submitted>=stroke){
            g.tap.add((submitted-stroke)*1000);
            lastStroke=stroke;
        }
        current=i;previous=state;g.used=submitted;
    }
    std::wstring report(int hz,float scale,int cap)const{
        wchar_t line[256]{};
        swprintf(line,std::size(line),L"InkPaw 1.20.0   当前屏幕 %d Hz   缩放 %d%%   帧率上限 %d（0 为自动）",hz,rnd(100*scale),cap);
        std::wstring info=line;
        if(groups.empty())return info+L"\r\n暂无数据，请在桌面上移动鼠标后重试。";
        info+=L"\r\n每项最近 600 个样本的 P95 / P99。长帧超过目标间隔的 1.5 倍。"
              L"\r\n最长间隔和长帧次数按组累计。提交耗时不含显示器实际显示延迟。";
        constexpr const wchar_t* names[]={L"活跃",L"待机",L"睡眠"};
        for(auto& g:groups){
            swprintf(line,std::size(line),L"\r\n\r\n屏幕 %u   %d Hz   %d%%   上限 %d",g.id,g.hz,g.scale,g.cap);
            info+=line;
            for(int s=0;s<3;++s){
                auto& f=g.frames[s];
                if(!f.gaps.count)continue;
                swprintf(line,std::size(line),L"\r\n%ls %u   间隔 %ls   最长 %.2f ms   长帧 %llu",
                         names[s],f.gaps.count,f.gaps.percentiles().c_str(),f.worst,f.late);
                info+=line;
            }
            if(g.work.count)info+=L"\r\n活跃帧工作耗时   "+g.work.percentiles();
            if(g.tap.count)info+=L"\r\n左键按下至单拍首次提交（估算） "+std::to_wstring(g.tap.count)+L"   "+g.tap.percentiles();
            if(!g.tap.count&&!g.frames[0].gaps.count&&!g.frames[1].gaps.count&&!g.frames[2].gaps.count)
                info+=L"\r\n等待连续帧。";
        }
        return info;
    }
};
struct SessionEvents {
    HMODULE dll=nullptr;
    HWND owner=nullptr;
    HPOWERNOTIFY display=nullptr;
    void start(HWND w){
        display=RegisterPowerSettingNotification(w,&GUID_SESSION_DISPLAY_STATUS,DEVICE_NOTIFY_WINDOW_HANDLE);
        dll=LoadLibraryExW(L"wtsapi32.dll",nullptr,LOAD_LIBRARY_SEARCH_SYSTEM32);
        if(!dll)return;
        decltype(&WTSRegisterSessionNotification) fn{};
        auto addr=GetProcAddress(dll,"WTSRegisterSessionNotification");
        std::memcpy(&fn,&addr,sizeof(fn));
        if(fn&&fn(w,NOTIFY_FOR_THIS_SESSION))owner=w;
    }
    void stop(){
        if(display){UnregisterPowerSettingNotification(display);display=nullptr;}
        if(owner){
            decltype(&WTSUnRegisterSessionNotification) fn{};
            auto addr=GetProcAddress(dll,"WTSUnRegisterSessionNotification");
            std::memcpy(&fn,&addr,sizeof(fn));
            if(fn)fn(owner);
            owner=nullptr;
        }
        if(dll){FreeLibrary(dll);dll=nullptr;}
    }
};
inline std::wstring noticeText(int id){
    HRSRC rc=FindResourceW(module(),MAKEINTRESOURCEW(id),RT_RCDATA);
    if(!rc)return L"许可资源不可用";
    const auto* bytes=static_cast<const char*>(LockResource(LoadResource(module(),rc)));
    int n=int(SizeofResource(module(),rc));
    if(!bytes||!n)return L"许可资源不可用";
    std::wstring text(n,0);
    text.resize(MultiByteToWideChar(CP_UTF8,0,bytes,n,text.data(),n));
    return text;
}
inline void exportReport(HWND owner,const std::wstring& text){
    std::wstring preview=text+L"\r\n\r\n仅保存以上内容，不会自动上传。要保存到本机吗？";
    if(MessageBoxW(owner,preview.c_str(),L"墨爪 · 预览诊断报告",MB_YESNO|MB_DEFBUTTON2|MB_ICONINFORMATION)!=IDYES)return;
    wchar_t file[MAX_PATH]=L"InkPaw-1.20.0.txt";
    OPENFILENAMEW save{sizeof(save)};save.hwndOwner=owner;
    save.lpstrFile=file;save.nMaxFile=std::size(file);save.lpstrDefExt=L"txt";
    save.lpstrFilter=L"文本文档 (*.txt)\0*.txt\0";
    save.Flags=OFN_OVERWRITEPROMPT|OFN_PATHMUSTEXIST|OFN_NOCHANGEDIR|OFN_DONTADDTORECENT;
    if(!GetSaveFileNameW(&save))return;
    int n=WideCharToMultiByte(CP_UTF8,0,text.data(),int(text.size()),nullptr,0,nullptr,nullptr);
    std::string data(n,'\0');
    if(n<=0||WideCharToMultiByte(CP_UTF8,0,text.data(),int(text.size()),data.data(),n,nullptr,nullptr)!=n){
        MessageBoxW(owner,L"无法生成报告，请稍后再试。",APP_NAME,MB_OK|MB_ICONWARNING);
        return;
    }
    HANDLE f=CreateFileW(file,GENERIC_WRITE,0,nullptr,CREATE_ALWAYS,FILE_ATTRIBUTE_NORMAL,nullptr);
    DWORD written=0;
    bool ok=f!=INVALID_HANDLE_VALUE&&WriteFile(f,data.data(),n,&written,nullptr)&&written==DWORD(n);
    if(f!=INVALID_HANDLE_VALUE)CloseHandle(f);
    if(!ok)MessageBoxW(owner,L"无法保存报告，请选择可写入的位置。",APP_NAME,MB_OK|MB_ICONWARNING);
}
inline constexpr wchar_t privacy[]=
    L"跟随动画在本机使用鼠标位置、按键和滚轮状态。暂停可停止跟随和快捷键反应。\n\n"
    L"「快捷键」只检查启用的组合键状态，撤销和重做共用 Z 键。不读取剪贴板或输入正文。\n\n"
    L"输入避让使用焦点窗口、编辑区域和插入点的位置。音量反应使用系统输出音量变化，不录音。可在「偏好设置」分别关闭。\n\n"
    L"自动规则只在本机保存程序文件名，不保存路径、窗口标题或切换记录。未配置规则时，不为自动切换检查前台程序。\n\n"
    L"没有自动上传。退出程序后删除 %LOCALAPPDATA%\\InkPaw 下的设置文件和备份可清除偏好。手动导出的报告请在保存位置删除。\n\n"
    L"部分全屏游戏、远程桌面或自绘编辑器可能限制跟随与避让。反馈前请检查公开内容，勿包含个人信息。\n"
    L"github.com/JavaZeroo/InkPaw/issues";
} // namespace ink
