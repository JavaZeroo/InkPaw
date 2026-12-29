#pragma once

// Windowless controls expose the same ordered targets to MSAA as to Tab
// and the mouse. The window's STA owns the model. A screen reader can
// retain the COM object after the panel closes, so detach it on shutdown.
namespace ink {
struct PanelAccess final : IAccessible {
    using Hit=Panel::Hit;
    explicit PanelAccess(Panel* owner):panel(owner){}
    Panel* panel;
    std::atomic<ULONG> references{1};
    template<class T> static T entry(const wchar_t* library,const char* name){
        static HMODULE dll=LoadLibraryExW(library,nullptr,LOAD_LIBRARY_SEARCH_SYSTEM32);
        FARPROC address=dll?GetProcAddress(dll,name):nullptr;
        T result{};static_assert(sizeof(result)==sizeof(address));
        std::memcpy(&result,&address,sizeof(address));return result;
    }
    static HRESULT string(BSTR* out,const wchar_t* text=nullptr){
        if(!out)return E_POINTER;
        *out=nullptr;
        if(!text)return S_FALSE;
        static auto allocate=entry<decltype(&SysAllocString)>(L"oleaut32.dll","SysAllocString");
        if(!allocate)return E_NOTIMPL;
        *out=allocate(text);
        return *out?S_OK:E_OUTOFMEMORY;
    }
    static HRESULT number(VARIANT* out,LONG n){
        if(!out)return E_POINTER;
        *out={};out->vt=VT_I4;out->lVal=n;return S_OK;
    }
    bool valid(VARIANT id)const{
        return panel&&id.vt==VT_I4&&id.lVal>=0&&size_t(id.lVal)<=panel->hits.size();
    }
    const Hit* hit(VARIANT id)const{
        return valid(id)&&id.lVal?&panel->hits[id.lVal-1]:nullptr;
    }
    static bool actionable(const Hit* h){
        return h&&h->id!=Panel::Field&&h->role!=ROLE_SYSTEM_SLIDER;
    }
    HRESULT STDMETHODCALLTYPE QueryInterface(REFIID iid,void** out)override{
        if(!out)return E_POINTER;
        *out=nullptr;
        if(iid!=__uuidof(IUnknown)&&iid!=__uuidof(IDispatch)&&iid!=__uuidof(IAccessible))return E_NOINTERFACE;
        *out=static_cast<IAccessible*>(this);AddRef();return S_OK;
    }
    ULONG STDMETHODCALLTYPE AddRef()override{return ++references;}
    ULONG STDMETHODCALLTYPE Release()override{
        ULONG n=--references;
        if(!n)delete this;
        return n;
    }
    HRESULT STDMETHODCALLTYPE GetTypeInfoCount(UINT* n)override{if(!n)return E_POINTER;*n=0;return S_OK;}
    HRESULT STDMETHODCALLTYPE GetTypeInfo(UINT,LCID,ITypeInfo**)override{return E_NOTIMPL;}
    HRESULT STDMETHODCALLTYPE GetIDsOfNames(REFIID,LPOLESTR*,UINT,LCID,DISPID*)override{return E_NOTIMPL;}
    HRESULT STDMETHODCALLTYPE Invoke(DISPID,REFIID,LCID,WORD,DISPPARAMS*,VARIANT*,EXCEPINFO*,UINT*)override{return E_NOTIMPL;}
    HRESULT STDMETHODCALLTYPE get_accParent(IDispatch** out)override{
        if(!out)return E_POINTER;
        *out=nullptr;
        static auto parent=entry<LPFNACCESSIBLEOBJECTFROMWINDOW>(L"oleacc.dll","AccessibleObjectFromWindow");
        if(!parent||!panel||!panel->window)return S_FALSE;
        return parent(panel->window,OBJID_WINDOW,__uuidof(IDispatch),reinterpret_cast<void**>(out));
    }
    HRESULT STDMETHODCALLTYPE get_accChildCount(LONG* n)override{
        if(!n)return E_POINTER;
        *n=panel?LONG(panel->hits.size()):0;
        return panel?S_OK:CO_E_OBJNOTCONNECTED;
    }
    HRESULT STDMETHODCALLTYPE get_accChild(VARIANT id,IDispatch** out)override{
        if(!out)return E_POINTER;
        *out=nullptr;return hit(id)?S_FALSE:E_INVALIDARG;
    }
    HRESULT STDMETHODCALLTYPE get_accName(VARIANT id,BSTR* out)override{
        if(!valid(id))return E_INVALIDARG;
        return string(out,id.lVal?hit(id)->name.c_str():APP_NAME);
    }
    HRESULT STDMETHODCALLTYPE get_accRole(VARIANT id,VARIANT* out)override{
        if(!valid(id))return E_INVALIDARG;
        return number(out,id.lVal?hit(id)->role:ROLE_SYSTEM_CLIENT);
    }
    HRESULT STDMETHODCALLTYPE get_accState(VARIANT id,VARIANT* out)override{
        if(!valid(id))return E_INVALIDARG;
        auto h=hit(id);
        LONG state=STATE_SYSTEM_FOCUSABLE|(h?h->state:0);
        if(!panel->isOpen())state|=STATE_SYSTEM_INVISIBLE;
        else if(GetFocus()==panel->window&&panel->focus==(h?h->id:Panel::No))state|=STATE_SYSTEM_FOCUSED;
        return number(out,state);
    }
    HRESULT STDMETHODCALLTYPE get_accFocus(VARIANT* out)override{
        if(!out)return E_POINTER;
        *out={};
        if(!panel||!panel->isOpen()||GetFocus()!=panel->window)return S_FALSE;
        auto h=panel->findHit(panel->focus);
        return number(out,h?LONG(h-panel->hits.data()+1):CHILDID_SELF);
    }
    HRESULT STDMETHODCALLTYPE get_accSelection(VARIANT* out)override{
        if(!out)return E_POINTER;
        *out={};
        if(panel)for(size_t i=0;i<panel->hits.size();++i)
            if(panel->hits[i].state&STATE_SYSTEM_SELECTED)return number(out,LONG(i+1));
        return S_FALSE;
    }
    HRESULT STDMETHODCALLTYPE accLocation(LONG* x,LONG* y,LONG* w,LONG* h,VARIANT id)override{
        if(!x||!y||!w||!h)return E_POINTER;
        if(!valid(id))return E_INVALIDARG;
        POINT origin{};
        if(!panel->window||!ClientToScreen(panel->window,&origin))return S_FALSE;
        Box r=id.lVal?hit(id)->box:Box{0,0,Panel::W,Panel::H};
        *x=origin.x+rnd(r.x*panel->dpi);*y=origin.y+rnd(r.y*panel->dpi);
        *w=rnd(r.w*panel->dpi);*h=rnd(r.h*panel->dpi);
        return S_OK;
    }
    HRESULT STDMETHODCALLTYPE accHitTest(LONG x,LONG y,VARIANT* out)override{
        if(!out)return E_POINTER;
        *out={};POINT pt{x,y};
        if(!panel||!panel->window||!ScreenToClient(panel->window,&pt))return S_FALSE;
        V p=vec(pt)/panel->dpi;
        if(!Box{0,0,Panel::W,Panel::H}.hasPoint(p))return S_FALSE;
        auto h=panel->findHit(panel->at(p));
        return number(out,h?LONG(h-panel->hits.data()+1):CHILDID_SELF);
    }
    HRESULT STDMETHODCALLTYPE accNavigate(LONG direction,VARIANT id,VARIANT* out)override{
        if(!out)return E_POINTER;
        *out={};if(!valid(id))return E_INVALIDARG;
        LONG n=LONG(panel->hits.size()),index=id.lVal;
        if(!index&&direction==NAVDIR_FIRSTCHILD)index=1;
        else if(!index&&direction==NAVDIR_LASTCHILD)index=n;
        else if(index&&direction==NAVDIR_NEXT)++index;
        else if(index&&direction==NAVDIR_PREVIOUS)--index;
        else return S_FALSE;
        return index>0&&index<=n?number(out,index):S_FALSE;
    }
    HRESULT STDMETHODCALLTYPE accSelect(LONG flags,VARIANT id)override{
        auto h=hit(id);
        if(!h||!(flags&SELFLAG_TAKEFOCUS)||!panel->isOpen())return E_INVALIDARG;
        panel->focus=h->id;panel->redraw();SetFocus(panel->window);return S_OK;
    }
    HRESULT STDMETHODCALLTYPE get_accDefaultAction(VARIANT id,BSTR* out)override{
        return string(out,actionable(hit(id))?L"执行":nullptr);
    }
    HRESULT STDMETHODCALLTYPE accDoDefaultAction(VARIANT id)override{
        auto h=hit(id);
        if(!actionable(h)||!panel->isOpen())return S_FALSE;
        return PostMessageW(panel->window,Panel::Invoke,h->id,0)?S_OK:E_FAIL;
    }
    HRESULT STDMETHODCALLTYPE get_accValue(VARIANT id,BSTR* out)override{
        auto h=hit(id);
        if(h&&h->id==Panel::Timeline)
            return string(out,(std::to_wstring(rnd(100*panel->playhead()/panel->duration()))+L"%").c_str());
        if(h&&h->id==Panel::Size)return string(out,h->name.c_str());
        return string(out);
    }
    HRESULT STDMETHODCALLTYPE get_accKeyboardShortcut(VARIANT id,BSTR* out)override{
        return string(out,hit(id)&&hit(id)->id==Panel::Guide?L"F1":nullptr);
    }
    HRESULT STDMETHODCALLTYPE get_accDescription(VARIANT,BSTR* out)override{return string(out);}
    HRESULT STDMETHODCALLTYPE get_accHelp(VARIANT,BSTR* out)override{return string(out);}
    HRESULT STDMETHODCALLTYPE get_accHelpTopic(BSTR* out,VARIANT,LONG* topic)override{
        if(!topic)return E_POINTER;
        *topic=0;return string(out);
    }
    HRESULT STDMETHODCALLTYPE put_accName(VARIANT,BSTR)override{return E_NOTIMPL;}
    HRESULT STDMETHODCALLTYPE put_accValue(VARIANT,BSTR)override{return E_NOTIMPL;}
};
inline LRESULT Panel::accessible(WPARAM token){
    static auto send=PanelAccess::entry<LPFNLRESULTFROMOBJECT>(L"oleacc.dll","LresultFromObject");
    if(!send||!window)return 0;
    if(!reader)reader=new PanelAccess(this);
    return send(__uuidof(IAccessible),token,reader);
}
inline Panel::~Panel(){
    if(reader){reader->panel=nullptr;reader->Release();}
}
} // namespace ink
