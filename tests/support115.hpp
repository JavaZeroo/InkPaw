#pragma once
#include "../src/instance.hpp"
#include "guard1171.hpp"
// Use the production wait loop with a local stand-in. Exercising the
// heartbeat here must never touch the interactive desktop cursor.
static int testGuardLoop(){
    struct Cursor {
        bool hidden=false;
        bool prepare(){return true;}
        bool conceal(bool on){hidden=on;return true;}
        void show(BOOL){}
    } cursor;
    HANDLE parent=CreateEventW(nullptr,TRUE,FALSE,nullptr);
    HANDLE change=CreateEventW(nullptr,FALSE,FALSE,nullptr);
    CHECK(parent&&change);
    CursorState state{};
    std::thread guard([&](){cursorLoop(cursor,parent,change,&state);});
    auto waitFor=[&](LONG expected){
        ULONGLONG start=GetTickCount64();
        while(InterlockedCompareExchange(&state.actual,0,0)!=expected){
            if(GetTickCount64()-start>=1500)return false;
            ::Sleep(2);
        }
        return true;
    };
    auto hide=[&](){
        InterlockedExchange64(&state.beat,LONG64(GetTickCount64()));
        InterlockedExchange(&state.wantHidden,1);
        SetEvent(change);return waitFor(2);
    };
    bool ready=waitFor(1)&&hide();
    auto start=GetTickCount64();
    bool recovered=ready&&waitFor(1);
    auto elapsed=GetTickCount64()-start;
    bool again=recovered&&hide();
    SetEvent(parent);guard.join();
    CloseHandle(parent);CloseHandle(change);
    CHECK(again&&elapsed<1500&&!cursor.hidden&&state.actual==1);
    printf("PASS: simulated pointer heartbeat timeout %llu ms and parent exit.\n",
           static_cast<unsigned long long>(elapsed));
    return 0;
}
static int testSupport115(){
    CHECK(testGuardLoop()==0);
    CHECK(testPointerRecovery()==0);
    auto defaults=Settings::firstUse();
    CHECK(defaults.mode==0&&defaults.pet==defaultPet);
    CHECK(noticeText(201).find(L"Permission is hereby granted")!=std::wstring::npos);
    CHECK(noticeText(202).size()>100);
    auto id=BuildIdentity::read(GetCurrentProcess());
    CHECK(id.version==L"1.19.0"&&id.same(id));
    auto old=id;old.version=L"1.13.0";CHECK(!id.same(old));
    old=id;old.filename=L"AnotherEdition.exe";CHECK(!id.same(old));
    CHECK(heartbeatFresh(1819,1000)&&!heartbeatFresh(1820,1000));
    App a;a.isolated=true;a.config=defaults;
    a.doPanel(Panel::Guide);CHECK(a.panel.tab==5);
    a.doPanel(Panel::TryPaw);
    CHECK(a.panel.previewConfig(a.config).pointerMode()==2&&a.config.mode==0);
    a.panelMessage(nullptr,WM_KEYDOWN,VK_ESCAPE,0);
    CHECK(a.config.mode==0&&a.panel.tab==5&&!a.panel.trial);
    a.doPanel(Panel::TryDot);a.doPanel(Panel::ApplyTrial);
    CHECK(a.config.mode==1&&!a.panel.trial);
    a.doPanel(Panel::RestoreArrow);CHECK(a.config.mode==0);
    a.mainMessage(nullptr,WM_WTSSESSION_CHANGE,WTS_SESSION_LOCK,0);
    a.mainMessage(nullptr,WM_POWERBROADCAST,PBT_APMSUSPEND,0);
    a.mainMessage(nullptr,WM_WTSSESSION_CHANGE,WTS_SESSION_UNLOCK,0);CHECK(a.suspended());
    a.mainMessage(nullptr,WM_POWERBROADCAST,PBT_APMRESUMEAUTOMATIC,0);CHECK(!a.suspended());
    a.togglePause();
    a.mainMessage(nullptr,WM_QUERYENDSESSION,0,0);a.mainMessage(nullptr,WM_ENDSESSION,0,0);
    CHECK(a.suspended());a.togglePause();CHECK(!a.suspended());
    a.mainMessage(nullptr,WM_WTSSESSION_CHANGE,WTS_REMOTE_DISCONNECT,0);CHECK(a.suspended());
    a.mainMessage(nullptr,WM_WTSSESSION_CHANGE,WTS_CONSOLE_CONNECT,0);CHECK(!a.suspended());
    FrameStats stats;
    Monitor monitor;monitor.hz=100;
    for(int i=0;i<=805;i++)stats.push(i*.010+1,.002,monitor,0,FrameStats::Active,100);
    auto report=stats.report(120,1.5f,0);
    CHECK(stats.groups[0].frames[FrameStats::Active].gaps.count==600&&report.find(L"150%")!=std::wstring::npos);
    CHECK(report.find(L"10.00 ms")!=std::wstring::npos&&report.find(L"2.00 ms")!=std::wstring::npos);
    CHECK(report.find(L'\\')==std::wstring::npos&&report.find(L"Users")==std::wstring::npos);
    unsigned undo=1u<<4,redo=1u<<5;
    for(unsigned disabled=0;disabled<=Settings::allShortcuts;++disabled){
        for(bool shift:{false,true})for(auto item:shortcuts){
            ShortcutKeys keys;
            unsigned seen=0;
            auto poll=[&](int key){
                for(unsigned i=0;i<shortcuts.size();++i)if(shortcuts[i].key==key)seen|=1u<<i;
                return key==item.key;
            };
            Shortcut hit=keys.update(true,shift,false,poll,disabled);
            unsigned allowed=(~disabled)&Settings::allShortcuts;
            if(allowed&redo)allowed|=undo;
            CHECK(seen==allowed);
            defaults.disabledKeys=disabled;
            auto want=shift?(item.key=='Z'?Shortcut::Redo:Shortcut::None):item.action;
            if(!defaults.allows(want))want=Shortcut::None;
            CHECK(hit==want);
            CHECK(keys.update(true,!shift,false,poll,disabled)==Shortcut::None);
        }
    }
    wchar_t path[MAX_PATH]{};
    CHECK(CreateDirectoryW(L"build",nullptr)||GetLastError()==ERROR_ALREADY_EXISTS);
    CHECK(GetTempFileNameW(L"build",L"ipw",0,path));
    wchar_t absolute[4096];CHECK(GetFullPathNameW(path,std::size(absolute),absolute,nullptr));
    auto backup=Settings::snapshot(absolute);
    auto put=[&](const char* content){
        FILE* f=_wfopen(absolute,L"wb");if(!f)return false;
        bool ok=std::fputs(content,f)>=0;return std::fclose(f)==0&&ok;
    };
    CHECK(put("[InkPaw]\r\nPet=8\r\nMarker=2\r\nSize=104\r\nShortcuts=0\r\n"));
    Settings cfg=Settings::firstUse();cfg.load(absolute);
    CHECK(cfg.mode==2&&cfg.size==104&&!cfg.keyFx&&cfg.pet==releasePet(8));
    HANDLE lock=CreateFileW(absolute,GENERIC_READ,FILE_SHARE_READ,nullptr,OPEN_EXISTING,0,nullptr);
    CHECK(lock!=INVALID_HANDLE_VALUE&&!cfg.save(absolute));
    CloseHandle(lock);CHECK(Settings::version(absolute)==0);
    CHECK(cfg.save(absolute)&&Settings::version(absolute)==Settings::schema);
    cfg.mode=1;CHECK(cfg.save(absolute));
    Settings copy;copy.load(backup);CHECK(copy.size==104&&copy.mode==2&&!copy.keyFx);
    CHECK(put("[InkPaw]\r\nSchemaVersion=12\r\nMarker=3\r\n"));
    CHECK(!cfg.save(absolute)&&Settings::version(absolute)==12);
    DeleteFileW(absolute);DeleteFileW(backup.c_str());
    std::puts("PASS: settings migration, locked file, future format, first use, 4096 shortcut filters, session holds, privacy and notices.");
    return 0;
}
