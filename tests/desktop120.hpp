#pragma once
// The real dialog and all status updates run unchanged. Only the final
// request to the system pointer is replaced with a scripted response.
struct RestoreTestApp:App {
    SimulatedPointer device;
    RestoreTestApp(){isolated=test=true;}
    ~RestoreTestApp(){guard.restorePending=false;}
    void doPanel(int id){
        if(id==Panel::RestoreArrow)restoreArrow(device);
        else App::doPanel(id);
    }
};

static int testRestoreNotice120(){
    int n=0;
    for(bool readonly:{false,true})for(int failures:{-1,0,1,2,4})for(bool native:{false,true}){
        RestoreTestApp a;
        a.config.mode=2;
        a.panel.saveReadOnly=readonly;
        a.guard.failed=a.guard.restorePending=a.device.systemHidden=failures>=0;
        a.device.failures=failures;
        a.syncPointerStatus();
        HWND w=CreateDialogParamW(module(),MAKEINTRESOURCEW(IDD_DAILY),nullptr,
                                  &Daily::dialog<RestoreTestApp>,LPARAM(&a));
        CHECK(w&&!IsWindowVisible(w));
        auto label=[&](int id){
            wchar_t value[256]{};GetDlgItemTextW(w,id,value,256);
            return std::wstring(value);
        };
        auto restore=[&](){
            if(native)SendMessageW(w,WM_COMMAND,IDC_RESTORE,0);
            else a.doPanel(Panel::RestoreArrow); // common F1 and tray command
        };
        CHECK(a.panel.restore.pending()==(failures>=0));
        restore();
        CHECK(!a.config.mode&&!a.writePending);
        if(failures>=3){
            CHECK(a.panel.restore.pending()&&a.guard.restorePending&&a.device.systemHidden);
            CHECK(label(IDC_POINTER_NOTE).find(L"尚未确认")!=std::wstring::npos);
            CHECK(label(IDC_RESTORE).find(L"重试")!=std::wstring::npos);
            CHECK(label(IDC_POINTER_NOTE).find(L"已恢复系统指针")==std::wstring::npos);
            a.daily.message(L"另一个状态");
            CHECK(label(IDC_POINTER_NOTE)==a.panel.restore.text());
            // A later retry can complete while the same window stays open.
            if(native)restore();
            else{
                a.guard.failed=!a.guard.recover(a.device);
                a.syncPointerStatus();
            }
        }
        CHECK(a.panel.restore.state==PointerFeedback::Restored&&!a.device.systemHidden&&!a.guard.restorePending);
        CHECK(label(IDC_POINTER_NOTE)==L"已恢复系统指针。");
        CHECK(label(IDC_RESTORE).find(L"重试")==std::wstring::npos);
        if(readonly&&native)CHECK(label(IDC_STATUS).find(L"只读")!=std::wstring::npos);
        a.doPanel(Panel::Mode1+1);
        CHECK(label(IDC_POINTER_NOTE).empty()&&a.panel.restore.state==PointerFeedback::None);
        DestroyWindow(w);++n;
    }
    std::printf("PASS: %d real dialog status cases with simulated pointer, read-only, failure, retry and late acknowledgement.\n",n);
    return 0;
}

