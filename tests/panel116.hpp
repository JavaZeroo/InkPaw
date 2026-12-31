#pragma once
// Resolve the actual window's MSAA client. Render into an offscreen DIB,
// without changing the user's contrast theme or launching a screen reader.
static int testPanel116(App& a){
    auto object=PanelAccess::entry<LPFNACCESSIBLEOBJECTFROMWINDOW>(L"oleacc.dll","AccessibleObjectFromWindow");
    auto freeText=PanelAccess::entry<decltype(&SysFreeString)>(L"oleaut32.dll","SysFreeString");
    CHECK(object&&freeText);
    auto& p=a.panel;
    Settings config=Settings::firstUse();config.contrast=true;
    float oldScale=p.dpi;
    bool oldSystem=p.systemContrast;
    p.dpi=1.25f;p.systemContrast=false;
    Surface screen;
    int w=rnd(Panel::W*p.dpi),h=rnd(Panel::H*p.dpi);
    CHECK(screen.resize(w,h));
    IAccessible* client=nullptr;
    CHECK(SUCCEEDED(object(p.window,OBJID_CLIENT,__uuidof(IAccessible),reinterpret_cast<void**>(&client)))&&client);
    auto release=[](IAccessible* p){p->Release();};
    std::unique_ptr<IAccessible,decltype(release)> owner(client,release);
    int labels=0,toggles=0;
    for(int page=0;page<8;++page){
        a.doPanel(page<5?Panel::Tab1+page:page==5?Panel::Guide:Panel::Tab1);
        if(page==6)p.editingMarker=1;
        if(page==7){
            p.outfit.start(config);p.outfit.cycle(1);p.outfit.reaction=1;
            p.rule={L"规则 · Paint",L"自动 · Paint.exe · 默认日常",L"临时用日常"};
        }
        p.paint(screen.dc,config,false,{0,0,w,h});
        if(page==7)CHECK(p.findHit(Panel::MailNext)&&p.findHit(Panel::MailPaste)&&p.findHit(Panel::ToggleRule));
        LONG count=0;
        CHECK(client->get_accChildCount(&count)==S_OK&&count>0&&size_t(count)==p.hits.size());
        p.focus=0;
        for(LONG i=1;i<=count;++i){
            p.moveFocus(1);
            auto& hit=p.hits[i-1];
            CHECK(p.focus==hit.id&&p.findHit(hit.id)==&hit);
            VARIANT child{},role{},state{},picked{};child.vt=VT_I4;child.lVal=i;
            BSTR label=nullptr;
            CHECK(client->get_accName(child,&label)==S_OK&&label&&*label&&hit.name==label);
            if(hit.id==Panel::MailNext)CHECK(hit.name.find(petNames[Tabby])!=std::wstring::npos);
            if(hit.id==Panel::ToggleRule)CHECK(hit.name.find(L"Paint.exe")!=std::wstring::npos);
            freeText(label);++labels;
            CHECK(client->get_accRole(child,&role)==S_OK&&role.vt==VT_I4&&role.lVal==hit.role);
            CHECK(client->get_accState(child,&state)==S_OK&&state.vt==VT_I4&&(state.lVal&STATE_SYSTEM_FOCUSABLE));
            if(hit.id==Panel::AvoidText||hit.id==Panel::FadeText||hit.id==Panel::Outline){
                CHECK(role.lVal==ROLE_SYSTEM_CHECKBUTTON&&(state.lVal&STATE_SYSTEM_CHECKED));
                ++toggles;
            }
            LONG x=0,y=0,width=0,height=0;
            CHECK(client->accLocation(&x,&y,&width,&height,child)==S_OK&&width>0&&height>0);
            CHECK(client->accHitTest(x+width/2,y+height/2,&picked)==S_OK&&picked.vt==VT_I4&&picked.lVal==i);
        }
        p.moveFocus(1);CHECK(p.focus==p.hits.front().id);
        p.moveFocus(-1);CHECK(p.focus==p.hits.back().id);
        p.paint(screen.dc,config,false,{0,0,w,h});
        CHECK((p.base.pixels[0]&0xffffff)==0xffffff);
    }
    CHECK(toggles==3);
    p.systemContrast=oldSystem;p.dpi=oldScale;p.rule={};
    a.doPanel(Panel::Tab1);
    printf("Panel access: %d MSAA labels, roles, focus stops and hit tests, 8 high-contrast views.\n",labels);
    return 0;
}
