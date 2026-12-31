#pragma once
// All foreground and power reports here are local messages in an isolated
// test app. Never request a lock, switch monitors or write user preferences.
static int testOutfit119(){
    using P=Panel;
    App a;a.test=a.isolated=true;
    auto& p=a.panel;auto& cfg=a.config;
    cfg=Settings::firstUse();cfg.pet=Ink;cfg.lastBuiltin=Rabbit;
    p.selectedKey=3;
    auto key=[&](WPARAM k,LPARAM flags=1){a.panelMessage(nullptr,WM_KEYDOWN,k,flags);};
    a.doPanel(P::MailTry);
    p.outfit.palette.choose({true,0x156d89,0x78e0cc,0x36aac1});
    int styles=0;
    for(int eye=0;eye<int(std::size(irises));++eye){
        cfg.iris=eye;
        for(int id:{P::MailWalk,P::MailSit,P::MailCopy,P::MailPaste}){
            a.doPanel(id);
            p.playhead()=.13f;
            CHECK(p.keyPreview()==(id==P::MailCopy||id==P::MailPaste));
            if(p.keyPreview())CHECK(p.previewKey()==int(id==P::MailPaste));
            else CHECK(p.clip==(id==P::MailWalk?Walk:Sit));
            for(int i=0;i<petCatalog.size();++i){
                auto style=p.displayStyle(cfg);
                CHECK(style.pet==petCatalog[i]&&style.mail&&style.eyes==irises[eye]);
                CHECK(style.leather==0x156d89&&style.trim==0x78e0cc&&style.flap==0x36aac1);
                CHECK(p.outfit.palette.pending&&p.playhead()==.13f&&p.playing&&p.selectedKey==3);
                CHECK(cfg.pet==Ink&&cfg.lastBuiltin==Rabbit&&!cfg.mail&&!cfg.theme.custom&&!a.writePending);
                key(VK_RIGHT);++styles;
            }
            CHECK(p.outfit.model==Ink);
        }
    }
    key(VK_LEFT);CHECK(p.outfit.model==Rabbit);
    key(VK_LEFT,0x40000001);CHECK(p.outfit.model==Rabbit);
    p.focus=P::Timeline;key(VK_RIGHT);
    CHECK(!p.playing&&p.outfit.model==Rabbit&&p.playhead()!=.13f);
    a.doPanel(P::MailNext);CHECK(!p.playing&&p.outfit.model==Ink);
    key(VK_ESCAPE);
    CHECK(!p.outfit.active()&&!p.outfit.palette.pending&&p.focus==P::MailTry);
    CHECK(p.selectedKey==3&&!p.keyPreview()&&!cfg.theme.custom&&!cfg.mail&&a.running);
    a.doPanel(P::MailTry);a.doPanel(P::MailPrev);a.doPanel(P::MailApply);
    CHECK(cfg.mail&&cfg.pet==Ink&&!p.outfit.active()&&p.displayStyle(cfg).pet==Ink);
    a.doPanel(P::MailTry);a.doPanel(P::MailNext);a.doPanel(P::MailOff);
    CHECK(!cfg.mail&&cfg.pet==Ink&&cfg.lastBuiltin==Rabbit);
    cfg.reduced=true;
    for(int id:{P::Tab2,P::Tab5,P::MailBack,P::MailOff,P::No}){
        a.doPanel(P::Tab1);a.doPanel(P::MailTry);a.doPanel(P::MailPaste);
        p.outfit.palette.choose({true,0x156d89,0x78e0cc,0x36aac1});
        key(VK_RIGHT);
        CHECK(!p.playing&&p.outfit.model==Tabby&&p.previewKey()==1);
        if(id)a.doPanel(id);else a.panelMessage(nullptr,WM_CLOSE,0,0);
        CHECK(!p.outfit.active()&&!p.outfit.palette.pending&&!p.playing&&p.selectedKey==3);
        CHECK(!cfg.mail&&!cfg.theme.custom&&cfg.pet==Ink&&!a.writePending);
    }
    std::printf("PASS: %d independent outfit previews, arrows, timeline, reduced motion, apply and discard.\n",styles);
    return 0;
}

