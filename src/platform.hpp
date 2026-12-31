#pragma once
#ifndef NOMINMAX
#define NOMINMAX
#endif
#ifndef UNICODE
#define UNICODE
#endif
#include <windows.h>
#include <windowsx.h>
#include <shellapi.h>
#include <shlobj.h>
#include <shellscalingapi.h>
#include <dwmapi.h>
#include <mmdeviceapi.h>
#include <endpointvolume.h>
#include <mmsystem.h>
#include <objidl.h>
#include <gdiplus.h>
#include <cstdio>
#include <cstring>
#include <cstdlib>
#include <cwchar>
#include <string>
#include <vector>
#include <algorithm>
#include <atomic>
#include <memory>
#include "render.hpp"
#include "workrules.hpp"
#include "mail-theme.hpp"

namespace ink {
constexpr wchar_t APP_NAME[]=L"墨爪 InkPaw";
constexpr wchar_t CTRL_CLASS[]=L"InkPaw.Tray.D265A70B";
constexpr wchar_t LAYER_CLASS[]=L"InkPaw.Layer.D265A70B";
constexpr wchar_t EDIT_CLASS[]=L"InkPaw.Panel.D265A70B";
constexpr wchar_t MUTEX_NAME[]=L"Local\\InkPaw.D265A70B-BCD2-491F-8C83-38881D364C70";
constexpr UINT WM_TRAY=WM_APP+27, WM_REOPEN=WM_APP+28, WM_VOLUME_EVENT=WM_APP+29, WM_QUIT_INK=WM_APP+30;
constexpr const wchar_t* modes[]={L"系统指针",L"圆点",L"爪印",L"仅宠物"};
constexpr int pointerModes=int(std::size(modes));
constexpr float markerSizes[]={.78f,1.f,1.36f};
constexpr Color markerColors[]={0xffc046,0x50ddba,0x58acff,0xff829a,0xb99aff};
struct MarkerStyle {
    int size=1,color=0;
    float scale()const{return markerSizes[size];}
    Color accent()const{return markerColors[color];}
};
inline int markerFor(int mode,bool down){return mode==3?int(down):mode;}
constexpr const wchar_t* keyNames[]={L"关闭",L"Ctrl+Alt+P",L"Ctrl+Alt+Shift+P"};
constexpr int keyCount=int(std::size(keyNames));
inline UINT keyMods(int key){return MOD_CONTROL|MOD_ALT|MOD_NOREPEAT|(key==2?MOD_SHIFT:0);}
constexpr int rates[]={0,60,90,120,144,165,240,360};
constexpr int sizes[]={40,52,68,84,104,132,164,208};
constexpr int speedLimits[]={easyFollow,autoFollow,quickFollow};
constexpr const wchar_t* speedNames[]={L"悠闲",L"自然",L"紧跟"};
static_assert(std::size(speedLimits)==std::size(speedNames));
constexpr int sleeps[]={2,6,12,30,60,0};
constexpr const wchar_t* responseNames[]={L"柔和",L"平衡",L"灵敏"};
inline double now(){
    static double freq=[](){LARGE_INTEGER f;QueryPerformanceFrequency(&f);return double(f.QuadPart);}();
    LARGE_INTEGER q;QueryPerformanceCounter(&q);return q.QuadPart/freq;
}
inline bool has(const int* array,int n,int value){
    return std::find(array,array+n,value)!=array+n;
}
inline int rnd(float v){return int(std::lround(v));}
inline POINT point(V v){return {rnd(v.x),rnd(v.y)};}
inline V vec(POINT v){return {float(v.x),float(v.y)};}
inline POINT mousePoint(){POINT p{};GetCursorPos(&p);return p;}
inline HINSTANCE module(){return GetModuleHandleW(nullptr);}
inline HICON appIcon(int side){
    return (HICON)LoadImageW(module(),MAKEINTRESOURCEW(1),IMAGE_ICON,side,side,LR_SHARED);
}
struct Settings {
    int pet=Ink,size=68,rate=0,mode=1,rest=12,iris=0,hotkey=1,response=1,maxSpeed=autoFollow;
    bool outline=true,shadow=true,sound=true,shake=true,volume=true,avoidText=true,keyFx=true,roll=true;
    bool precision=false,fadeText=true,sleepLook=true,excludePet=false;
    RuleBook rules;
    bool mail=false,reduced=false,contrast=false;
    MailTheme theme;
    Pet lastBuiltin=defaultPet; // A temporary extension never replaces the saved choice.
    int ruleMode=-1; // Session state only. Keep the saved default independent.
    bool precise()const{return ruleMode<0?precision:ruleMode==1;}
    bool playful()const{return !precise()&&!reduced;}
    static constexpr int allShortcuts=(1<<shortcuts.size())-1;
    int disabledKeys=0;
    MarkerStyle dot{},paw{};
    MarkerStyle marker(int which)const{return which==2?paw:dot;}
    int pointerMode()const{return precise()?0:mode;}
    bool reactions()const{return keyFx&&playful()&&disabledKeys!=allShortcuts;}
    bool allows(Shortcut key)const{
        for(unsigned i=0;i<shortcuts.size();++i)
            if(shortcuts[i].action==key)return !(disabledKeys&(1<<i));
        return false;
    }
    static Settings firstUse(){
        Settings cfg;
        cfg.pet=defaultPet;cfg.mode=0;
        return cfg;
    }
    int actualSpeed()const{return rnd(size*RunningGait::pace(maxSpeed,float(size)));}
    void adjustSpeed(int sign){
        int maximum=rnd(size*RunningGait::topPace);
        int change=size<68?25:50;
        int v=std::clamp(actualSpeed()+sign*change,100,maximum);
        maxSpeed=v==maximum?quickFollow:v;
    }
    Style style(const MailTheme& palette)const{
        return {Pet(pet),outline,shadow,irises[iris],mail,reduced,palette.leather,palette.trim,palette.flap};
    }
    Style style()const{return style(theme);}
    static std::wstring file(bool ensure){
        PWSTR directory=nullptr;
        if(FAILED(SHGetKnownFolderPath(FOLDERID_LocalAppData,0,nullptr,&directory)))return {};
        std::wstring dir=directory;CoTaskMemFree(directory);dir+=L"\\InkPaw";
        if(ensure&&!CreateDirectoryW(dir.c_str(),nullptr)&&GetLastError()!=ERROR_ALREADY_EXISTS)return {};
        return dir+(originalEdition?L"\\settings-original.ini":L"\\settings.ini");
    }
    static std::wstring source(){
        auto path=file(false);
        if(originalEdition&&!path.empty()&&GetFileAttributesW(path.c_str())==INVALID_FILE_ATTRIBUTES)
            path=path.substr(0,path.find_last_of(L'\\')+1)+L"settings.ini";
        return path;
    }
    static constexpr int schema=3;
    static int version(const std::wstring& path){
        return int(GetPrivateProfileIntW(L"InkPaw",L"SchemaVersion",0,path.c_str()));
    }
    enum class Load { Missing, Current, Migrate, ReadOnly };
    // Hold a shared read handle throughout profile loading. An unreadable
    // existing INI must never become a "new" profile full of defaults.
    Load startup(const std::wstring& path){
        if(path.empty())return Load::ReadOnly;
        HANDLE fileHandle=CreateFileW(path.c_str(),GENERIC_READ,FILE_SHARE_READ,nullptr,OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL,nullptr);
        if(fileHandle==INVALID_HANDLE_VALUE){
            DWORD error=GetLastError();
            return error==ERROR_FILE_NOT_FOUND||error==ERROR_PATH_NOT_FOUND?Load::Missing:Load::ReadOnly;
        }
        int v=version(path);
        if(v>=0&&v<=schema)load(path);
        CloseHandle(fileHandle);
        if(v<0||v>schema)return Load::ReadOnly;
        return v==schema?Load::Current:Load::Migrate;
    }
    static std::wstring previousSettings(const std::wstring& main){
        auto slash=main.find_last_of(L'\\');
        if(slash==std::wstring::npos||originalEdition)return {};
        return main.substr(0,slash+1)+L"settings-original.ini";
    }
    static std::wstring snapshot(const std::wstring& path){return path+L".pre-1.17";}
    static bool backup(const std::wstring& path){
        if(path.empty())return false;
        DWORD attributes=GetFileAttributesW(path.c_str());
        if(attributes==INVALID_FILE_ATTRIBUTES)
            return GetLastError()==ERROR_FILE_NOT_FOUND||GetLastError()==ERROR_PATH_NOT_FOUND;
        int prior=version(path);
        if(prior==schema)return true;
        if(prior<0||prior>schema)return false; // leave a newer format intact
        auto copy=snapshot(path);
        auto temp=copy+L".tmp";
        if(!CopyFileW(path.c_str(),temp.c_str(),FALSE))return false;
        if(MoveFileExW(temp.c_str(),copy.c_str(),MOVEFILE_WRITE_THROUGH|MOVEFILE_REPLACE_EXISTING))return true;
        DeleteFileW(temp.c_str());return false;
    }
    void load(const std::wstring& path=file(false)){
        if(path.empty())return;
        auto get=[&](const wchar_t* key,int fallback){
            return int(GetPrivateProfileIntW(L"InkPaw",key,fallback,path.c_str()));
        };
        pet=releasePet(get(L"Pet",pet));
        int v=get(L"Size",size);if(has(sizes,int(std::size(sizes)),v))size=v;
        v=get(L"Rate",rate);if(has(rates,int(std::size(rates)),v))rate=v;
        v=get(L"MaxSpeed",maxSpeed);
        if(v==0)maxSpeed=quickFollow;
        else if(has(speedLimits,int(std::size(speedLimits)),v)||(v>=100&&v<=2700))maxSpeed=v;
        v=get(L"Sleep",rest);if(has(sleeps,int(std::size(sleeps)),v))rest=v;
        mode=std::clamp(get(L"Marker",mode),0,pointerModes-1);
        iris=std::clamp(get(L"Eyes",iris),0,int(std::size(irises))-1);
        outline=get(L"Outline",outline)!=0;shadow=get(L"Shadow",shadow)!=0;
        sound=get(L"Sound",sound)!=0;shake=get(L"Shake",shake)!=0;
        volume=get(L"Volume",volume)!=0;hotkey=std::clamp(get(L"Hotkey",hotkey),0,keyCount-1);
        avoidText=get(L"AvoidText",avoidText)!=0;
        keyFx=get(L"Shortcuts",keyFx)!=0;
        roll=get(L"Roll",1)!=0;
        precision=get(L"Precision",0)!=0;
        fadeText=get(L"FadeText",1)!=0;sleepLook=get(L"SleepLook",1)!=0;
        excludePet=get(L"ExcludePet",0)==1;
        rules.fullScreen=get(L"HideFullScreen",0)!=0;
        rules.load(path.c_str());
        mail=get(L"Mail",0)!=0;reduced=get(L"Reduced",0)!=0;contrast=get(L"Contrast",0)!=0;
        disabledKeys=get(L"DisabledKeys",0)&allShortcuts;
        auto readStyle=[&](const wchar_t* sizeName,const wchar_t* colorName){
            int size=get(sizeName,1),color=get(colorName,0);
            return MarkerStyle{size>=0&&size<int(std::size(markerSizes))?size:1,
                               color>=0&&color<int(std::size(markerColors))?color:0};
        };
        dot=readStyle(L"DotSize",L"DotColor");paw=readStyle(L"PawSize",L"PawColor");
        response=std::clamp(get(L"Response",response),0,int(std::size(responseNames))-1);
    }
    bool save(const std::wstring& path=file(true))const{
        if(!backup(path))return false;
        char data[720];
        int n=std::snprintf(data,sizeof(data),
            "[InkPaw]\r\nSchemaVersion=%d\r\nPet=%d\r\nSize=%d\r\nRate=%d\r\nMarker=%d\r\nSleep=%d\r\nEyes=%d\r\n"
            "Outline=%d\r\nShadow=%d\r\nSound=%d\r\nShake=%d\r\nVolume=%d\r\nHotkey=%d\r\nAvoidText=%d\r\nResponse=%d\r\nShortcuts=%d\r\nMaxSpeed=%d\r\nRoll=%d\r\n"
            "Precision=%d\r\nFadeText=%d\r\nSleepLook=%d\r\nDisabledKeys=%d\r\nDotSize=%d\r\nDotColor=%d\r\nPawSize=%d\r\nPawColor=%d\r\n"
            "HideFullScreen=%d\r\nMail=%d\r\nReduced=%d\r\nContrast=%d\r\nExcludePet=%d\r\n",
            schema,int(pet==LocalPet?lastBuiltin:releasePet(pet)),size,rate,mode,rest,iris,int(outline),int(shadow),int(sound),int(shake),int(volume),hotkey,int(avoidText),response,int(keyFx),maxSpeed,int(roll),
            int(precision),int(fadeText),int(sleepLook),disabledKeys,dot.size,dot.color,paw.size,paw.color,
            int(rules.fullScreen),int(mail),int(reduced),int(contrast),int(excludePet));
        if(n<=0||size_t(n)>=sizeof(data))return false;
        const std::string payload=std::string(data,size_t(n))+rules.serialize();
        std::wstring tmp=path+L".new";
        HANDLE f=CreateFileW(tmp.c_str(),GENERIC_WRITE,0,nullptr,CREATE_ALWAYS,FILE_ATTRIBUTE_NORMAL,nullptr);
        if(f==INVALID_HANDLE_VALUE)return false;
        DWORD wrote=0;
        bool ok=WriteFile(f,payload.data(),DWORD(payload.size()),&wrote,nullptr)&&wrote==payload.size()&&FlushFileBuffers(f);
        CloseHandle(f);
        if(ok&&MoveFileExW(tmp.c_str(),path.c_str(),MOVEFILE_REPLACE_EXISTING|MOVEFILE_WRITE_THROUGH))return true;
        DeleteFileW(tmp.c_str());return false;
    }
};

struct Monitor {
    HMONITOR which=nullptr;
    RECT screen{0,0,1920,1080},work=screen;
    float dpi=1;
    int hz=60;
    // Query only on display changes or seam crossings, never per frame.
    // Monitor handles may be reassigned when a display is reconnected.
    static bool present(RECT bounds){
        HMONITOR display=MonitorFromRect(&bounds,MONITOR_DEFAULTTONULL);
        MONITORINFO info{sizeof(info)};
        return display&&GetMonitorInfoW(display,&info)&&EqualRect(&bounds,&info.rcMonitor);
    }
    static float readDpi(HMONITOR display){
        UINT x=96,y=96;
        if(!display||FAILED(GetDpiForMonitor(display,MDT_EFFECTIVE_DPI,&x,&y)))return 0;
        return std::clamp(float(x)/96.f,1.f,5.f);
    }
    // A button message may precede the paint that notices a monitor
    // crossing. Its hit-test scale belongs to the press location, not
    // to the previous paint or the gradually resizing skeleton.
    float pressDpi(POINT at,bool refresh)const{
        if(!refresh&&PtInRect(&screen,at))return dpi;
        if(!which)return 0;
        return readDpi(MonitorFromPoint(at,MONITOR_DEFAULTTONEAREST));
    }
    bool update(POINT pt,bool force=false){
        HMONITOR next=MonitorFromPoint(pt,MONITOR_DEFAULTTONEAREST);
        if(which==next&&!force)return false;
        MONITORINFOEXW info{};info.cbSize=sizeof(info);
        if(!GetMonitorInfoW(next,&info))return false;
        which=next;screen=info.rcMonitor;work=info.rcWork;
        dpi=readDpi(next);
        if(!dpi)dpi=std::clamp(float(GetDpiForSystem())/96.f,1.f,5.f);
        DEVMODEW mode{};mode.dmSize=sizeof(mode);
        hz=60;
        if(EnumDisplaySettingsW(info.szDevice,ENUM_CURRENT_SETTINGS,&mode)&&mode.dmDisplayFrequency>=24)
            hz=int(mode.dmDisplayFrequency);
        for(int normal:{60,75,90,100,120,144,165,180,200,240,280,360,480,540})
            if(hz==normal-1)hz=normal;
        return true;
    }
    int target(int limit)const{return limit?limit:std::clamp(hz,30,540);}
};
struct Surface {
    HDC dc=nullptr;
    HBITMAP bmp=nullptr,old=nullptr;
    Color* pixels=nullptr;
    int width=0,height=0;
    Surface()=default;
    Surface(const Surface&)=delete;
    Surface& operator=(const Surface&)=delete;
    ~Surface(){reset();}
    void reset(){
        if(dc&&old)SelectObject(dc,old);
        if(bmp)DeleteObject(bmp);
        if(dc)DeleteDC(dc);
        bmp=old=nullptr;dc=nullptr;pixels=nullptr;width=height=0;
    }
    bool resize(int w,int h){
        if(w==width&&h==height&&pixels)return true;
        reset();
        if(w<=0||h<=0||w>8192||h>8192)return false;
        BITMAPINFO bi{};bi.bmiHeader.biSize=sizeof(BITMAPINFOHEADER);
        bi.bmiHeader.biWidth=w;bi.bmiHeader.biHeight=-h;
        bi.bmiHeader.biPlanes=1;bi.bmiHeader.biBitCount=32;bi.bmiHeader.biCompression=BI_RGB;
        dc=CreateCompatibleDC(nullptr);
        if(!dc)return false;
        bmp=CreateDIBSection(dc,&bi,DIB_RGB_COLORS,(void**)&pixels,nullptr,0);
        if(!bmp||!pixels){reset();return false;}
        old=(HBITMAP)SelectObject(dc,bmp);
        if(!old||old==HGDI_ERROR){old=nullptr;reset();return false;}
        width=w;height=h;return true;
    }
};
struct Layer {
    HWND window=nullptr;
    Surface frame;
    bool visible=false;
    bool create(){
        window=CreateWindowExW(WS_EX_TOOLWINDOW|WS_EX_NOACTIVATE|WS_EX_TOPMOST|WS_EX_TRANSPARENT|WS_EX_LAYERED,
            LAYER_CLASS,L"",WS_POPUP,0,0,1,1,nullptr,nullptr,module(),nullptr);
        return window!=nullptr;
    }
    bool present(POINT pos,BYTE opacity=255){
        if(!window||!frame.dc)return false;
        SIZE s={frame.width,frame.height};POINT zero{};
        BLENDFUNCTION blend{AC_SRC_OVER,0,opacity,AC_SRC_ALPHA};
        if(!UpdateLayeredWindow(window,nullptr,&pos,&s,frame.dc,&zero,0,&blend,ULW_ALPHA))return false;
        if(!visible){
            visible=SetWindowPos(window,HWND_TOPMOST,0,0,0,0,SWP_NOSIZE|SWP_NOMOVE|SWP_NOACTIVATE|SWP_SHOWWINDOW)!=FALSE;
        }
        return visible;
    }
    void raise(){
        if(visible)SetWindowPos(window,HWND_TOPMOST,0,0,0,0,SWP_NOSIZE|SWP_NOMOVE|SWP_NOACTIVATE|SWP_NOOWNERZORDER);
    }
    void hide(){
        if(window&&visible){ShowWindow(window,SW_HIDE);visible=false;}
    }
    void close(){if(window)DestroyWindow(window);window=nullptr;visible=false;frame.reset();}
};
struct Timer {
    HANDLE wait=nullptr;
    bool fast=false,period=false;
    Timer(){
        wait=CreateWaitableTimerExW(nullptr,nullptr,2,TIMER_MODIFY_STATE|SYNCHRONIZE);
        if(wait)fast=true;
        else wait=CreateWaitableTimerW(nullptr,FALSE,nullptr);
    }
    void waitMessages(){
        if(wait)CancelWaitableTimer(wait);
        if(period){timeEndPeriod(1);period=false;}
        MsgWaitForMultipleObjectsEx(0,nullptr,INFINITE,QS_ALLINPUT,MWMO_INPUTAVAILABLE);
    }
    void restUntil(double deadline){
        double gap=deadline-now();
        if(gap<=0)return;
        if(!fast&&!period)period=timeBeginPeriod(1)==TIMERR_NOERROR;
        LARGE_INTEGER when;
        when.QuadPart=-std::max<LONGLONG>(1,LONGLONG(gap*1e7));
        if(wait&&SetWaitableTimer(wait,&when,0,nullptr,nullptr,FALSE)){
            MsgWaitForMultipleObjectsEx(1,&wait,INFINITE,QS_ALLINPUT,MWMO_INPUTAVAILABLE);
        }else{
            MsgWaitForMultipleObjectsEx(0,nullptr,std::max<DWORD>(1,DWORD(gap*1000)),QS_ALLINPUT,MWMO_INPUTAVAILABLE);
        }
    }
    ~Timer(){if(wait)CloseHandle(wait);if(period)timeEndPeriod(1);}
};

struct AudioCue {
    LPCWSTR audio[4]{};
    void init(){
        for(int i=0;i<4;i++){
            HRSRC rc=FindResourceW(module(),MAKEINTRESOURCEW(101+i),RT_RCDATA);
            if(rc)audio[i]=static_cast<LPCWSTR>(LockResource(LoadResource(module(),rc)));
        }
    }
    static int cue(int pet,Clip which){
        return isCat(pet)?(which==Purr?1:0):(pet<=Golden?2:3);
    }
    void play(int pet,Clip which){
        int i=cue(pet,which);
        if(audio[i])PlaySoundW(audio[i],nullptr,SND_ASYNC|SND_MEMORY|SND_NODEFAULT);
    }
    void stop(){if constexpr(hasPetSounds)PlaySoundW(nullptr,nullptr,0);}
};

// Only endpoint volume changes are observed. No microphone, keyboard hook or audio capture.
class Loudness final:public IAudioEndpointVolumeCallback {
    std::atomic<ULONG> refs{1};
    std::atomic<HWND> target{nullptr};
    IAudioEndpointVolume* endpoint=nullptr;
    std::wstring id;
public:
    HRESULT STDMETHODCALLTYPE QueryInterface(REFIID iid,void** result) override{
        if(!result)return E_POINTER;
        if(iid==IID_IUnknown||iid==__uuidof(IAudioEndpointVolumeCallback)){
            *result=static_cast<IAudioEndpointVolumeCallback*>(this);AddRef();return S_OK;
        }
        *result=nullptr;return E_NOINTERFACE;
    }
    ULONG STDMETHODCALLTYPE AddRef()override{return ++refs;}
    ULONG STDMETHODCALLTYPE Release()override{
        ULONG n=--refs;if(!n)delete this;return n;
    }
    HRESULT STDMETHODCALLTYPE OnNotify(PAUDIO_VOLUME_NOTIFICATION_DATA d)override{
        auto h=target.load();
        if(h&&d)PostMessageW(h,WM_VOLUME_EVENT,d->bMuted!=FALSE,0);
        return S_OK;
    }
    void disconnect(){
        target=nullptr;
        if(endpoint){
            endpoint->UnregisterControlChangeNotify(this);
            endpoint->Release();endpoint=nullptr;
        }
        id.clear();
    }
    bool connect(HWND owner){
        IMMDeviceEnumerator* devices=nullptr;IMMDevice* speaker=nullptr;
        if(FAILED(CoCreateInstance(__uuidof(MMDeviceEnumerator),nullptr,CLSCTX_INPROC_SERVER,
            __uuidof(IMMDeviceEnumerator),(void**)&devices)))return false;
        HRESULT hr=devices->GetDefaultAudioEndpoint(eRender,eMultimedia,&speaker);
        devices->Release();
        if(FAILED(hr)){disconnect();return false;}
        LPWSTR name=nullptr;
        if(SUCCEEDED(speaker->GetId(&name))){
            if(endpoint&&id==name){CoTaskMemFree(name);speaker->Release();return true;}
        }
        disconnect();if(name){id=name;CoTaskMemFree(name);}
        hr=speaker->Activate(__uuidof(IAudioEndpointVolume),CLSCTX_INPROC_SERVER,nullptr,(void**)&endpoint);
        speaker->Release();
        if(FAILED(hr)||!endpoint)return false;
        if(FAILED(endpoint->RegisterControlChangeNotify(this))){endpoint->Release();endpoint=nullptr;return false;}
        target=owner;return true;
    }
};
} // namespace ink
