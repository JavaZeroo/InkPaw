#pragma once
// Each rule is per executable name. No window captions, paths, timestamps or
// history are stored. The policy is also used by synthetic foreground traces.
namespace ink {
enum class WorkMode { Daily, Precision, Present };
constexpr const wchar_t* workNames[]={L"日常",L"精细操作",L"演示"};
// The only program name surfaced in the UI is an explicitly matched
// executable. Never show foreground names for generic full-screen rules.
struct RuleHint {
    std::wstring summary,detail,action;
    bool visible()const{return !action.empty();}
    static std::wstring shorten(std::wstring name,size_t limit){
        if(!limit)return {};
        if(name.size()<=limit)return name;
        size_t keep=limit-1;
        if(keep&&IS_HIGH_SURROGATE(name[keep-1]))--keep;
        name.resize(keep);return name+L"…";
    }
    static std::wstring menuText(const std::wstring& text){
        std::wstring escaped;
        for(wchar_t c:text){if(c==L'&')escaped+=c;escaped+=c;}
        return escaped;
    }
};
struct RuleBook {
    struct Item { std::wstring name; WorkMode mode; };
    static constexpr size_t capacity=32;
    std::vector<Item> items;
    bool fullScreen=false;
    bool enabled()const{return fullScreen||!items.empty();}
    static bool valid(const std::wstring& name){
        return name.size()>4&&name.size()<=255&&name.find_first_of(L"\\/:*?\"<>|")==std::wstring::npos&&
            std::none_of(name.begin(),name.end(),[](wchar_t ch){return ch<32;})&&
            !_wcsicmp(name.c_str()+name.size()-4,L".exe");
    }
    static bool same(const std::wstring& a,const std::wstring& b){
        return CompareStringOrdinal(a.c_str(),-1,b.c_str(),-1,TRUE)==CSTR_EQUAL;
    }
    int find(const std::wstring& name)const{
        for(size_t i=0;i<items.size();++i)if(same(items[i].name,name))return int(i);
        return -1;
    }
    bool set(const std::wstring& name,int mode){
        if(!valid(name)||mode<0||mode>2)return false;
        int i=find(name);
        if(i>=0)items[i].mode=WorkMode(mode);
        else if(items.size()<capacity)items.push_back({name,WorkMode(mode)});
        else return false;
        return true;
    }
    // The existing settings file is ASCII. Encode UTF-16 units as hex so
    // Unicode labels round trip even on a different Windows code page.
    std::string serialize()const{
        static constexpr char digits[]="0123456789abcdef";
        std::string data;
        int i=0;
        for(auto& item:items){
            data+="AppRule"+std::to_string(i++)+"="+char('0'+int(item.mode));
            for(wchar_t ch:item.name)for(int bit:{12,8,4,0})data+=digits[(ch>>bit)&15];
            data+="\r\n";
        }
        return data;
    }
    void load(const wchar_t* path){
        items.clear();
        for(size_t i=0;i<capacity;++i){
            std::wstring key=L"AppRule"+std::to_wstring(i);
            wchar_t data[1025]{};
            auto n=GetPrivateProfileStringW(L"InkPaw",key.c_str(),L"",data,std::size(data),path);
            if(!n||n%4!=1||n>1021)continue;
            std::wstring name;
            for(unsigned k=1;k<n;k+=4){
                int ch=0;
                for(unsigned j=0;j<4;++j){
                    auto q=data[k+j];
                    int digit=q>=L'0'&&q<=L'9'?q-L'0':q>=L'a'&&q<=L'f'?q-L'a'+10:-1;
                    if(digit<0){ch=-1;break;}
                    ch=16*ch+digit;
                }
                if(ch<0){name.clear();break;}
                name+=wchar_t(ch);
            }
            set(name,data[0]-L'0');
        }
    }
};
struct Foreground {
    std::wstring name;
    bool full=false;
    DWORD pid=0; // Transient identity when only the fullscreen option is enabled.
    bool sameApp(const Foreground& other)const{
        if(!name.empty()&&!other.name.empty())return RuleBook::same(name,other.name);
        return pid==other.pid&&(pid!=0||(name.empty()&&other.name.empty()));
    }
    bool operator==(const Foreground& b)const{return full==b.full&&pid==b.pid&&RuleBook::same(name,b.name);}
};
struct WorkPolicy {
    enum Reason{Default,Full,Application,Override};
    struct Match {
        int mode=-1;
        Reason reason=Default;
        bool operator==(const Match& b)const{return mode==b.mode&&reason==b.reason;}
    };
    Match active,pending;
    Reason reason=Default;
    int mode=-1,temporary=-1;
    Foreground current,candidate;
    double since=0;
    bool waiting=false;
    static Match match(const Foreground& fg,const RuleBook& rules){
        int i=rules.find(fg.name);
        if(i>=0)return {int(rules.items[i].mode),Application};
        if(fg.full&&rules.fullScreen)return {2,Full};
        return {};
    }
    bool evaluate(const RuleBook& rules){
        auto before=reason;int old=mode;
        active=match(current,rules);
        if(temporary>=0){mode=temporary;reason=Override;}
        else {mode=active.mode;reason=active.reason;}
        return old!=mode||before!=reason;
    }
    void rulesChanged(const RuleBook& rules){
        if(!rules.enabled()){*this={};return;}
        waiting=false;
        // Keep the user's override when editing a different application's rule.
        if(!(active==match(current,rules)))temporary=-1;
        evaluate(rules);
    }
    bool observe(double t,const Foreground& next,const RuleBook& rules){
        if(next==current){waiting=false;return false;}
        // Filter by app and effective rule, not by incidental size changes
        // during fullscreen transitions. Keep the latest geometry for edits.
        auto proposed=match(next,rules);
        if(current.sameApp(next)&&active==proposed){
            current=next;waiting=false;return false;
        }
        if(!waiting||!candidate.sameApp(next)||!(pending==proposed)){
            candidate=next;pending=proposed;since=t;waiting=true;return false;
        }
        if(t-since<.25)return false;
        // Two named rules can have the same mode. Refresh the displayed
        // source after the focus filter accepts the second application.
        bool newLabel=proposed.reason==Application&&!current.sameApp(next);
        current=next;waiting=false;temporary=-1;
        return evaluate(rules)||newLabel;
    }
    // Offer a visible change even if the matched rule is identical to
    // the saved default. A hidden pet always returns to that default.
    int temporaryMode(bool precision)const{
        return active.mode==int(precision)?int(!precision):int(precision);
    }
    RuleHint hint(bool precision)const{
        if(active.mode<0)return {};
        const bool manual=reason==Override;
        const bool named=active.reason==Application;
        const std::wstring label=named?current.name:L"全屏";
        std::wstring shortName=label;
        if(named&&shortName.size()>4)shortName.resize(shortName.size()-4);
        RuleHint result;
        result.summary=std::wstring(manual?L"临时 · ":L"规则 · ")+RuleHint::shorten(shortName,9);
        result.detail=std::wstring(manual?L"临时选择 · ":L"自动 · ")+RuleHint::shorten(label,26)+
                      L" · 默认"+workNames[int(precision)];
        const wchar_t* target=active.mode==2?L"收起宠物":workNames[active.mode];
        result.action=manual?std::wstring(L"恢复")+target:std::wstring(L"临时用")+workNames[temporaryMode(precision)];
        return result;
    }
};
inline std::wstring processName(DWORD pid){
    if(!pid||pid==GetCurrentProcessId())return {};
    HANDLE handle=OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION,FALSE,pid);
    if(!handle)return {};
    wchar_t path[4096];DWORD size=std::size(path);
    bool ok=QueryFullProcessImageNameW(handle,0,path,&size);
    CloseHandle(handle);
    if(!ok)return {};
    const wchar_t* slash=std::wcsrchr(path,L'\\');
    return slash?slash+1:path;
}
struct ForegroundWatch {
    HWND last=nullptr;
    DWORD pid=0;
    std::wstring name;
    double next=0;
    bool read(double t,Foreground& value,bool needName){
        next=t+.0625;
        HWND w=GetForegroundWindow();DWORD id=0;
        if(!w||!GetWindowThreadProcessId(w,&id)||id==GetCurrentProcessId())return false;
        wchar_t cls[64]{};
        GetClassNameW(w,cls,int(std::size(cls)));
        if(!wcscmp(cls,L"Shell_TrayWnd")||!wcscmp(cls,L"Shell_SecondaryTrayWnd")||
           !wcscmp(cls,L"NotifyIconOverflowWindow")||!wcscmp(cls,L"#32768"))return false;
        if(w==GetShellWindow()||!wcscmp(cls,L"Progman")||!wcscmp(cls,L"WorkerW")||IsIconic(w)){
            value={};return true;
        }
        if(w!=last||id!=pid){last=w;pid=id;name=needName?processName(id):L"";}
        value.name=name;value.pid=pid;
        MONITORINFO info{sizeof(info)};RECT r{};
        value.full=GetWindowRect(w,&r)&&GetMonitorInfoW(MonitorFromWindow(w,MONITOR_DEFAULTTONEAREST),&info)&&
            r.left<=info.rcMonitor.left&&r.top<=info.rcMonitor.top&&
            r.right>=info.rcMonitor.right&&r.bottom>=info.rcMonitor.bottom&&
            !(GetWindowLongPtrW(w,GWL_STYLE)&WS_CAPTION);
        return true;
    }
};
} // namespace ink
