// Noninteractive Windows integration. Create real EDIT controls on a private,
// never displayed desktop. Query our thread's actual caret, control and focus.
// Do not move the user's mouse, send desktop keys, or access the clipboard.
#include "../src/application.hpp"
#include <cstdio>
using namespace ink;
#define VERIFY(x) do {if(!(x)){std::fprintf(stderr,"Editor line %d: %s (Win32 %lu)\n",__LINE__,#x,GetLastError());return 1;}}while(false)

struct LocalEditor {
    static HWND owner(){return GetActiveWindow();}
    static HWND focus(){return GetFocus();}
    static FieldInfo field(){return nativeField(GetCurrentThreadId());}
};

// A focused VS Code editor can expose UIA_EditControlTypeId with an
// empty rectangle and no native caret. Replay cached metadata only.
struct DrawnEditor:LocalEditor {
    static FieldInfo field(){return {};}
};
int testCustomEditor(HWND window){
    SetActiveWindow(window);SetFocus(GetDlgItem(window,100));
    Monitor mon;mon.screen=mon.work={0,0,1920,1080};
    int samples=0;
    for(float dpi:{1.f,1.5f,2.f})for(float size:{40.f,84.f,208.f}){
        mon.dpi=dpi;
        for(int mode:{0,1,2}){
            Writing w;auto& s=w.s;
            POINT start{850,440};
            s.initialized=true;s.at=vec(start);s.owner=window;
            s.field.edit=mode!=0;s.field.document=mode==0;
            if(mode==0)s.field.field={0,0,1200,800};
            if(mode==2)s.field.field={520,336,1180,492};
            s.askedAt=0;s.clicked=true;s.clickAt=0;
            RECT zone=w.check<DrawnEditor>(.3,start,w.text,true,false,mon,size*dpi,nullptr);
            if(mode==0){VERIFY(!usableField(zone));continue;}
            RECT expected=protectedText(s.field,start,mon.work,dpi,size*dpi);
            VERIFY(usableField(zone)&&EqualRect(&zone,&expected));
            // Keep this area even if the next UIA response has no bounds.
            // Walking the mouse inside the same editor must not pull it along.
            s.field.field={};
            for(int j=0;j<9;++j){
                double t=.42+j*.19;POINT next{850+j*19,440};
                w.mouseAction(t,false,true);s.askedAt=t;
                w.check<DrawnEditor>(t,next,w.text,true,false,mon,size*dpi,nullptr);
                zone=w.check<DrawnEditor>(t+.1,next,w.text,true,false,mon,size*dpi,nullptr);
                VERIFY(EqualRect(&zone,&expected));
                ++samples;
            }
            SetFocus(GetDlgItem(window,101));
            zone=w.check<DrawnEditor>(2.8,start,w.text,true,false,mon,size*dpi,nullptr);
            VERIFY(!usableField(zone)&&w.departed);
            SetFocus(GetDlgItem(window,100));
        }
    }
    printf("Custom editor: %d retained areas with empty or disappearing UIA bounds. Document ignored. Focus change released.\n",samples);
    return 0;
}