static int testLoginRepair120(){
    // Only links under this run's new build directory. Never call change()
    // with a real login path or resolve a shortcut through the shell.
    HRESULT result=CoInitializeEx(nullptr,COINIT_APARTMENTTHREADED);
    CHECK(SUCCEEDED(result));
    wchar_t root[4096]{};
    auto len=GetFullPathNameW(L"build",DWORD(std::size(root)),root,nullptr);
    CHECK(len&&len<std::size(root));
    std::wstring folder=std::wstring(root)+L"\\路径 "+std::to_wstring(GetCurrentProcessId())+
        L" "+std::to_wstring(GetTickCount64());
    CHECK(CreateDirectoryW(folder.c_str(),nullptr));
    LoginShortcut login;
    login.link=folder+L"\\InkPaw.lnk";
    auto current=login.exe,old=folder+L"\\InkPaw.exe";
    CHECK(CopyFileW(current.c_str(),old.c_str(),TRUE));
    login.exe=old;
    CHECK(login.read()==LoginShortcut::Missing&&login.change(true));
    login.exe=current;
    auto entry=login.inspect();
    CHECK(entry.state==LoginShortcut::Moved&&RuleBook::same(entry.target,old));
    CHECK(!login.change(false)&&!login.change(true));
    auto yes=[](auto&,auto&){return true;};
    auto no=[](auto&,auto&){return false;};
    CHECK(!login.review(entry,true,no)&&!login.review(entry,false,no)&&entry.same(login.inspect()));
    CHECK(login.review(entry,true,yes)&&login.read()==LoginShortcut::Enabled);
    CHECK(!login.review(entry,false,yes)&&login.read()==LoginShortcut::Enabled);
    CHECK(login.change(false)&&login.read()==LoginShortcut::Missing);
    // The file has actually moved. Its old destination is no longer present.
    login.exe=old;CHECK(login.change(true));
    CHECK(DeleteFileW(old.c_str()));login.exe=current;entry=login.inspect();
    CHECK(entry.state==LoginShortcut::Moved);
    // A different file at the same path is not an InkPaw executable.
    FILE* foreign=_wfopen(old.c_str(),L"wb");CHECK(foreign);
    std::fputs("unrelated test file",foreign);std::fclose(foreign);
    CHECK(login.read()==LoginShortcut::Conflict&&!login.review(entry,true,yes)&&!login.change(false));
    CHECK(DeleteFileW(old.c_str()));
    CHECK(login.review(login.inspect(),false,yes)&&login.read()==LoginShortcut::Missing);
    // Simulate somebody else replacing the shortcut while confirmation is open.
    login.exe=old;CHECK(login.change(true));login.exe=current;
    auto replaced=[&](auto&,auto&){
        login.exe=old;bool removed=login.change(false);
        login.exe=current;return removed&&login.change(true);
    };
    CHECK(!login.review(login.inspect(),false,replaced));
    CHECK(login.read()==LoginShortcut::Enabled&&login.change(false));
    CHECK(RemoveDirectoryW(folder.c_str()));
    CoUninitialize();
    std::puts("PASS: private login shortcut move, repair, cancellation, removal, foreign target and concurrent replacement.");
    return 0;
}

static int testCapturePolicy120(){
    struct CaptureDevice {
        bool valid=true,exclude=true,allow=true;
        int setCalls=0;
        bool supported()const{return valid;}
        bool set(HWND,bool active){++setCalls;return active?exclude:allow;}
    } api;
    PetCapture c;
    api.valid=false;
    CHECK(!c.apply(nullptr,true,api)&&api.setCalls==0&&c.state==PetCapture::Unavailable);
    api.valid=true;api.exclude=false;
    CHECK(!c.apply(nullptr,true,api)&&api.setCalls==2&&c.state==PetCapture::Failed);
    api.allow=false;
    CHECK(!c.apply(nullptr,true,api)&&c.state==PetCapture::Unknown);
    api.exclude=true;
    CHECK(c.apply(nullptr,true,api)&&c.state==PetCapture::Excluded);
    CHECK(std::wcsstr(c.note(3),L"落点")&&!std::wcsstr(c.note(2),L"落点"));
    CHECK(!c.apply(nullptr,false,api)&&c.state==PetCapture::Unknown);
    api.allow=true;CHECK(c.apply(nullptr,false,api)&&c.state==PetCapture::Normal);
    CHECK(!Settings::firstUse().excludePet);
    std::puts("PASS: capture opt-in, unsupported platform, failed affinity, rollback, retry and marker hint.");
    return 0;
}
