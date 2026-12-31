// End-to-end Windows UI Automation check against the actual release EXE.
// Run on a new desktop only. Never show it or send global input. The child
// runs with --panel-test, with no tray, live pet, profile or global hotkey.
#define NOMINMAX
#include <windows.h>
#include <oleacc.h>
#include <uiautomationclient.h>
#include <cstdio>
#include <string>

#define VERIFY(expr) do{if(!(expr)){std::fprintf(stderr,"Panel client line %d failed: %s\n",__LINE__,#expr);return 1;}}while(false)

namespace {
template<class T> struct InterfacePtr {
    T* value=nullptr;
    InterfacePtr()=default;
    InterfacePtr(const InterfacePtr&)=delete;
    InterfacePtr& operator=(const InterfacePtr&)=delete;
    T* operator->()const{return value;}
    ~InterfacePtr(){if(value)value->Release();}
};

struct SettingsClient {
    HWND window;
    InterfacePtr<IUIAutomation2> ui;
    InterfacePtr<IUIAutomationElement> root;
    InterfacePtr<IUIAutomationCondition> all;
    InterfacePtr<IUIAutomationCacheRequest> cache;
    int actions=0,observed=0;

    bool init(){
        if(FAILED(CoCreateInstance(__uuidof(CUIAutomation8),nullptr,CLSCTX_INPROC_SERVER,
                                   __uuidof(IUIAutomation2),reinterpret_cast<void**>(&ui.value))))return false;
        ui->put_ConnectionTimeout(2500);
        ui->put_TransactionTimeout(2500);
        return SUCCEEDED(ui->ElementFromHandle(window,&root.value))&&root.value&&
               SUCCEEDED(ui->CreateTrueCondition(&all.value))&&all.value&&
               SUCCEEDED(ui->CreateCacheRequest(&cache.value))&&cache.value&&
               SUCCEEDED(cache->AddProperty(UIA_NamePropertyId))&&
               SUCCEEDED(cache->AddProperty(UIA_LegacyIAccessibleStatePropertyId));
    }
    static bool matches(IUIAutomationElement* item,const wchar_t* label,LONG mask){
        BSTR text=nullptr;
        if(FAILED(item->get_CachedName(&text))||!text)return false;
        bool named=std::wcsstr(text,label)!=nullptr;
        SysFreeString(text);
        if(!named||!mask)return named;
        VARIANT state{};
        HRESULT hr=item->GetCachedPropertyValue(UIA_LegacyIAccessibleStatePropertyId,&state);
        bool ok=SUCCEEDED(hr)&&(state.vt==VT_I4||state.vt==VT_UI4)&&(state.lVal&mask)==mask;
        VariantClear(&state);
        return ok;
    }
    bool waitFor(const wchar_t* label,LONG mask=0,bool invoke=false){
        // The window posts actions and rebuilds its children on paint. Never
        // keep a child index across a page switch or repeat an invocation.
        const auto end=GetTickCount64()+5000;
        do{
            InterfacePtr<IUIAutomationElementArray> list;
            if(SUCCEEDED(root->FindAllBuildCache(TreeScope_Children,all.value,cache.value,&list.value))&&list.value){
                int count=0;list->get_Length(&count);
                for(int i=0;i<count;++i){
                    InterfacePtr<IUIAutomationElement> item;
                    if(FAILED(list->GetElement(i,&item.value))||!item.value||!matches(item.value,label,mask))continue;
                    if(invoke){
                        InterfacePtr<IUIAutomationInvokePattern> action;
                        HRESULT hr=item->GetCurrentPatternAs(UIA_InvokePatternId,__uuidof(IUIAutomationInvokePattern),
                                                            reinterpret_cast<void**>(&action.value));
                        if(FAILED(hr)||!action.value||FAILED(action->Invoke()))return false;
                        ++actions;
                    }else ++observed;
                    return true;
                }
            }
            ::Sleep(20);
        }while(GetTickCount64()<end);
        return false;
    }
    bool invoke(const wchar_t* label){return waitFor(label,0,true);}
    bool key(UINT k,LPARAM flags=1)const{
        DWORD_PTR result=0;
        return SendMessageTimeoutW(window,WM_KEYDOWN,k,flags,SMTO_ABORTIFHUNG,2000,&result)!=0;
    }
};

int check(HWND window){
    SettingsClient c{window};VERIFY(c.init());
    VERIFY(c.waitFor(L"黑猫",STATE_SYSTEM_CHECKED));
    VERIFY(c.invoke(L"试穿邮差装扮"));
    VERIFY(c.waitFor(L"试穿下一只，当前黑猫"));
    VERIFY(c.invoke(L"粘贴投递"));
    VERIFY(c.waitFor(L"粘贴投递",STATE_SYSTEM_PRESSED));
    for(auto name:{L"橘猫",L"小棕狗",L"巴哥",L"腊肠犬",L"金毛",L"仓鼠",L"灰兔",L"黑猫"}){
        VERIFY(c.key(VK_RIGHT));VERIFY(c.key(VK_RIGHT,0x40000001));
        VERIFY(c.waitFor((std::wstring(L"试穿下一只，当前")+name).c_str()));
        VERIFY(c.waitFor(L"粘贴投递",STATE_SYSTEM_PRESSED));
    }
    VERIFY(c.key(VK_LEFT));VERIFY(c.waitFor(L"试穿下一只，当前灰兔"));
    VERIFY(c.key(VK_ESCAPE));VERIFY(c.waitFor(L"黑猫",STATE_SYSTEM_CHECKED));
    VERIFY(c.invoke(L"试穿邮差装扮"));VERIFY(c.invoke(L"试穿上一只"));
    VERIFY(c.waitFor(L"试穿下一只，当前灰兔"));
    VERIFY(c.invoke(L"复制盖章"));VERIFY(c.waitFor(L"复制盖章",STATE_SYSTEM_PRESSED));
    VERIFY(c.invoke(L"应用到桌面"));VERIFY(c.waitFor(L"黑猫",STATE_SYSTEM_CHECKED));
    VERIFY(c.invoke(L"邮差装扮 · 已穿戴"));VERIFY(c.waitFor(L"试穿下一只，当前黑猫"));
    VERIFY(c.invoke(L"取下装扮"));VERIFY(c.waitFor(L"试穿邮差装扮"));
    VERIFY(c.waitFor(L"黑猫",STATE_SYSTEM_CHECKED));
    std::printf("PASS: %d cross-process UI Automation actions, %d label/state checks. "
                "Eight pets, key repeat, wrap, copy, paste, cancel, apply and remove.\n",c.actions,c.observed);
    return 0;
}
int launch(const wchar_t* exe,wchar_t* desk,HANDLE job){
    std::wstring cmd=L"\""+std::wstring(exe)+L"\" --panel-test";
    PROCESS_INFORMATION pi{};STARTUPINFOW s{};s.cb=sizeof(s);s.lpDesktop=desk;
    VERIFY(CreateProcessW(exe,cmd.data(),nullptr,nullptr,FALSE,CREATE_SUSPENDED|CREATE_NO_WINDOW,nullptr,nullptr,&s,&pi));
    if(!AssignProcessToJobObject(job,pi.hProcess)||ResumeThread(pi.hThread)==DWORD(-1)){
        TerminateProcess(pi.hProcess,4);
        CloseHandle(pi.hThread);CloseHandle(pi.hProcess);return 4;
    }
    CloseHandle(pi.hThread);WaitForInputIdle(pi.hProcess,5000);
    HWND panel=nullptr;
    for(int i=0;i<250;++i){
        panel=FindWindowW(L"InkPaw.Panel.D265A70B",nullptr);
        if(panel&&IsWindowVisible(panel))break;
        if(WaitForSingleObject(pi.hProcess,20)==WAIT_OBJECT_0)break;
    }
    DWORD pid=0,code=0;
    int rc=1;
    if(panel&&GetWindowThreadProcessId(panel,&pid)&&pid==pi.dwProcessId){
        rc=check(panel);
        PostMessageW(panel,WM_CLOSE,0,0);
        if(WaitForSingleObject(pi.hProcess,5000)!=WAIT_OBJECT_0||!GetExitCodeProcess(pi.hProcess,&code)||code)rc=1;
    }
    CloseHandle(pi.hProcess);
    return rc;
}
} // namespace