int exercise(HWND window,int hz,int &verified,int &edited,int &returns){
    HWND field=GetDlgItem(window,100),next=GetDlgItem(window,101);
    SetActiveWindow(window);SetFocus(field);
    VERIFY(GetActiveWindow()==window&&GetFocus()==field);
    RECT bounds{};VERIFY(GetWindowRect(field,&bounds));
    auto info=LocalEditor::field();
    VERIFY(info.edit&&info.hasField()&&info.hasCaret()&&EqualRect(&bounds,&info.field));
    V origin{(bounds.left+bounds.right)*.5f,(bounds.top+bounds.bottom)*.5f};
    App a;a.test=true;
    a.config.pet=Ink;a.config.sound=a.config.shake=false;
    a.config.size=84;a.config.maxSpeed=quickFollow;a.config.response=2;
    a.monitor.screen=a.monitor.work={0,0,1920,1080};
    a.motion.start(0,origin,-.68f);
    V at=origin,park{},head{};
    RECT area=protectedText(info,point(at),a.monitor.work,1,84);
    bool began=false,notified=false;
    int clear=0;
    std::vector<Color> raw(230*256);
    for(int i=0;i<=hz*7;++i){
        double t=double(i)/hz;
        auto event=[&](float q){return rnd(q*hz)==i;};
        auto tap=[&](){a.mouseButton(t,1,true,at);a.mouseButton(t+.0001,1,false,at);};
        if(event(.15f))tap();
        if(event(.22f)){
            SendMessageW(field,EM_SETSEL,0,-1);
            SendMessageW(field,EM_REPLACESEL,FALSE,LPARAM(L"one\r\ntwo\r\nthree\r\nfour\r\nfive\r\nsix\r\nseven\r\neight\r\nnine\r\nten"));
        }
        if(event(2.f)){SendMessageW(field,EM_LINESCROLL,0,-2);a.wheel(t,120,at);}
        if(event(2.4f)){at=origin+V{-220,0};SendMessageW(field,EM_SETSEL,4,4);tap();}
        if(event(2.62f)){a.mouseButton(t,1,true,at);SendMessageW(field,EM_SETSEL,4,14);}
        if(t>2.65&&t<3.08)at=origin+V{mix(-220,423,sm(2.65f,3.08f,float(t))),0};
        if(event(3.15f)){at=origin+V{112,0};a.mouseButton(t,1,false,at);}
        if(event(3.35f)){
            SendMessageW(field,EM_REPLACESEL,FALSE,LPARAM(L"local fixture"));
            a.react(Shortcut::Paste,t,false);
        }
        if(event(3.85f)){at={origin.x,float(bounds.bottom+34)};tap();}
        if(event(4.18f))a.wheel(t,5,at);
        if(event(4.8f))SetFocus(next);
        MSG msg;while(PeekMessageW(&msg,nullptr,0,0,PM_REMOVE)){TranslateMessage(&msg);DispatchMessage(&msg);}
        RECT zone=a.writing.check<LocalEditor>(t,point(at),a.writing.text,true,
            a.editingButtons||a.motion.buttons,a.monitor,84,nullptr,a.editingButtons!=0);
        notified|=a.writing.departed;
        float zoom=1;Pose p;
        V c=a.advancePet(t,at,84,zoom,false,zone,p);
        if(a.space.stage==TextSpace::Leaving)began=true;
        if(event(1.8f))park=c;
        if(t>=1.8&&t<4.8){
            if(a.space.stage!=TextSpace::Parked||!EqualRect(&area,&a.space.reserved))
                printf("Editor @%d Hz t=%.3f stage=%d owner=%d focus=%d clicked=%d zone=[%ld,%ld,%ld,%ld] expected=[%ld,%ld,%ld,%ld] departed=%d\n",
                       hz,t,int(a.space.stage),a.writing.s.owner==window,a.writing.s.focus==field,a.writing.s.clicked,
                       zone.left,zone.top,zone.right,zone.bottom,area.left,area.top,area.right,area.bottom,a.writing.departed);
            VERIFY(a.space.stage==TextSpace::Parked&&EqualRect(&area,&a.space.reserved));
            VERIFY(!p.paw&&!p.ball&&!a.motion.buttons&&!a.motion.isDrag);
            VERIFY((c-park).len()<.001f);
            // Check actual alpha, including the shortcut prop and shadow.
            V corner=vec(point(c))-V{115,128};
            a.artist.paint(raw.data(),230,256,84*a.space.renderScale,c-corner,p,a.config.style());
            int l=std::max(0,rnd(area.left-corner.x)),r=std::min(230,rnd(area.right-corner.x));
            int u=std::max(0,rnd(area.top-corner.y)),b=std::min(256,rnd(area.bottom-corner.y));
            for(int y=u;y<b;++y)for(int x=l;x<r;++x)VERIFY(!(raw[y*230+x]>>24));
            ++verified;++clear;
        }
        if(t>=2&&t<4.8)++edited;
        if(i==7*hz)head=a.follow.pursuit.tip;
    }
    VERIFY(began&&notified&&clear>2*hz);
    VERIFY(a.space.stage==TextSpace::Following&&!a.editingButtons&&!a.motion.buttons&&(head-at).len()<.2f);
    ++returns;
    return 0;
}
// Place the work-area edge eight pixels below our real EDIT. Use two
// independent, synthetic popup rectangles. Never activate the user's IME.
static int exerciseUpper(HWND window){
    HWND field=GetDlgItem(window,100),next=GetDlgItem(window,101);
    SetActiveWindow(window);SetFocus(field);
    SetWindowTextW(field,L"ab");SendMessageW(field,EM_SETSEL,1,1);
    RECT bounds{};VERIFY(GetWindowRect(field,&bounds));
    auto info=LocalEditor::field();
    VERIFY(info.hasCaret()&&info.hasField());
    App a;a.test=true;
    a.config.avoidText=true;a.config.sound=a.config.shake=false;
    a.monitor.screen=a.monitor.work={0,0,1920,bounds.bottom+8};
    POINT caret{info.caret.left,info.caret.top};
    V initial=vec({caret.x+4,caret.y+4}),at=initial;
    a.motion.start(0,at,-.68f);
    V parked{};
    int selections=0;
    for(int i=0;i<=540;++i){
        double t=i/120.;
        if(i==16||i==204||i==348){
            if(i!=16){
                int h=i==204?54:108;
                RECT popup{caret.x-16,bounds.top-h,caret.x+304,bounds.top};
                at=vec({caret.x+184,bounds.top-h+6});
                VERIFY(PtInRect(&popup,point(at))&&a.busyEditing(at));
                VERIFY(!a.busyEditing(vec({bounds.right-15,bounds.top-42})));
                VERIFY(parked.y+84*.68f<popup.top||parked.x+84*.84f<popup.left||
                       parked.x-84*.84f>popup.right);
                ++selections;
            }
            a.mouseButton(t,1,true,at);
            if(i!=16)VERIFY(a.editingButtons==1&&!a.motion.buttons);
            a.mouseButton(t+.0001,1,false,at);
        }
        if(i==239||i==383){
            at=initial;
            SendMessageW(field,EM_REPLACESEL,FALSE,LPARAM(L"x"));
        }
        if(i==420)SetFocus(next);
        MSG msg;while(PeekMessageW(&msg,nullptr,0,0,PM_REMOVE)){TranslateMessage(&msg);DispatchMessage(&msg);}
        RECT zone=a.writing.check<LocalEditor>(t,point(at),a.writing.text,true,false,a.monitor,84,nullptr);
        float zoom=1;Pose pose;
        V center=a.advancePet(t,at,84,zoom,false,zone,pose);
        if(i==192)parked=center;
        if(i>=192&&i<420){
            VERIFY(a.space.stage==TextSpace::Parked&&(center-parked).len()<.001f);
            VERIFY(!a.motion.buttons&&!a.editingButtons&&!pose.paw);
        }
    }
    VERIFY(selections==2&&a.space.stage==TextSpace::Following);
    printf("Native bottom field: two upward candidate selections, no repeated move, focus released.\n");
    return 0;
}

