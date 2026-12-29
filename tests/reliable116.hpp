#pragma once
// No interactive desktop or user files. Feed timestamps directly to the
// same debounce, retry and exit logic as the message loop.
static int testReliable116(){
    CHECK(CreateDirectoryW(L"build",nullptr)||GetLastError()==ERROR_ALREADY_EXISTS);
    wchar_t tmp[MAX_PATH]{},file[4096]{};
    CHECK(GetTempFileNameW(L"build",L"ipw",0,tmp));
    DWORD len=GetFullPathNameW(tmp,std::size(file),file,nullptr);
    CHECK(len>0&&len<std::size(file));
    for(int old:{1,2})for(int retries:{0,1,6}){
        auto config=Settings::firstUse();config.mode=old;
        CHECK(config.save(file));
        App app;app.config.load(file);
        app.doPanel(Panel::RestoreArrow);
        app.isolated=true; // only explicit writes to the private test path
        CHECK(app.config.mode==0&&app.writePending&&app.writeDue>0);
        app.deliverWriteAt(app.writeDue-.01,file);
        CHECK(app.writePending&&app.writeRetries==0);
        double due=app.writeDue;
        if(retries){
            HANDLE lock=CreateFileW(file,GENERIC_READ,FILE_SHARE_READ,nullptr,OPEN_EXISTING,0,nullptr);
            CHECK(lock!=INVALID_HANDLE_VALUE);
            for(int i=0;i<retries;i++){
                CHECK(app.writeDue>=due);
                double deadline=app.writeDue;
                app.deliverWriteAt(deadline,file);
                CHECK(app.panel.saveFailed&&!app.panel.saveReadOnly&&app.writePending);
                CHECK((app.writeDue>deadline)==(i<5));
            }
            CloseHandle(lock);
            Settings unchanged;unchanged.load(file);
            CHECK(unchanged.mode==old);
        }
        if(retries==6){
            CHECK(!app.writeDue);
            app.deliverWriteAt(due+120,file);
            CHECK(app.writePending); // no tight retry loop
            app.deliverWriteAt(due+121,file,true);
        }else app.deliverWriteAt(due+120,file);
        Settings next;next.load(file);
        CHECK(next.mode==0&&!app.writeDue&&!app.writePending&&!app.panel.saveFailed);
    }
    // A newer version may have replaced the file after this session began.
    for(const char* version:{"12","-1"}){
        FILE* f=_wfopen(file,L"wb");CHECK(f);
        CHECK(std::fprintf(f,"[InkPaw]\r\nSchemaVersion=%s\r\nMarker=2\r\n",version)>0);
        CHECK(std::fclose(f)==0);
        App app;app.config=Settings::firstUse();app.queueWrite(1);app.isolated=true;
        app.deliverWriteAt(2,file);
        CHECK(app.panel.saveReadOnly&&!app.writeDue&&!app.writePending);
        app.isolated=false;app.queueWrite(3);app.isolated=true;
        CHECK(!app.writePending);
        app.deliverWriteAt(4,file,true);
        CHECK(Settings::version(file)==std::atoi(version));
    }
    DeleteFileW(file);DeleteFileW(Settings::snapshot(file).c_str());
    std::puts("PASS: dot and paw restoration after transient lock, bounded retries, final exit save and future schema protection.");

    FrameStats stats;
    Monitor display;display.hz=120;
    display.which=reinterpret_cast<HMONITOR>(UINT_PTR(0x11111111));
    double t=1;
    auto active=[&](double dt,double press=-1){
        stats.push(t+=dt,.001,display,0,FrameStats::Active,display.hz,press);
    };
    for(int i=0;i<11;i++)active(1./120);
    active(.300);
    active(1./120);
    for(int i=0;i<=600;i++)stats.push(t+=1./32,.004,display,0,FrameStats::Resting,32);
    for(int i=0;i<=18;i++)stats.push(t+=1./18,.002,display,0,FrameStats::Asleep,18);
    auto& first=stats.groups.front();
    auto& live=first.frames[FrameStats::Active];
    CHECK(live.gaps.count==12&&first.work.count==12&&std::abs(live.worst-300)<.001&&live.late==1);
    CHECK(first.frames[FrameStats::Resting].gaps.count==600&&first.frames[FrameStats::Asleep].gaps.count==18);
    CHECK(first.frames[FrameStats::Resting].late==0&&first.frames[FrameStats::Asleep].late==0);
    auto report=stats.report(120,1,0);
    for(auto s:{L"300.00 ms",L"长帧 1",L"31.25 ms",L"55.56 ms",L"1.00 ms"})
        CHECK(report.find(s)!=std::wstring::npos);
    // The same submitted strike spans many frames. Time it once.
    double press=t;
    active(.006,press);active(.008,press);
    CHECK(first.tap.count==1&&std::abs(first.tap.values[0]-6)<.001);
    stats.interrupt();active(120);
    CHECK(live.gaps.count==13&&live.late==1);
    // Equal refresh rates on two displays and a refresh change on one.
    display.which=reinterpret_cast<HMONITOR>(UINT_PTR(0x22222222));
    active(.5);active(1./120);
    display.hz=144;active(.7);active(1./144);
    CHECK(stats.groups.size()==3);
    CHECK(first.id!=stats.groups[1].id&&stats.groups[1].id==stats.groups[2].id);
    CHECK(stats.groups[1].frames[0].gaps.count==1&&stats.groups[2].frames[0].gaps.count==1);
    report=stats.report(144,1,0);
    for(auto s:{L"120 Hz",L"144 Hz",L"6.00 ms",L"8.33 ms",L"6.94 ms"})CHECK(report.find(s)!=std::wstring::npos);
    for(auto s:{L"11111111",L"22222222",L"Users",L"\\"})CHECK(report.find(s)==std::wstring::npos);
    for(int hz:{60,75,90,165,240,360,540}){display.hz=hz;active(.3);active(1./hz);}
    CHECK(stats.groups.size()==FrameStats::capacity);
    CHECK(stats.groups[stats.current].frames[0].late==0);
    std::puts("PASS: 300 ms hitch, active/idle/sleep isolation, visible frame breaks, press to submit, monitor and rate grouping.");
    return 0;
}
