#pragma once
#include "platform.hpp"

namespace ink {
// The marker belongs to the monitor under the pointer. The moving skeleton
// belongs to the screen the body has actually reached. All distances passed
// to IK remain in virtual desktop pixels throughout a scale transition.
struct BodyScale {
    struct Spring {
        float value=1,target=1,speed=0,reserve=1;
        bool moving()const{return value!=target||speed!=0;}
        void reset(float x){value=target=reserve=x;speed=0;}
        void advance(float dt){
            if(!moving()){reserve=value;return;}
            // A critically damped spring in log scale preserves velocity
            // on a reversal and bounds the relative change per frame.
            constexpr float k=29.f;
            float delta=std::log(value/target),v=speed+k*delta,decay=std::exp(-k*dt);
            float next=(delta+v*dt)*decay;
            speed=std::clamp((speed-k*v*dt)*decay,-2.65f,2.65f);
            float step=std::min(.042f,dt*2.65f);
            value*=std::exp(std::clamp(next-delta,-step,step));
            if(std::abs(value-target)<target*.0001f&&std::abs(speed)<.003f){value=target;speed=0;}
            reserve=moving()?std::max({reserve,value,target}):value;
        }
    } dpi,pixels;
    RECT screen{};
    double last=-1;
    bool moving()const{return dpi.moving()||pixels.moving();}
    static bool entered(V center,RECT from,RECT to,float margin){
        // Hysteresis only along the shared edge. A pet following the top of
        // the desktop may have its center above both monitors.
        if(from.right<=to.left&&center.x<to.left+margin)return false;
        if(from.left>=to.right&&center.x>to.right-margin)return false;
        if(from.bottom<=to.top&&center.y<to.top+margin)return false;
        if(from.top>=to.bottom&&center.y>to.bottom-margin)return false;
        return true;
    }
    // On a hot-unplug the old shared edge is no longer a seam. Keeping
    // its hysteresis would prevent a pet at the edge from ever resizing.
    // Change only the bounds. The springs, velocity and planted paws live on.
    template<class Present>
    void checkLayout(const Monitor& current,Present present){
        if(last>=0&&!EqualRect(&screen,&current.screen)&&!present(screen))
            screen=current.screen;
    }
    void sample(double t,const Monitor& pointer,V at,V center,bool visible,float logical){
        if(!visible||last<0||t<last){
            screen=pointer.screen;last=t;
            dpi.reset(pointer.dpi);
            pixels.reset(std::min(432.f,logical*pointer.dpi));
            return;
        }
        float dt=std::clamp(float(t-last),0.f,.035f);last=t;
        // The body can already extend over a horizontal seam when the
        // pointer rests just below it. Ignore one-pixel pointer chatter too.
        if(entered(at,screen,pointer.screen,4)&&entered(center,screen,pointer.screen,12)){
            screen=pointer.screen;dpi.target=pointer.dpi;
        }
        // A manual resize and a monitor crossing can overlap. Limit the
        // combined change in physical leg length, not each factor in turn.
        pixels.target=std::min(432.f,logical*dpi.target);
        dpi.advance(dt);pixels.advance(dt);
    }
};

// A text editor is allowed to hide its pointer while the user types.
// The location and the HCURSOR have separate lifetimes.
struct CursorSample {
    POINT at{};
    HCURSOR shape=nullptr;
    DWORD flags=0;
    bool located=false,queried=false;
    bool shown()const{return queried&&shape&&(flags&CURSOR_SHOWING);}
    bool suppressed()const{return (flags&CURSOR_SUPPRESSED)!=0;}
    static CursorSample read(){
        CursorSample result;
        CURSORINFO ci{sizeof(ci)};
        if(GetCursorInfo(&ci)){
            result.queried=true;
            result.at=ci.ptScreenPos;result.flags=ci.flags;result.shape=ci.hCursor;
        }
        // Some applications report a null shape with an outdated position.
        result.located=result.shown()||GetCursorPos(&result.at);
        return result;
    }
};

// This check only runs for a sustained invisible pointer, never on every frame.
inline bool exclusivePointer(POINT pt){
    RECT clip{};
    if(GetClipCursor(&clip)&&
        (clip.right-clip.left<GetSystemMetrics(SM_CXVIRTUALSCREEN)||
         clip.bottom-clip.top<GetSystemMetrics(SM_CYVIRTUALSCREEN)))return true;
    HWND window=GetForegroundWindow();
    if(!window||window==GetShellWindow()||window==GetDesktopWindow()||IsIconic(window))return false;
    if((GetWindowLongPtrW(window,GWL_STYLE)&WS_CAPTION)==WS_CAPTION)return false;
    RECT bounds{};
    MONITORINFO info{sizeof(info)};
    if(!GetWindowRect(window,&bounds)||!GetMonitorInfoW(MonitorFromPoint(pt,MONITOR_DEFAULTTONEAREST),&info))return false;
    const RECT& screen=info.rcMonitor;
    return bounds.left<=screen.left&&bounds.top<=screen.top&&
           bounds.right>=screen.right&&bounds.bottom>=screen.bottom;
}

// Native popup menus and combo boxes have a smaller hot area. Query
// just the window class (no menu text). Custom-drawn menus are left alone.
struct MenuZoom {
    double pollAt=0,prior=-1,exitAfter=-1;
    BodyScale::Spring scale;
    bool inside=false;
    float weight()const{return sat(2*(1-scale.value));}
    static bool isMenuClass(const wchar_t* name){
        return !wcscmp(name,L"#32768")||!_wcsicmp(name,L"ComboLBox");
    }
    static bool overPopup(POINT at){
        HWND w=WindowFromPoint(at);
        wchar_t name[64]{};
        return w&&GetClassNameW(w,name,int(std::size(name)))>0&&isMenuClass(name);
    }
    float advance(double t,bool over,float logicalSize,bool parked=false){
        float dt=prior<0?.008f:std::clamp(float(t-prior),0.f,.10f);
        prior=t;
        if(over)exitAfter=t+.077;
        inside=over||t<exitAfter;
        // Resuming after a missed paint must not shrink the skeleton by
        // half while its planted feet still occupy the old footprint.
        // Keep the same per-frame limit as a monitor transition.
        // A parked pet already cleared the editor. Animate the actual
        // scale so a hidden menu transition cannot surface on recall.
        scale.target=inside&&!parked?.5f:1.f;
        scale.advance(std::min(.035f,dt*(scale.target<1?2.2f:1.6f)));
        return mix(1.f,std::clamp(28.f/logicalSize,.50f,1.f),weight());
    }
    bool hit=false;
    float sample(double t,POINT pos,float logicalSize,bool parked){
        if(t>=pollAt){
            hit=overPopup(pos);
            pollAt=t+.042;
        }
        return advance(t,hit,logicalSize,parked);
    }
    bool moving()const{return scale.moving();}
};

struct CursorTrack {
    POINT anchor{};
    HCURSOR shape=nullptr;
    double missing=-1,checkAt=0;
    bool moved=false;
    void reset(){*this=CursorTrack{};}
    bool needsCheck(double t,const CursorSample& s)const{
        return !s.shown()&&shape&&missing>=0&&t>=checkAt;
    }
    bool update(double t,const CursorSample& s,bool exclusive){
        if(!s.located||s.suppressed()){reset();return false;}
        if(s.shown()){
            anchor=s.at;shape=s.shape;missing=-1;moved=false;
            return true;
        }
        // Never create a new overlay over a game that already owns the pointer.
        if(!shape)return false;
        if(missing<0){missing=t;checkAt=t+.32;}
        const V delta=vec(s.at)-vec(anchor);
        moved|=delta.dot(delta)>16.f;
        if((!s.queried&&t-missing>=.16)||(moved&&t-missing>=.20)||exclusive){
            reset();return false;
        }
        if(t>=checkAt)checkAt=t+.45;
        return true;
    }
};
} // namespace ink