// Exercise the real HWND, raw-device subscription and event wait. The
// power report goes only to this process on its noninteractive desktop.
#include "capture120.hpp"
static int checkStandby(){
    App a;a.isolated=a.test=true;
    VERIFY(a.init(false));
    VERIFY(checkCaptureWindows(a)==0);
    a.showPanel();
    VERIFY(a.previewActive()&&a.deadlines().scheduled);
    auto registered=[](){
        UINT n=0;
        if(GetRegisteredRawInputDevices(nullptr,&n,sizeof(RAWINPUTDEVICE))==UINT(-1))return -1;
        std::vector<RAWINPUTDEVICE> devices(n);
        if(n&&GetRegisteredRawInputDevices(devices.data(),&n,sizeof(RAWINPUTDEVICE))==UINT(-1))return -1;
        return int(std::count_if(devices.begin(),devices.end(),[](auto d){
            return d.usUsagePage==1&&d.usUsage==2;
        }));
    };
    VERIFY(registered()==0);
    a.syncMouse(true);VERIFY(a.raw&&registered()==1);
    a.togglePause();
    VERIFY(!a.raw&&registered()==0&&a.previewActive());
    struct Update {GUID setting;DWORD length,data;};
    Update event{GUID_SESSION_DISPLAY_STATUS,sizeof(DWORD),PowerMonitorOff};
    auto send=[&](){SendMessageW(a.ctrl,WM_POWERBROADCAST,PBT_POWERSETTINGCHANGE,LPARAM(&event));};
    send();VERIFY(!a.previewActive()&&!a.deadlines().scheduled);
    float start=a.panel.playhead();
    auto wake=[](HWND w,UINT,UINT_PTR id,DWORD){
        KillTimer(w,id);PostMessageW(w,WM_QUIT_INK,0,0);
    };
    VERIFY(SetTimer(a.ctrl,42,150,wake));
    a.run();
    VERIFY(a.panel.playhead()==start&&a.uiDue==0);
    event.data=PowerMonitorOn;send();
    VERIFY(a.paused&&a.previewActive()&&a.deadlines().scheduled);
    a.togglePause();VERIFY(!a.suspended());
    a.syncMouse(true);VERIFY(registered()==1);
    a.syncMouse(false);VERIFY(registered()==0);
    std::puts("PASS: private Windows desktop, raw mouse unbind and rebind, idle message wake, frozen preview, manual pause.");
    return 0;
}