static int testRuleHint119(){
    App a;a.test=a.isolated=true;a.config=Settings::firstUse();
    auto& rules=a.config.rules;auto& hint=a.panel.rule;
    rules.fullScreen=true;
    CHECK(rules.set(L"Draw&A.exe",1)&&rules.set(L"Paint.exe",1)&&rules.set(L"Chat.exe",0));
    auto observe=[&](double t,Foreground fg){
        bool was=a.suspended();
        if(a.policy.observe(t,fg,rules))a.applyPolicy(was);
    };
    observe(1,{L"Draw&A.exe"});observe(1.25,{L"Draw&A.exe"});
    CHECK(hint.visible()&&hint.action==L"临时用日常"&&hint.summary==L"规则 · Draw&A");
    CHECK(RuleHint::menuText(hint.detail).find(L"Draw&&A.exe")!=std::wstring::npos);
    observe(2,{L"Paint.exe"});observe(2.24,{L"Paint.exe"});
    CHECK(hint.summary==L"规则 · Draw&A");
    observe(2.25,{L"Paint.exe"});
    CHECK(hint.summary==L"规则 · Paint"&&a.config.precise());
    a.doPanel(Panel::ToggleRule);
    CHECK(!a.config.precise()&&hint.action==L"恢复精细操作"&&!a.config.precision);
    a.toggleRule();CHECK(a.config.precise()&&!a.config.precision);
    a.togglePause();CHECK(!hint.visible());a.togglePause();CHECK(hint.visible());
    observe(3,{L"Chat.exe"});observe(3.25,{L"Chat.exe"});
    CHECK(hint.action==L"临时用精细操作");
    a.toggleRule();CHECK(a.config.precise()&&hint.action==L"恢复日常");
    observe(4,{L"Private.exe",true});observe(4.25,{L"Private.exe",true});
    CHECK(a.suspended()&&hint.visible()&&hint.detail.find(L"Private")==std::wstring::npos);
    a.toggleRule();CHECK(!a.suspended()&&hint.action==L"恢复收起宠物");
    a.doPanel(Panel::ToggleRule);CHECK(a.suspended()&&!a.config.precision);
    observe(5,{L"Other.exe"});observe(5.25,{L"Other.exe"});
    CHECK(!a.suspended()&&!hint.visible()&&!a.config.precision&&!a.writePending);
    CHECK(RuleHint::shorten(L"123\U0001f43e45",5)==L"123…"&&RuleHint::shorten(L"a",0).empty());
    std::puts("PASS: matched rule, same-mode rename, temporary mode, restore, neutral fullscreen label.");
    return 0;
}