int wmain(int argc,wchar_t** argv){
    if(argc!=2)return 2;
    HDESK previous=GetThreadDesktop(GetCurrentThreadId());
    wchar_t name[96];swprintf(name,96,L"InkPaw.PanelTest.%lu",GetCurrentProcessId());
    HDESK desk=CreateDesktopW(name,nullptr,nullptr,0,GENERIC_ALL,nullptr);
    if(!desk||!SetThreadDesktop(desk)){
        if(desk)CloseDesktop(desk);
        std::fprintf(stderr,"Private desktop unavailable. No app launched.\n");return 77;
    }
    HANDLE job=CreateJobObjectW(nullptr,nullptr);
    JOBOBJECT_EXTENDED_LIMIT_INFORMATION limits{};
    limits.BasicLimitInformation.LimitFlags=JOB_OBJECT_LIMIT_KILL_ON_JOB_CLOSE;
    int rc=1;
    if(job&&SetInformationJobObject(job,JobObjectExtendedLimitInformation,&limits,sizeof(limits))&&
       SUCCEEDED(CoInitializeEx(nullptr,COINIT_MULTITHREADED))){
        rc=launch(argv[1],name,job);
        CoUninitialize();
    }
    if(job)CloseHandle(job);
    SetThreadDesktop(previous);CloseDesktop(desk);
    return rc;
}
