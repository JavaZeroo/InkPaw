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