static int testStandby119(){
    App a;a.test=true;a.config=Settings::firstUse();a.config.rules.fullScreen=true;
    auto power=[&](WPARAM type,LPARAM data=0){return a.mainMessage(nullptr,WM_POWERBROADCAST,type,data);};
    struct Update {GUID setting;DWORD length,data;};
    static_assert(offsetof(Update,data)==offsetof(POWERBROADCAST_SETTING,Data));
    auto display=[&](DWORD value,DWORD size=sizeof(DWORD),GUID id=GUID_SESSION_DISPLAY_STATUS){
        Update event{id,size,value};
        return power(PBT_POWERSETTINGCHANGE,LPARAM(&event));
    };
    display(0,1);display(3);display(0,4,GUID_NULL);power(PBT_POWERSETTINGCHANGE);
    CHECK(!a.suspended()&&a.deadlines().scheduled);
    a.motion.start(now(),{200,200});
    a.motion.buttons=1;a.motion.isDrag=true;
    CHECK(display(PowerMonitorOff)==TRUE&&a.blocked==App::DisplayOff);
    CHECK(!a.previewActive()&&!a.deadlines().scheduled);
    a.writeDue=100;
    auto clock=a.deadlines();
    CHECK(clock.scheduled&&clock.wake==100);
    a.writeDue=0;
    a.mainMessage(nullptr,WM_WTSSESSION_CHANGE,WTS_SESSION_LOCK,0);
    power(PBT_APMSUSPEND);display(PowerMonitorOn);
    CHECK(a.blocked==(App::Locked|App::Sleeping)&&!a.deadlines().scheduled);
    a.mainMessage(nullptr,WM_WTSSESSION_CHANGE,WTS_SESSION_UNLOCK,0);
    CHECK(a.blocked==App::Sleeping);
    display(PowerMonitorOff);power(PBT_APMRESUMEAUTOMATIC);
    CHECK(a.blocked==App::DisplayOff);
    display(PowerMonitorDim);
    CHECK(!a.suspended()&&a.redisplay&&a.deadlines().scheduled);
    CHECK(!a.motion.buttons&&!a.motion.isDrag&&!a.motion.taps.count);
    a.redisplay=false;
    display(PowerMonitorOn);CHECK(!a.redisplay);
    a.togglePause();display(PowerMonitorOff);display(PowerMonitorOn);
    CHECK(a.paused&&!a.deadlines().scheduled);
    a.togglePause();CHECK(!a.suspended());
    a.setWorkMode(WorkMode::Present);display(PowerMonitorOff);display(PowerMonitorOn);
    CHECK(a.presenting&&!a.deadlines().scheduled);
    a.togglePause();CHECK(!a.suspended());
    a.test=false; // Query the schedule only. Never read a real foreground window.
    a.config.ruleMode=2;
    CHECK(a.watchForeground()&&a.deadlines().scheduled&&!a.watchShortcuts());
    a.paused=true;
    CHECK(!a.watchForeground()&&!a.deadlines().scheduled);
    a.test=true;a.paused=false;a.config.ruleMode=-1;
    a.rawSince=0x100000002ULL;
    CHECK(a.beforeResume(0x100000006ULL,0xfffffffa));
    CHECK(!a.beforeResume(0x100000006ULL,2)&&!a.beforeResume(0x100000006ULL,7));
    CHECK(!a.beforeResume(0x200000006ULL,1));
    std::puts("PASS: display off, lock and sleep ordering, manual pause, settings deadline and queued input clock wrap.");
    return 0;
}
// Simulate every arrival order followed by every release order. Duplicate
// deliveries must be idempotent, including while an unrelated pause is set.
static int testHoldOrders119(){
    App a;a.test=true;
    std::array<unsigned,5> add={App::Locked,App::Sleeping,App::Ending,App::Disconnected,App::DisplayOff};
    auto drop=add;
    int courses=0;
    for(int mode=0;mode<4;++mode){
        a.paused=mode==1;a.presenting=mode==2;a.config.ruleMode=mode==3?2:-1;
        do{
            do{
                unsigned expected=0;
                a.redisplay=false;
                for(bool on:{true,false})for(auto bit:(on?add:drop)){
                    if(on)expected|=bit;else expected&=~bit;
                    for(int i=0;i<2;++i){
                        a.systemPause(bit,on);
                        CHECK(a.blocked==expected&&a.suspended()==bool(mode||expected));
                        CHECK(a.deadlines().scheduled==(!mode&&!expected));
                        CHECK(a.redisplay==(!expected));
                    }
                }
                CHECK(a.paused==(mode==1)&&a.presenting==(mode==2)&&a.config.ruleMode==(mode==3?2:-1));
                ++courses;
            }while(std::next_permutation(drop.begin(),drop.end()));
        }while(std::next_permutation(add.begin(),add.end()));
    }
    CHECK(courses==57600);
    std::printf("PASS: %d overlapping hold and release orders including duplicate notifications.\n",courses);
    return 0;
}
static int testWakeMotion119(){
    TractionMeter meter;
    int routes=0;
    const V origin{450,500};
    for(auto pet:petOrder)for(int hz:{30,60,120,144,240,540})for(float dpi:{1.f,1.5f,2.f}){
        DesktopTrace d(origin,1.2f,84,dpi,pet);
        auto& app=d.app;
        d.frame(0);d.press(.02,true);
        d.at.x+=45*dpi;d.frame(.2);CHECK(app.motion.isDrag);
        app.hideLayers();app.resumeFollowing(2,origin,1);
        app.pollButtons(2,origin,1);
        CHECK(!app.motion.buttons&&app.resumeHeld==1);
        if(routes%2)app.mousePacket(2.01,10,10,point(origin),RI_MOUSE_LEFT_BUTTON_UP,0);
        else app.pollButtons(2.01,origin,0);
        CHECK(!app.resumeHeld&&!app.motion.taps.count&&!app.writing.s.clicked);
        d.at=origin;
        meter.start();d.frame(2.02,{},false,&meter);
        for(int k:{20,48,106,130}){
            WORD flag=k==20||k==106?RI_MOUSE_LEFT_BUTTON_DOWN:RI_MOUSE_LEFT_BUTTON_UP;
            app.mousePacket(2.14,140,k,point(origin),flag,0);
        }
        CHECK(!app.motion.buttons&&app.motion.taps.count==2);
        int hits=0;
        for(int frame=0;frame<3*hz;frame++){
            double t=2.14+double(frame)/hz;
            bool touching=d.pose.reach==1;
            if(frame==hz)d.press(t,true);
            if(frame==2*hz){CHECK(app.motion.isDrag);d.press(t,false);}
            d.at.x=origin.x+dpi*110*sm(1.f,1.95f,float(t-2.14));
            d.frame(t,{},false,&meter);
            if(frame<hz&&!touching&&d.pose.reach==1)++hits;
        }
        CHECK(hits==2&&!app.motion.buttons&&!app.motion.isDrag);
        ++routes;
    }
    std::printf("PASS: %d resumed holds, first double clicks and subsequent drags.\n",routes);
    return meter.report("Resume contacts");
}
static int testExperience119(){
    CHECK(testOutfit119()==0);
    CHECK(testRuleHint119()==0);
    CHECK(testStandby119()==0);
    CHECK(testHoldOrders119()==0);
    CHECK(testWakeMotion119()==0);
    return 0;
}
