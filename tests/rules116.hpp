#pragma once
// Synthetic focus events only. Do not inspect other windows or change any
// real cursor, login shortcut or user preferences.
static int testRules116(){
    {
        RuleBook onlyFull;onlyFull.fullScreen=true;
        WorkPolicy p;Foreground a{L"",true,11},b{L"",true,12};
        p.observe(0,a,onlyFull);p.observe(.3,a,onlyFull);
        CHECK(p.mode==2);p.temporary=0;p.evaluate(onlyFull);CHECK(!p.mode);
        p.observe(1,b,onlyFull);p.observe(1.3,b,onlyFull);
        CHECK(p.mode==2&&p.reason==WorkPolicy::Full);
    }
    App a;a.isolated=true;a.config=Settings::firstUse();a.config.mode=2;
    auto& cfg=a.config;auto& rules=cfg.rules;
    CHECK(!rules.enabled()&&!cfg.mail&&!cfg.reduced&&!cfg.contrast);
    CHECK(!rules.set(L"C:\\path\\a.exe",1)&&!rules.set(L"bad\n.exe",1)&&!rules.set(L"x.exe",3));
    CHECK(rules.set(L"画板 & demo.exe",0)&&rules.set(L"画板 & DEMO.exe",1)&&rules.items.size()==1);
    CHECK(rules.set(L"Game.exe",2)&&rules.set(L"Keep.exe",0));rules.fullScreen=true;
    auto tick=[&](double t,const wchar_t* name,bool full=false){
        bool was=a.suspended();
        if(a.policy.observe(t,{name,full},rules))a.applyPolicy(was);
    };
    tick(1,L"game.exe");tick(1.24,L"game.exe");CHECK(!a.suspended());
    tick(1.25,L"Other.exe");tick(1.52,L"other.exe");CHECK(!a.suspended());
    tick(2,L"画板 & Demo.exe",true);tick(2.25,L"画板 & Demo.exe",true);
    CHECK(a.workMode()==WorkMode::Precision&&cfg.precise()&&!cfg.precision&&!cfg.pointerMode()&&!cfg.reactions());
    CHECK(a.policy.reason==WorkPolicy::Application);
    a.doPanel(Panel::TryDot);a.doPanel(Panel::ApplyTrial);
    CHECK(cfg.mode==1&&cfg.precise()&&!cfg.pointerMode());
    a.setWorkMode(WorkMode::Daily);
    CHECK(a.policy.reason==WorkPolicy::Override&&cfg.pointerMode()==1&&!cfg.precision);
    tick(2.4,L"画板 & demo.exe");tick(2.8,L"画板 & demo.exe");
    CHECK(a.policy.reason==WorkPolicy::Override);
    tick(3,L"Game.exe");tick(3.26,L"game.exe");CHECK(a.suspended()&&!a.paused&&!a.presenting);
    a.togglePause();CHECK(!a.suspended()&&a.policy.reason==WorkPolicy::Override);
    a.togglePause();CHECK(a.paused);
    tick(4,L"movie.exe",true);tick(4.31,L"movie.exe",true);
    CHECK(a.policy.reason==WorkPolicy::Full&&a.paused);
    tick(5,L"keep.exe",true);tick(5.29,L"keep.exe",true);
    CHECK(a.paused&&a.policy.reason==WorkPolicy::Application);
    a.togglePause();CHECK(!a.suspended()&&cfg.pointerMode()==1);
    a.setWorkMode(WorkMode::Present);
    tick(6,L"Else.exe");tick(6.4,L"Else.exe");CHECK(a.suspended()&&a.presenting);
    a.togglePause();CHECK(!a.suspended()&&cfg.ruleMode==-1);
    a.setWorkMode(WorkMode::Precision);CHECK(cfg.precision);
    tick(7,L"Keep.exe");tick(7.5,L"Keep.exe");CHECK(cfg.precision&&!cfg.precise());
    tick(8,L"other.exe");tick(8.5,L"other.exe");CHECK(cfg.precision&&cfg.precise());
    a.setWorkMode(WorkMode::Daily);CHECK(!cfg.precision);
    a.doPanel(Panel::Tab1);a.doPanel(Panel::MailTry);
    CHECK(!cfg.mail&&a.panel.displayStyle(cfg).mail);
    a.doPanel(Panel::MailCopy);CHECK(a.panel.keyPreview()&&a.panel.selectedKey==0);
    a.doPanel(Panel::MailBack);CHECK(!a.panel.mailTry&&!cfg.mail);
    a.doPanel(Panel::MailTry);a.doPanel(Panel::MailApply);
    CHECK(cfg.mail&&cfg.style().mail);
    a.doPanel(Panel::Pet1+Rabbit);CHECK(cfg.mail&&!cfg.style().mail);
    a.doPanel(Panel::Pet1+Tabby);CHECK(cfg.style().mail);
    a.doPanel(Panel::MailTry);a.doPanel(Panel::MailOff);CHECK(!cfg.mail&&!a.panel.mailTry);
    cfg.mail=cfg.contrast=cfg.reduced=true;
    CHECK(!cfg.reactions()&&!cfg.playful()&&cfg.pointerMode()==1);
    a.wheel(1,120,{0,0});CHECK(a.motion.rolled<0);
    for(int j=3;j<32;++j)CHECK(rules.set(L"demo "+std::to_wstring(j)+L".exe",j%3));
    CHECK(!rules.set(L"another.exe",1));
    wchar_t tmp[MAX_PATH]{},file[4096]{};
    CHECK(GetTempFileNameW(L"build",L"app",0,tmp));
    CHECK(GetFullPathNameW(tmp,std::size(file),file,nullptr));
    FILE* old=_wfopen(file,L"wb");CHECK(old);
    CHECK(std::fputs("[InkPaw]\r\nSchemaVersion=1\r\nPet=1\r\nMarker=2\r\n",old)>=0);
    CHECK(std::fclose(old)==0);
    HANDLE lock=CreateFileW(file,GENERIC_READ,0,nullptr,OPEN_EXISTING,0,nullptr);
    CHECK(lock!=INVALID_HANDLE_VALUE);
    Settings state=Settings::firstUse();CHECK(state.startup(file)==Settings::Load::ReadOnly);
    CloseHandle(lock);CHECK(state.startup(file)==Settings::Load::Migrate&&state.pet==1&&state.mode==2);
    cfg.ruleMode=2;CHECK(cfg.save(file));
    Settings loaded=Settings::firstUse();CHECK(loaded.startup(file)==Settings::Load::Current);
    CHECK(loaded.ruleMode==-1&&loaded.mail&&loaded.contrast&&loaded.reduced&&loaded.rules.fullScreen);
    CHECK(loaded.rules.serialize()==rules.serialize()&&loaded.rules.find(L"画板 & DEMO.exe")==0);
    auto backup=Settings::snapshot(file);
    loaded=Settings::firstUse();loaded.load(backup);
    CHECK(loaded.pet==1&&loaded.mode==2&&!loaded.rules.enabled()&&!loaded.reduced&&!loaded.mail);
    DeleteFileW(file);DeleteFileW(backup.c_str());
    CHECK(state.startup(file)==Settings::Load::Missing);
    // Exercise the shell link APIs only inside the temporary build folder.
    {
        HRESULT hr=CoInitializeEx(nullptr,COINIT_APARTMENTTHREADED);
        CHECK(SUCCEEDED(hr));
        LoginShortcut login;
        login.link=std::wstring(file)+L".lnk";
        wchar_t path[4096]{};
        CHECK(GetModuleFileNameW(nullptr,path,DWORD(std::size(path)))>0);
        login.exe=path;
        CHECK(login.read()==LoginShortcut::Missing&&login.change(true));
        CHECK(login.read()==LoginShortcut::Enabled);
        login.exe+=L".different.exe";
        CHECK(login.read()==LoginShortcut::Conflict&&!login.change(false));
        login.exe=path;
        CHECK(login.change(false)&&login.read()==LoginShortcut::Missing);
        CoUninitialize();
    }
    // Native controls use real selection notifications, without showing a window.
    a.config.ruleMode=-1;
    HWND w=CreateDialogParamW(module(),MAKEINTRESOURCEW(IDD_DAILY),nullptr,&Daily::dialog<App>,LPARAM(&a));
    CHECK(w&&a.daily.window==w&&!IsWindowVisible(w)&&!IsWindowEnabled(GetDlgItem(w,IDC_AUTOSTART)));
    a.daily.selectApp(L"Game.exe");a.daily.match(rules);
    CHECK(a.daily.choice(IDC_BEHAVIOR)==2);
    SendMessageW(w,WM_COMMAND,IDC_DELETE_RULE,0);
    CHECK(rules.items.size()==31&&rules.find(L"game.exe")<0);
    a.daily.select(IDC_BEHAVIOR,1);SendMessageW(w,WM_COMMAND,IDC_SAVE_RULE,0);
    CHECK(rules.find(L"game.exe")==31&&rules.items.back().mode==WorkMode::Precision);
    a.daily.check(IDC_REDUCED,false);SendMessageW(w,WM_COMMAND,IDC_REDUCED,0);CHECK(!cfg.reduced);
    SendMessageW(w,WM_COMMAND,IDC_RESTORE,0);CHECK(!cfg.mode);
    SendMessageW(w,WM_COMMAND,IDC_TOGGLE_PAUSE,0);CHECK(a.paused);
    SendMessageW(w,WM_COMMAND,IDOK,0);CHECK(!a.daily.window);
    CHECK(!a.writePending);
    std::puts("PASS: 250ms focus filter, rule priority, manual override, native controls, trial isolation, reduced motion, 32 Unicode rules and schema 1 migration.");
    return 0;
}