int wmain(){
    SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
    HDESK previous=GetThreadDesktop(GetCurrentThreadId());
    wchar_t name[96]{};swprintf(name,std::size(name),L"InkPaw.EditTest.%lu",GetCurrentProcessId());
    HDESK desktop=CreateDesktopW(name,nullptr,nullptr,0,DESKTOP_CREATEWINDOW|DESKTOP_READOBJECTS|DESKTOP_WRITEOBJECTS,nullptr);
    if(!desktop||!SetThreadDesktop(desktop)){
        if(desktop)CloseDesktop(desktop);
        std::fprintf(stderr,"SKIP: a private Windows desktop is unavailable.\n");return 77;
    }
    HWND w=CreateWindowExW(WS_EX_TOOLWINDOW,L"STATIC",L"Local edit fixture",WS_POPUP|WS_VISIBLE,
                          250,140,1030,724,nullptr,nullptr,module(),nullptr);
    VERIFY(w);
    // Exercise both standard multiline and rich-text editing, including
    // their different offscreen caret conventions after scrolling.
    HMODULE rich=LoadLibraryExW(L"Msftedit.dll",nullptr,LOAD_LIBRARY_SEARCH_SYSTEM32);
    VERIFY(rich);
    int rc=0;
    for(const wchar_t* type:{L"EDIT",L"RICHEDIT50W"}){
        for(int id:{100,101}){
            HWND field=CreateWindowExW(WS_EX_CLIENTEDGE,type,L"",WS_CHILD|WS_VISIBLE|ES_MULTILINE|ES_AUTOVSCROLL,
                        150,id==100?355:65,692,114,w,HMENU(INT_PTR(id)),module(),nullptr);
            VERIFY(field);
        }
        if((rc=testCustomEditor(w)))break;
        if((rc=exerciseUpper(w)))break;
        int checked=0,edited=0,returns=0;
        for(int hz:{30,60,120,240,540})if((rc=exercise(w,hz,checked,edited,returns)))break;
        if(rc)break;
        printf("Native %ls: %d clear frames, %d during edits, %d focus changes and returns. No text or candidate overlap.\n",type,checked,edited,returns);
        for(int id:{100,101})DestroyWindow(GetDlgItem(w,id));
    }
    DestroyWindow(w);FreeLibrary(rich);
    if(!rc){
        ULONG_PTR token=0;gd::GdiplusStartupInput init;
        VERIFY(gd::GdiplusStartup(&token,&init,nullptr)==gd::Ok);
        rc=checkStandby();
        gd::GdiplusShutdown(token);
    }
    SetThreadDesktop(previous);CloseDesktop(desktop);
    return rc;
}

