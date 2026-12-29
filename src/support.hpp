#pragma once
#include "platform.hpp"
#include <commdlg.h>
#include <wtsapi32.h>

namespace ink {
// Only scalar frame durations are kept. Compute order statistics on demand.
struct FrameStats {
    std::array<double,600> work{},gap{};
    unsigned pos=0,count=0;
    double last=0;
    void push(double t,double cost,int hz){
        if(last>0&&t>last&&t-last<.25&&hz>=30){
            work[pos]=cost*1000;gap[pos]=(t-last)*1000;
            pos=(pos+1)%work.size();count=std::min(count+1,unsigned(work.size()));
        }
        last=hz>=30?t:0;
    }
    std::wstring report(int hz,float scale,int cap)const{
        wchar_t line[512]{};
        swprintf(line,std::size(line),L"InkPaw 1.15.0 %ls\r\n显示器 %d Hz   缩放 %d%%   帧率上限 %d（0 为自动）\r\n近期活跃帧数 %u",
                 originalEdition?L"Original":L"Preview",hz,rnd(100*scale),cap,count);
        std::wstring info=line;
        if(!count)return info+L"\r\n暂无数据，请在桌面上移动鼠标后重试。";
        auto a=work,b=gap;
        std::sort(a.begin(),a.begin()+count);std::sort(b.begin(),b.begin()+count);
        unsigned i=(count*95-1)/100,j=(count*99-1)/100;
        swprintf(line,std::size(line),L"\r\n单帧工作耗时  P95 %.2f ms   P99 %.2f ms\r\n帧间隔  P95 %.2f ms   P99 %.2f ms",a[i],a[j],b[i],b[j]);
        return info+line;
    }
};
struct SessionEvents {
    HMODULE dll=nullptr;
    HWND owner=nullptr;
    void start(HWND w){
        dll=LoadLibraryExW(L"wtsapi32.dll",nullptr,LOAD_LIBRARY_SEARCH_SYSTEM32);
        if(!dll)return;
        decltype(&WTSRegisterSessionNotification) fn{};
        auto addr=GetProcAddress(dll,"WTSRegisterSessionNotification");
        std::memcpy(&fn,&addr,sizeof(fn));
        if(fn&&fn(w,NOTIFY_FOR_THIS_SESSION))owner=w;
    }
    void stop(){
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
    wchar_t file[MAX_PATH]=L"InkPaw-1.15.txt";
    OPENFILENAMEW save{sizeof(save)};save.hwndOwner=owner;
    save.lpstrFile=file;save.nMaxFile=std::size(file);save.lpstrDefExt=L"txt";
    save.lpstrFilter=L"文本文档 (*.txt)\0*.txt\0";
    save.Flags=OFN_OVERWRITEPROMPT|OFN_PATHMUSTEXIST|OFN_NOCHANGEDIR|OFN_DONTADDTORECENT;
    if(!GetSaveFileNameW(&save))return;
    char data[2048];
    int n=WideCharToMultiByte(CP_UTF8,0,text.data(),int(text.size()),data,sizeof(data),nullptr,nullptr);
    HANDLE f=CreateFileW(file,GENERIC_WRITE,0,nullptr,CREATE_ALWAYS,FILE_ATTRIBUTE_NORMAL,nullptr);
    DWORD written=0;
    bool ok=f!=INVALID_HANDLE_VALUE&&n>0&&WriteFile(f,data,n,&written,nullptr)&&written==DWORD(n);
    if(f!=INVALID_HANDLE_VALUE)CloseHandle(f);
    if(!ok)MessageBoxW(owner,L"无法保存报告，请选择可写入的位置。",APP_NAME,MB_OK|MB_ICONWARNING);
}
inline constexpr wchar_t privacy[]=
    L"跟随动画在本机使用鼠标位置、按键和滚轮状态。暂停可停止跟随和快捷键反应。\n\n"
    L"「快捷键」只检查启用的组合键状态，撤销和重做共用 Z 键。不读取剪贴板或输入正文。\n\n"
    L"输入避让使用焦点窗口、编辑区域和插入点的位置。音量反应使用系统输出音量变化，不录音。可在「偏好设置」分别关闭。\n\n"
    L"没有自动上传。退出程序后删除 %LOCALAPPDATA%\\InkPaw 下的设置文件和备份可清除偏好。手动导出的报告请在保存位置删除。\n\n"
    L"部分全屏游戏、远程桌面或自绘编辑器可能限制跟随与避让。反馈前请检查公开内容，勿包含个人信息。\n"
    L"github.com/JavaZeroo/InkPaw/issues";
} // namespace ink
