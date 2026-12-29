#pragma once
#include "platform.hpp"
#include <uiautomationclient.h>

namespace ink {
inline bool usableField(RECT r){
    return r.right>r.left&&r.bottom>r.top&&
        r.left>-1000000&&r.right<1000000&&r.top>-1000000&&r.bottom<1000000;
}
struct FieldInfo {
    RECT field{},caret{};
    bool edit=false,document=false;
    bool hasCaret()const{return usableField(caret);}
    bool hasField()const{return usableField(field);}
};

// Native controls expose the insertion caret in their own logical client units.
// Map its position into physical screen coordinates, including mixed-DPI monitors.
inline FieldInfo nativeField(DWORD thread=0){
    GUITHREADINFO gui{sizeof(gui)};
    if(!GetGUIThreadInfo(thread,&gui)||!gui.hwndCaret||
        (gui.flags&(GUI_INMENUMODE|GUI_INMOVESIZE|GUI_POPUPMENUMODE)))return {};
    if(!IsWindowVisible(gui.hwndCaret)||gui.rcCaret.bottom<=gui.rcCaret.top)return {};
    POINT a{gui.rcCaret.left,gui.rcCaret.top},b{gui.rcCaret.right,gui.rcCaret.bottom};
    auto ctx=GetWindowDpiAwarenessContext(gui.hwndCaret);
    auto previous=ctx?SetThreadDpiAwarenessContext(ctx):nullptr;
    bool ok=ClientToScreen(gui.hwndCaret,&a)&&ClientToScreen(gui.hwndCaret,&b);
    if(previous)SetThreadDpiAwarenessContext(previous);
    if(!ok)return {};
    LogicalToPhysicalPointForPerMonitorDPI(gui.hwndCaret,&a);
    LogicalToPhysicalPointForPerMonitorDPI(gui.hwndCaret,&b);
    FieldInfo result{};
    result.caret={std::min(a.x,b.x),a.y,std::max(a.x+1,b.x),b.y};
    if(!result.hasCaret())return {};
    // A top-level document or a tiny hidden IME window isn't a field rectangle.
    RECT window{};
    if(GetWindowRect(gui.hwndCaret,&window)){
        bool inView=PtInRect(&window,a)!=FALSE;
        if(!inView){
            // A native EDIT parks the insertion caret around (-20000,-20000)
            // when the selected line scrolls out of view. Use the control
            // rectangle while it is focused. Never follow that dummy caret.
            wchar_t type[64]{};
            GetClassNameW(gui.hwndCaret,type,int(std::size(type)));
            if(gui.hwndFocus!=gui.hwndCaret||
               (_wcsicmp(type,L"EDIT")!=0&&_wcsnicmp(type,L"RichEdit",8)!=0))return {};
            result.caret={};
        }
        if(window.right-window.left>32&&window.bottom-window.top>=b.y-a.y&&
           GetAncestor(gui.hwndCaret,GA_ROOT)!=gui.hwndCaret)result.field=window;
    }
    if(!result.hasCaret()&&!result.hasField())return {};
    result.edit=true;return result;
}

struct ActiveEditor {
    static HWND owner(){return GetForegroundWindow();}
    static HWND focus(){
        GUITHREADINFO info{sizeof(info)};
        return GetGUIThreadInfo(0,&info)?info.hwndFocus:nullptr;
    }
    static FieldInfo field(){return nativeField();}
};

// Chromium and other custom controls may paint their own caret. Ask only for
// the focused element's type and rectangle. No names, text, values, range
// contents or keyboard messages are requested. All COM calls stay off the
// animation thread. A late answer is discarded if the focus or request changed.
struct FieldProbe {
    struct State {
        SRWLOCK lock=SRWLOCK_INIT;
        HANDLE wake=CreateEventW(nullptr,FALSE,FALSE,nullptr);
        bool stop=false;
        HWND target=nullptr;
        unsigned request=0,ready=0;
        FieldInfo result{};
        ~State(){if(wake)CloseHandle(wake);}
    };
    std::shared_ptr<State> state;
    HANDLE thread=nullptr;
    bool unavailable=false;
    FieldProbe()=default;
    FieldProbe(const FieldProbe&)=delete;
    FieldProbe& operator=(const FieldProbe&)=delete;
    static FieldInfo geometry(IUIAutomationElement* element){
        FieldInfo out{};
        CONTROLTYPEID type=0;
        if(SUCCEEDED(element->get_CachedControlType(&type))){
            out.edit=type==UIA_EditControlTypeId||type==UIA_ComboBoxControlTypeId;
            out.document=type==UIA_DocumentControlTypeId;
            if(out.edit||out.document){
                RECT box{};
                if(SUCCEEDED(element->get_CachedBoundingRectangle(&box))&&usableField(box))
                    out.field=box;
            }
        }
        return out;
    }
    static FieldInfo query(IUIAutomation* api,IUIAutomationCacheRequest* cache){
        IUIAutomationElement* element=nullptr;
        if(FAILED(api->GetFocusedElementBuildCache(cache,&element))||!element)return {};
        auto out=geometry(element);
        element->Release();
        return out;
    }
    static DWORD WINAPI run(void* payload){
        auto holder=static_cast<std::shared_ptr<State>*>(payload);
        auto shared=*holder;delete holder;
        if(FAILED(CoInitializeEx(nullptr,COINIT_MULTITHREADED)))return 0;
        IUIAutomation2* api=nullptr;
        IUIAutomationCacheRequest* cache=nullptr;
        if(SUCCEEDED(CoCreateInstance(__uuidof(CUIAutomation8),nullptr,CLSCTX_INPROC_SERVER,
                                      __uuidof(IUIAutomation2),(void**)&api))&&api){
            api->put_ConnectionTimeout(250);
            api->put_TransactionTimeout(280);
            if(SUCCEEDED(api->CreateCacheRequest(&cache))&&cache&&
               SUCCEEDED(cache->put_TreeScope(TreeScope_Element))&&
               SUCCEEDED(cache->put_AutomationElementMode(AutomationElementMode_None))&&
               SUCCEEDED(cache->AddProperty(UIA_ControlTypePropertyId))&&
               SUCCEEDED(cache->AddProperty(UIA_BoundingRectanglePropertyId))){
                while(WaitForSingleObject(shared->wake,INFINITE)==WAIT_OBJECT_0){
                    AcquireSRWLockShared(&shared->lock);
                    HWND target=shared->target;
                    bool stop=shared->stop;
                    unsigned ticket=shared->request;
                    ReleaseSRWLockShared(&shared->lock);
                    if(stop)break;
                    if(!target||GetForegroundWindow()!=target)continue;
                    auto result=query(api,cache);
                    if(GetForegroundWindow()!=target)continue;
                    AcquireSRWLockExclusive(&shared->lock);
                    if(shared->request==ticket){shared->result=result;shared->ready=ticket;}
                    ReleaseSRWLockExclusive(&shared->lock);
                }
            }
        }
        if(cache)cache->Release();
        if(api)api->Release();
        CoUninitialize();
        return 0;
    }
    unsigned ask(HWND owner){
        if(!owner||unavailable)return 0;
        if(!state){
            state=std::make_shared<State>();
            if(!state->wake){unavailable=true;return 0;}
            auto payload=new std::shared_ptr<State>(state);
            thread=CreateThread(nullptr,0,run,payload,0,nullptr);
            if(!thread){delete payload;unavailable=true;return 0;}
        }
        if(WaitForSingleObject(thread,0)!=WAIT_TIMEOUT){unavailable=true;return 0;}
        AcquireSRWLockExclusive(&state->lock);
        state->target=owner;
        auto ticket=++state->request;
        ReleaseSRWLockExclusive(&state->lock);
        SetEvent(state->wake);
        return ticket;
    }
    bool poll(unsigned ticket,FieldInfo& out)const{
        if(!ticket||!state)return false;
        AcquireSRWLockShared(&state->lock);
        bool ok=state->ready==ticket;
        if(ok)out=state->result;
        ReleaseSRWLockShared(&state->lock);
        return ok;
    }
    void close(){
        if(thread){
            AcquireSRWLockExclusive(&state->lock);state->stop=true;
            ReleaseSRWLockExclusive(&state->lock);
            SetEvent(state->wake);
            WaitForSingleObject(thread,160);
            CloseHandle(thread);thread=nullptr;
        }
        state.reset();
    }
    ~FieldProbe(){close();}
};
} // namespace ink
