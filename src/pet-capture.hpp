#pragma once
#include "platform.hpp"

namespace ink {
// A preference for Windows capture tools, not a privacy boundary. The marker
// has its own HWND and must continue to indicate the unfiltered click point.
struct WindowsCapture {
    static constexpr DWORD exclude=0x11; // WDA_EXCLUDEFROMCAPTURE
    static bool supported(){
        // Older Windows interprets 0x11 as WDA_MONITOR (a black box).
        OSVERSIONINFOEXW v{};v.dwOSVersionInfoSize=sizeof(v);v.dwBuildNumber=19041;
        BOOL desktop=FALSE;
        return VerifyVersionInfoW(&v,VER_BUILDNUMBER,VerSetConditionMask(0,VER_BUILDNUMBER,VER_GREATER_EQUAL))&&
            SUCCEEDED(DwmIsCompositionEnabled(&desktop))&&desktop;
    }
    static bool set(HWND w,bool hide){
        DWORD wanted=hide?exclude:WDA_NONE,actual=0;
        return w&&SetWindowDisplayAffinity(w,wanted)&&GetWindowDisplayAffinity(w,&actual)&&actual==wanted;
    }
};

struct PetCapture {
    enum State { Normal, Excluded, Unavailable, Failed, Unknown } state=Normal;
    // Use only at startup, on user request and after display/session changes.
    // Keep a failed attempt separate from the saved preference.
    template<class Backend>
    bool apply(HWND pet,bool hide,Backend& api){
        if(hide&&!api.supported()){
            state=Unavailable;return false;
        }
        if(api.set(pet,hide)){
            state=hide?Excluded:Normal;return true;
        }
        // A failed readback is ambiguous. Prefer normal captures and never
        // advertise exclusion until Windows has confirmed the actual value.
        if(hide&&api.set(pet,false))state=Failed;
        else state=Unknown;
        return false;
    }
    bool set(HWND pet,bool hide){
        WindowsCapture api;
        return apply(pet,hide,api);
    }
    const wchar_t* note(int marker)const{
        if(state==Unavailable)return L"此环境暂不支持排除宠物。共享前可用演示模式收起。";
        if(state==Failed)return L"设置未生效。可重试或用演示模式收起宠物。";
        if(state==Unknown)return L"未能核实截图设置。请重试或用演示模式收起宠物。";
        if(state==Excluded&&marker==3)return L"仅宠物模式下共享画面可能看不到落点，可恢复系统指针。";
        if(state==Excluded)return L"已向 Windows 设置排除。指针设置不变，共享前请先预览。";
        return L"仅影响支持的截图工具。共享前请先预览，指针标记不变。";
    }
};
} // namespace ink
