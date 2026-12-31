#pragma once
#include "panel.hpp"
#include "pointer.hpp"
#include "tracking.hpp"
#include "textspace.hpp"
#include "support.hpp"
#include "daily.hpp"
#include "pause-key.hpp"
#include "frame-clock.hpp"

namespace ink {
inline LRESULT CALLBACK router(HWND,UINT,WPARAM,LPARAM);
inline LRESULT CALLBACK layerProc(HWND w,UINT m,WPARAM a,LPARAM b){
    switch(m){
        case WM_MOUSEACTIVATE:return MA_NOACTIVATE;
        case WM_NCHITTEST:return HTTRANSPARENT;
        case WM_ERASEBKGND:return TRUE;
        case WM_DPICHANGED:return 0;
        default:return DefWindowProcW(w,m,a,b);
    }
}
struct App {
    HWND ctrl=nullptr;
    Panel panel;
    Daily daily;
    ForegroundWatch watch;
    WorkPolicy policy;
    double returnAt=-1;
    Layer pet;
    PetCapture capture;
    Marker mark;
    PointerCue cue;
    PointerGuard guard;
    CursorTrack cursor;
    BodyScale bodyScale;
    MenuZoom menuZoom;
    Writing writing;
    TextSpace space;
    PetOpacity opacity;
    SleepLook sleepLook;
    Artist artist;
    Motion motion;
    ShortcutKeys shortcutKeys;
    ShortcutPlayer keys;
    double nextKeys=0;
    Follow follow;
    Monitor monitor;
    Settings config;
    AudioCue audio;
    Loudness* loud=nullptr;
    NOTIFYICONDATAW tray{};
    UINT taskbar=0;
    PauseKey pauseKey;
    bool running=true,paused=false,presenting=false,showingMenu=false,raw=false,notified=false;
    SessionEvents sessions;
    FrameStats stats;
    enum SystemHold { Locked=1, Sleeping=2, Ending=4, Disconnected=8, DisplayOff=16 };
    unsigned blocked=0;
    bool suspended()const{return paused||presenting||blocked||config.ruleMode==2;}
    void systemPause(unsigned reason,bool on){
        if(bool(blocked&reason)==on)return;
        bool was=suspended();
        policy.waiting=false;
        if(on)blocked|=reason;
        else blocked&=~reason;
        if(!blocked){
            refreshCapture();
            redisplay=true;uiDue=0;
            panel.last=panel.game.last=now();
            watch.next=0;
        }
        updatePause(was);
    }
    WorkMode workMode()const{
        return presenting||config.ruleMode==2?WorkMode::Present:config.precise()?WorkMode::Precision:WorkMode::Daily;
    }
    bool test=false,isolated=false,nextPanel=false,redisplay=false,editing=false;
    double nextFrame=0,uiDue=0,topDue=0,checkAudio=0,writeDue=0,showDue=0;
    bool writePending=false;
    unsigned writeRetries=0;
    void queueWrite(double t){
        if(isolated||test||panel.saveReadOnly)return;
        writePending=true;writeRetries=0;
        writeDue=t+.28;
    }
    // The deadline is only for the timer. An exhausted retry budget
    // must not discard a user's changes before the final exit attempt.
    void deliverWriteAt(double t,const std::wstring& file,bool closing=false){
        if(!writePending||(!closing&&(!writeDue||t<writeDue)))return;
        bool failed=!config.save(file);
        writeDue=0;
        writePending=failed&&!closing;
        if(writePending){
            int version=file.empty()?0:Settings::version(file);
            panel.saveReadOnly=version<0||version>Settings::schema;
            if(panel.saveReadOnly)writePending=false;
            else{
                constexpr double delays[]={.5,2,8,30,60};
                if(writeRetries<std::size(delays))writeDue=t+delays[writeRetries++];
            }
        }
        if(!failed)writeRetries=0;
        if(!closing&&(panel.saveFailed!=failed||panel.saveReadOnly))panel.redraw();
        if(daily.window&&!failed&&panel.saveFailed)daily.message(L"已重新保存设置。");
        panel.saveFailed=failed;
        if(daily.window&&failed)daily.message(panel.saveReadOnly?L"设置来自更高版本，原文件会保留。":L"暂时无法保存设置。请检查文件是否被占用。");
    }
    int activeHz=60;
    FrameStats::State frameState=FrameStats::Active;
    int editingButtons=0,resumeHeld=0;
    HCURSOR arrow=LoadCursorW(nullptr,IDC_ARROW),hand=LoadCursorW(nullptr,IDC_HAND);
    HCURSOR cross=LoadCursorW(nullptr,IDC_CROSS);
    HCURSOR wait=LoadCursorW(nullptr,IDC_WAIT),busy=LoadCursorW(nullptr,IDC_APPSTARTING);

    bool createClass(const wchar_t* name,WNDPROC proc,bool ui=false){
        WNDCLASSEXW wc{sizeof(wc)};
        wc.hInstance=module();wc.lpfnWndProc=proc;wc.lpszClassName=name;
        wc.hCursor=arrow;
        if(ui){wc.hIcon=appIcon(48);wc.hIconSm=appIcon(20);wc.style=CS_HREDRAW|CS_VREDRAW;}
        return RegisterClassExW(&wc)!=0;
    }
    bool init(bool show){
        if(!createClass(LAYER_CLASS,layerProc)||!createClass(EDIT_CLASS,router,true)||
           !createClass(CTRL_CLASS,router))return false;
        ctrl=CreateWindowExW(WS_EX_TOOLWINDOW,CTRL_CLASS,APP_NAME,WS_POPUP,0,0,0,0,nullptr,nullptr,module(),this);
        if(!ctrl||!pet.create())return false;
        monitor.update(mousePoint());
        motion.start(now(),vec(mousePoint()));
        if(test)return true;
        follow.steps.seed=uint32_t(GetTickCount64());
        if(!isolated){
            config=Settings::firstUse();
            auto file=Settings::source();
            auto state=config.startup(file);
            panel.saveReadOnly=state==Settings::Load::ReadOnly;
            if(state==Settings::Load::Missing&&!originalEdition){
                auto legacy=Settings::previousSettings(file);
                if(!legacy.empty()&&GetFileAttributesW(legacy.c_str())!=INVALID_FILE_ATTRIBUTES){
                    Settings old=Settings::firstUse();
                    auto prior=old.startup(legacy);
                    if(prior==Settings::Load::ReadOnly)panel.saveReadOnly=true;
                    else if(prior!=Settings::Load::Missing&&MessageBoxW(nullptr,
                        L"检测到旧版的独立偏好。要导入宠物、指针和跟随设置吗？原文件会保留。",
                        APP_NAME,MB_YESNO|MB_DEFBUTTON2|MB_ICONQUESTION)==IDYES)config=old;
                }
            }
            config.theme=MailTheme::read(ThemePreview::path(false));
            if(file!=Settings::file(false)||state!=Settings::Load::Current)queueWrite(now());
            sessions.start(ctrl);
            taskbar=RegisterWindowMessageW(L"TaskbarCreated");
            tray.cbSize=sizeof(tray);tray.hWnd=ctrl;tray.uID=1;tray.uCallbackMessage=WM_TRAY;
            tray.hIcon=appIcon(GetSystemMetrics(SM_CXSMICON));
            notify(true);bindKey();
            syncMouse(!suspended());
            if constexpr(hasPetSounds)audio.init();
            loud=new Loudness;
        }else{
            config.sound=false;config.hotkey=false;
        }
        refreshCapture();
        updateContrast();
        if(config.reduced)panel.playing=false;
        if(show||!notified)showPanel();
        return true;
    }
    void notify(bool add){
        if(test||isolated)return;
        tray.uFlags=NIF_MESSAGE|NIF_ICON|NIF_TIP|NIF_SHOWTIP;
        std::wstring tip=std::wstring(L"墨爪 InkPaw · ")+workNames[int(workMode())]+L" · "+reason()+
                         L" · "+(suspended()?L"已暂停":petNames[config.pet]);
        if(pauseKey.key)tip+=std::wstring(L" · ")+keyNames[pauseKey.key];
        tip+=L"\n单击设置，右键切换模式";
        wcscpy(tray.szTip,RuleHint::shorten(tip,std::size(tray.szTip)-1).c_str());
        if(add){
            notified=Shell_NotifyIconW(NIM_ADD,&tray)!=FALSE;
            if(notified){
                tray.uVersion=NOTIFYICON_VERSION_4;
                Shell_NotifyIconW(NIM_SETVERSION,&tray);
            }
        }else if(notified)Shell_NotifyIconW(NIM_MODIFY,&tray);
    }
    bool selectKey(int requested,bool initial=false){
        bool accepted=test||isolated||pauseKey.bind(ctrl,requested);
        if(accepted)config.hotkey=requested;
        else if(pauseKey.key)config.hotkey=pauseKey.key;
        panel.keyRejected=!accepted&&!initial;
        panel.hotkeyFailed=!accepted&&!pauseKey.key&&config.hotkey!=0;
        panel.keyConfirmed=accepted&&!initial&&requested!=0;
        notify(false);
        return accepted;
    }
    void bindKey(){selectKey(config.hotkey,true);}
    void syncPointerStatus(bool requested=false){
        bool warn=guard.restorePending&&(requested||!panel.restore.pending());
        bool changed=panel.restore.update(guard.restorePending,config.mode==0,requested);
        if(changed||requested)daily.pointerNotice(panel.restore);
        if(changed||panel.pointerFailed!=guard.failed){
            panel.pointerFailed=guard.failed;
            panel.redraw();
        }
        if(warn&&notified&&!isolated&&!test){
            auto info=tray;
            info.uFlags=NIF_INFO;
            info.dwInfoFlags=NIIF_WARNING;
            wcscpy(info.szInfoTitle,L"墨爪未能确认指针已恢复");
            wcscpy(info.szInfo,L"请在托盘菜单或设置的 F1 页面选择「重试恢复指针」。");
            Shell_NotifyIconW(NIM_MODIFY,&info);
        }
    }
    void hideLayers(){
        stats.interrupt();
        guard.request(false);
        cue={};opacity={};sleepLook={};editingButtons=0;
        mark.layer.hide();pet.hide();follow.reset();cursor.reset();menuZoom={};space.reset();writing.reset();
    }
    void shutdown(){
        sessions.stop();hideLayers();guard.close();
        if(guard.restorePending)guard.retry();
        writing.probe.close();
        if(pauseKey.key)pauseKey.bind(ctrl,0);
        if(notified){Shell_NotifyIconW(NIM_DELETE,&tray);notified=false;}
        syncMouse(false);
        if(loud){loud->disconnect();loud->Release();loud=nullptr;}
        if(!test&&!isolated){
            audio.stop();
            if(writePending)deliverWriteAt(now(),Settings::file(true),true);
        }
        if(daily.window)DestroyWindow(daily.window);
        if(panel.window){DestroyWindow(panel.window);panel.window=nullptr;}
        mark.layer.close();pet.close();
        if(ctrl){DestroyWindow(ctrl);ctrl=nullptr;}
    }
    ~App(){shutdown();}
    void showPanel(){
        if(!panel.window){
            panel.window=CreateWindowExW(WS_EX_APPWINDOW,EDIT_CLASS,L"墨爪 InkPaw",
                 WS_OVERLAPPED|WS_SYSMENU|WS_CAPTION|WS_MINIMIZEBOX,0,0,1,1,nullptr,nullptr,module(),this);
            if(!panel.window)return;
            COLORREF color=RGB(255,254,250);
            DwmSetWindowAttribute(panel.window,35,&color,sizeof(color));
        }
        if(!panel.isOpen()){
            Monitor screen;screen.update(mousePoint());
            if(IsIconic(panel.window))ShowWindow(panel.window,SW_RESTORE);
            panel.setup(panel.window,screen,{},false);
            panel.last=now();panel.dirty=true;
            ShowWindow(panel.window,SW_SHOW);
        }
        SetForegroundWindow(panel.window);
        panel.redraw();uiDue=0;nextFrame=0;
    }
    void hidePanel(){
        panel.endTryOn(config.reduced);
        if(!notified&&!isolated){notify(true);if(!notified){showPanel();return;}}
        if(isolated){running=false;return;}
        ShowWindow(panel.window,SW_HIDE);panel.hover=0;panel.down=0;
        motion.resume(now(),vec(mousePoint()));follow.reset();nextFrame=0;
    }
    ULONGLONG rawSince=0;
    void syncMouse(bool enable){
        if(enable&&!ctrl)return;
        if(enable)rawSince=GetTickCount64();
        if(enable==raw)return;
        RAWINPUTDEVICE device{1,2,enable?DWORD(RIDEV_INPUTSINK):DWORD(RIDEV_REMOVE),enable?ctrl:nullptr};
        // If a subscription cannot be restored, pollButtons still runs.
        if(RegisterRawInputDevices(&device,1,sizeof(device)))raw=enable;
    }
    static int physicalButtons(){
        return (GetAsyncKeyState(VK_LBUTTON)<0?1:0)|(GetAsyncKeyState(VK_RBUTTON)<0?2:0)|
               (GetAsyncKeyState(VK_MBUTTON)<0?4:0);
    }
    void resumeFollowing(double t,V at,int held){
        // A drag started before wake belongs to the previous interaction.
        // Wait for its release, but accept a fresh press on another button.
        resumeHeld=held;retryPressDpi=false;input={};
        returnAt=t;motion.resume(t,at);follow.reset();
    }
    void updatePause(bool before){
        if(suspended()!=before){
            if(suspended()){
                syncMouse(false);
                hideLayers();if(guard.data)guard.close();
                shortcutKeys={};keys={};
                if(!isolated&&!test)audio.stop();
                if(loud)loud->disconnect();
            }else{
                resumeFollowing(now(),vec(mousePoint()),test||isolated?0:physicalButtons());
                syncMouse(!test&&!isolated);
            }
            checkAudio=nextKeys=watch.next=0;
            policy.waiting=false;
        }
        syncPointerStatus();
        notify(false);panel.redraw();nextFrame=0;
    }
    const wchar_t* pauseLabel()const{
        return presenting?L"结束演示":paused?L"继续跟随":config.ruleMode==2?L"临时显示":L"暂停跟随";
    }
    const wchar_t* reason()const{
        return paused?L"手动暂停":presenting?L"手动演示":
               panel.rule.visible()?panel.rule.detail.c_str():L"默认偏好";
    }
    void updateContrast(){
        HIGHCONTRASTW contrast{sizeof(contrast)};
        panel.systemContrast=SystemParametersInfoW(SPI_GETHIGHCONTRAST,sizeof(contrast),&contrast,0)&&
                             (contrast.dwFlags&HCF_HIGHCONTRASTON);
        panel.redraw();
    }
    void applyPolicy(bool was){
        config.ruleMode=policy.mode;
        panel.autoHidden=!presenting&&!paused&&config.ruleMode==2;
        panel.presenting=presenting||panel.autoHidden;
        panel.rule=presenting||paused?RuleHint{}:policy.hint(config.precision);
        checkAudio=0;changed(false);updatePause(was);
    }
    void toggleRule(){
        if(!panel.rule.visible()||policy.active.mode<0||presenting||paused)return;
        bool was=suspended();
        policy.temporary=policy.temporary>=0?-1:policy.temporaryMode(config.precision);
        policy.evaluate(config.rules);applyPolicy(was);
    }
    void ruleChange(){
        bool was=suspended();
        watch={};policy.rulesChanged(config.rules);
        applyPolicy(was);queueWrite(now());
    }
    void setWorkMode(WorkMode next){
        bool was=suspended();
        presenting=next==WorkMode::Present;
        if(!presenting){
            if(policy.mode>=0){
                policy.temporary=int(next);
                policy.evaluate(config.rules);
            }else if(config.precision!=(next==WorkMode::Precision)){
                config.precision=next==WorkMode::Precision;queueWrite(now());
            }
        }
        applyPolicy(was);
    }
    void togglePause(){
        bool was=suspended();
        if(presenting)presenting=false;
        else if(!paused&&config.ruleMode==2){
            policy.temporary=config.precision?1:0;
            policy.evaluate(config.rules);
        }else paused=!paused;
        applyPolicy(was);
    }
    void showDaily(){
        if(!daily.window&&!CreateDialogParamW(module(),MAKEINTRESOURCEW(IDD_DAILY),ctrl,
                &Daily::dialog<App>,LPARAM(this))){
            MessageBoxW(ctrl,L"无法创建设置窗口，请重新启动墨爪。",APP_NAME,MB_OK|MB_ICONWARNING);return;
        }
        ShowWindow(daily.window,SW_SHOWNORMAL);
        SetForegroundWindow(daily.window);
    }
    void refreshCapture(){
        if(!pet.window||(!config.excludePet&&capture.state==PetCapture::Normal))return;
        capture.set(pet.window,config.excludePet);
        daily.sync(config,pauseLabel(),capture);
    }
    void setPetCapture(bool enabled){
        if(capture.set(pet.window,enabled)){
            config.excludePet=enabled;queueWrite(now());
        }
        // No input reset, pointer visibility change or animation restart.
        daily.sync(config,pauseLabel(),capture);
    }
    void changed(bool persist=true,bool restoring=false){
        if(persist)queueWrite(now());
        daily.sync(config,pauseLabel(),capture);
        if((!config.sound||config.precise())&&!isolated&&!test)audio.stop();
        if(!config.reactions()||!config.allows(keys.action))keys={};
        if(!config.reactions())shortcutKeys={};
        if(!config.pointerMode()){
            guard.request(false);mark.layer.hide();
            if(guard.data)guard.close();
        }
        syncPointerStatus(restoring);
        panel.redraw();notify(false);nextFrame=0;
    }
    void showMenu(){
        if(showingMenu)return;
        showingMenu=true;hideLayers();
        HMENU menu=CreatePopupMenu(),pets=CreatePopupMenu(),ratesMenu=CreatePopupMenu();
        auto checked=[](bool on){return on?MF_CHECKED:MF_UNCHECKED;};
        AppendMenuW(menu,MF_STRING,1,L"打开设置…");
        SetMenuDefaultItem(menu,1,FALSE);
        std::wstring pauseLabel=this->pauseLabel();
        if(pauseKey.key){pauseLabel+=L"\t";pauseLabel+=keyNames[pauseKey.key];}
        AppendMenuW(menu,MF_STRING,2,pauseLabel.c_str());
        AppendMenuW(menu,MF_SEPARATOR,0,nullptr);
        HMENU work=CreatePopupMenu();
        constexpr const wchar_t* names[]={L"日常　使用已保存的偏好",hasPetSounds?L"精细操作　系统指针、静音":L"精细操作　系统指针",L"演示　收起宠物和标记"};
        for(int i=0;i<3;++i)AppendMenuW(work,MF_STRING,10+i,names[i]);
        CheckMenuRadioItem(work,10,12,10+int(workMode()),MF_BYCOMMAND);
        std::wstring label=std::wstring(L"工作模式　")+workNames[int(workMode())];
        AppendMenuW(menu,MF_POPUP,(UINT_PTR)work,label.c_str());
        std::wstring why=RuleHint::menuText(std::wstring(L"当前状态　")+reason());
        AppendMenuW(menu,MF_STRING|MF_GRAYED,0,why.c_str());
        AppendMenuW(menu,MF_STRING,7,L"应用规则与辅助功能…");
        if(panel.rule.visible())AppendMenuW(menu,MF_STRING,8,panel.rule.action.c_str());
        for(int item=0;item<petCatalog.size();++item){
            Pet i=petCatalog[item];
            AppendMenuW(pets,MF_STRING|checked(i==config.pet),20+i,petNames[i]);
        }
        AppendMenuW(menu,MF_POPUP,(UINT_PTR)pets,L"选择宠物");
        for(int i=0;i<int(std::size(rates));i++){
            wchar_t str[64]{};swprintf(str,64,i?L"%d FPS":L"自动（约 %d Hz）",i?rates[i]:monitor.hz);
            AppendMenuW(ratesMenu,MF_STRING|checked(config.rate==rates[i]),40+i,str);
        }
        AppendMenuW(menu,MF_POPUP,(UINT_PTR)ratesMenu,L"帧率上限");
        if constexpr(hasPetSounds)
            AppendMenuW(menu,MF_STRING|checked(config.sound),3,
                        config.precise()||presenting?L"宠物音效（仅日常）":L"宠物音效");
        AppendMenuW(menu,MF_SEPARATOR,0,nullptr);
        AppendMenuW(menu,MF_STRING,5,panel.restore.action());
        AppendMenuW(menu,MF_STRING,6,L"帮助与隐私…");
        AppendMenuW(menu,MF_STRING,4,L"退出墨爪");
        POINT pt=mousePoint();SetForegroundWindow(ctrl);
        int cmd=TrackPopupMenuEx(menu,TPM_RIGHTBUTTON|TPM_RETURNCMD|TPM_NONOTIFY|TPM_BOTTOMALIGN,pt.x,pt.y,ctrl,nullptr);
        PostMessageW(ctrl,WM_NULL,0,0);DestroyMenu(menu);
        showingMenu=false;
        if(cmd==1)showPanel();
        else if(cmd==2)togglePause();
        else if(hasPetSounds&&cmd==3){config.sound=!config.sound;changed();}
        else if(cmd==4)running=false;
        else if(cmd==5)doPanel(Panel::RestoreArrow);
        else if(cmd==6){doPanel(Panel::Guide);showPanel();}
        else if(cmd==7)showDaily();
        else if(cmd==8)toggleRule();
        else if(cmd>=10&&cmd<=12)setWorkMode(WorkMode(cmd-10));
        else if(cmd>=20&&cmd<20+petCatalog.size())doPanel(Panel::Pet1+cmd-20);
        else if(cmd>=40&&cmd<40+int(std::size(rates))){config.rate=rates[cmd-40];changed();}
        motion.resume(now(),vec(mousePoint()));nextFrame=0;
    }
    void play(Clip clip){
        if(hasPetSounds&&config.sound&&!config.precise()&&!suspended()&&!isolated&&!test)audio.play(config.pet,clip);
    }
    template<class Cursor>
    void restoreArrow(Cursor& emergency){
        config.mode=0;
        guard.failed=!guard.recover(emergency);
        // changed() also shuts down a live helper. Publish the result only
        // after its final acknowledgement and any emergency recovery.
        changed(true,true);
    }
    void doPanel(int id){
        using P=Panel;
        if(id<=0)return;
        bool pref=false;
        if(id==P::Continue)id=P::Tab1;
        if(id==P::Guide||(id>=P::Tab1&&id<=P::Tab5)){
            panel.trial=0;panel.endTryOn(config.reduced);
            panel.tab=id==P::Guide?5:id-P::Tab1;panel.editingMarker=0;
            panel.focus=id==P::Guide?P::Continue:(panel.focus==id?id:0);
            panel.last=now();
            panel.down=0;
            if(panel.tab==3)panel.game.reset(now());
            if(panel.keyPage())panel.startKey(panel.selectedKey);
            if(config.reduced)panel.playing=false;
        }
        else if(id>=P::Work1&&id<P::Work1+3)setWorkMode(WorkMode(id-P::Work1));
        else if(id>=P::Shortcut1&&id<P::Shortcut1+int(shortcuts.size()))panel.startKey(id-P::Shortcut1);
        else if(id>=P::KeyToggle1&&id<P::KeyToggle1+int(shortcuts.size())){
            config.disabledKeys^=1<<(id-P::KeyToggle1);pref=true;
        }
        else if(panel.editingMarker&&id>=P::MarkSize1&&id<P::MarkSize1+int(std::size(markerSizes))){
            (panel.editingMarker==2?config.paw:config.dot).size=id-P::MarkSize1;pref=true;
        }
        else if(panel.editingMarker&&id>=P::MarkColor1&&id<P::MarkColor1+int(std::size(markerColors))){
            (panel.editingMarker==2?config.paw:config.dot).color=id-P::MarkColor1;pref=true;
        }
        else if(id>=P::Play1&&id<P::Play1+Playground::count){
            panel.game.choose(id-P::Play1,now());
            auto clip=Playground::acts[id-P::Play1];
            if(clip==Call||clip==Purr)play(clip);
        }
        else if(id>=P::Pet1&&id<P::Pet1+petCatalog.size()){
            // Tray and accessibility picks can arrive during a try-on.
            // Keep the current animation and any unapplied palette intact.
            if(config.pet!=LocalPet)config.lastBuiltin=releasePet(config.pet);
            config.pet=id-P::Pet1;pref=config.pet!=LocalPet;
            if(panel.outfit.active())panel.outfit.model=config.pet;
            else panel.startClip(Walk);
            if(config.reduced)panel.playing=false;
            if(!pref)changed(false);
        }
        else if(id>=P::Mode1&&id<P::Mode1+pointerModes){
            config.mode=id-P::Mode1;pref=true;
            guard.retry();
        }
        else if(id>=P::Eyes1&&id<P::Eyes1+int(std::size(irises))){config.iris=id-P::Eyes1;pref=true;}
        else if(id>=P::Clip1&&id<P::Clip1+ClipCount){
            auto clip=Clip(id-P::Clip1);panel.startClip(clip);
            if(clip==Call||clip==Purr)play(clip);
        }
        else if(id>=P::Dir1&&id<P::Dir1+8)panel.angle=float(id-P::Dir1-3)*pi*.25f;
        else if(id>=P::Slow1&&id<P::Slow1+3)panel.speed=.25f*float(1<<(id-P::Slow1));
        else if(id>=P::Rate1&&id<P::Rate1+8){config.rate=rates[id-P::Rate1];pref=true;}
        else if(id>=P::Rest1&&id<P::Rest1+int(std::size(sleeps))){config.rest=sleeps[id-P::Rest1];pref=true;}
        else if(id>=P::Speed1&&id<P::Speed1+int(std::size(speedLimits))){config.maxSpeed=speedLimits[id-P::Speed1];pref=true;}
        else if(id>=P::Feel1&&id<P::Feel1+int(std::size(responseNames))){config.response=id-P::Feel1;pref=true;}
        else if(id>=P::Key1&&id<P::Key1+keyCount)pref=selectKey(id-P::Key1);
        else if(id==P::AlternateKey&&panel.hotkeyFailed){
            pref=selectKey(config.hotkey==1?2:1);
            if(pref)panel.focus=P::Continue;
        }
        else switch(id){
            case P::Slower:case P::Faster:config.adjustSpeed(id==P::Slower?-1:1);pref=true;break;
            case P::Pause:togglePause();break;
            case P::Rules:showDaily();break;
            case P::ToggleRule:toggleRule();break;
            case P::MailTry:
                if(panel.tab!=0)return;
                panel.outfit.start(config);panel.angle=-1.14f;
                panel.startClip(Walk);panel.focus=P::MailWalk;
                if(config.reduced)panel.playing=false;
                break;
            case P::ImportTheme:
                if(!panel.outfit.active()||isolated||test)return;
                hideLayers();editing=true;
                panel.outfit.palette.browse(panel.window);
                editing=false;motion.resume(now(),vec(mousePoint()));nextFrame=0;
                break;
            case P::DefaultTheme:
                if(panel.outfit.active())panel.outfit.palette.choose({});
                break;
            case P::MailApply:case P::MailOff:case P::MailBack:
                if(!panel.outfit.active())return;
                if(id==P::MailApply&&panel.outfit.palette.pending){
                    if(isolated||test)return;
                    if(panel.saveReadOnly||!panel.outfit.palette.apply(config.theme,ThemePreview::path(true))){
                        MessageBoxW(panel.window,L"保存配色失败。请检查设置目录权限后重试，原配色已保留。",APP_NAME,MB_ICONWARNING);
                        return;
                    }
                    changed(false);
                }
                if(id!=P::MailBack&&config.mail!=(id==P::MailApply)){
                    config.mail=id==P::MailApply;pref=true;
                }
                panel.endTryOn(config.reduced);
                break;
            case P::MailPrev:case P::MailNext:
                if(!panel.outfit.active())return;
                panel.outfit.cycle(id==P::MailPrev?-1:1);
                panel.focus=id;
                break;
            case P::MailWalk:case P::MailSit:case P::MailCopy:case P::MailPaste:
                if(!panel.outfit.active())return;
                static_assert(shortcuts[0].action==Shortcut::Copy&&shortcuts[1].action==Shortcut::Paste);
                panel.outfit.reaction=id==P::MailCopy?0:id==P::MailPaste?1:-1;
                if(panel.outfit.reaction>=0){
                    panel.keySeconds=0;panel.last=now();panel.playing=true;
                }else panel.startClip(id==P::MailWalk?Walk:Sit);
                if(config.reduced)panel.playing=false;
                break;
            case P::TryDot:case P::TryPaw:
                doPanel(P::Tab4);panel.trial=id==P::TryDot?1:2;
                panel.focus=P::Guide;break;
            case P::ApplyTrial:
                if(!panel.trial||panel.tab!=3)return;
                config.mode=panel.trial;
                panel.trial=panel.focus=0;
                guard.retry();pref=true;break;
            case P::RestoreArrow:{
                Magnifier emergency;restoreArrow(emergency);break;
            }
            case P::Privacy:case P::Report:case P::License:case P::Credits:case P::Feedback:{
                if(isolated||test)return;
                hideLayers();editing=true;
                if(id==P::Privacy)MessageBoxW(panel.window,privacy,L"墨爪 · 隐私与兼容性",MB_OK);
                else if(id==P::Report)exportReport(panel.window,stats.report(monitor.hz,monitor.dpi,config.rate));
                else if(id==P::Feedback)ShellExecuteW(panel.window,L"open",L"https://github.com/JavaZeroo/InkPaw/issues",nullptr,nullptr,SW_SHOWNORMAL);
                else MessageBoxW(panel.window,noticeText(id==P::License?201:202).c_str(),
                                 id==P::License?L"墨爪 · 开源许可":L"墨爪 · 致谢",MB_OK);
                editing=false;motion.resume(now(),vec(mousePoint()));nextFrame=0;
                break;
            }
            case P::MarkerEdit:
                panel.editingMarker=config.mode==2?2:1;
                if(panel.focus)panel.focus=P::MarkerDone;
                break;
            case P::MarkerDone:
                panel.editingMarker=0;
                if(panel.focus)panel.focus=P::MarkerEdit;
                break;
            case P::EditDot:case P::EditPaw:panel.editingMarker=id==P::EditPaw?2:1;break;
            case P::MarkerReset:(panel.editingMarker==2?config.paw:config.dot)=MarkerStyle{};pref=true;break;
            case P::FadeText:config.fadeText=!config.fadeText;pref=true;break;
            case P::SleepEyes:
                config.sleepLook=!config.sleepLook;
                if(panel.keyPage())panel.startKey(int(shortcuts.size())-1);
                pref=true;break;
            case P::Prev:panel.singleStep(-1);break;
            case P::Next:panel.singleStep(1);break;
            case P::Play:panel.playing=!panel.playing;panel.last=now();break;
            case P::Bones:panel.bones=!panel.bones;break;
            case P::Hide:hidePanel();return;
            case P::Exit:running=false;return;
            case P::Outline:config.outline=!config.outline;pref=true;break;
            case P::Shadow:config.shadow=!config.shadow;pref=true;break;
            case P::AvoidText:config.avoidText=!config.avoidText;writing.reset();pref=true;break;
            case P::KeyFx:config.keyFx=!config.keyFx;pref=true;break;
            case P::Sounds:
                if constexpr(hasPetSounds){config.sound=!config.sound;pref=true;}
                break;
            case P::ShakeIt:config.shake=!config.shake;pref=true;break;
            case P::RollIt:config.roll=!config.roll;pref=true;break;
            case P::VolumeIt:config.volume=!config.volume;checkAudio=0;pref=true;break;
            case P::Reset:{
                bool was=suspended();auto installed=config.theme;
                config=Settings::firstUse();config.theme=installed;policy={};watch={};
                refreshCapture();
                guard.retry();
                if(daily.window)daily.list(config.rules);
                bindKey();applyPolicy(was);pref=true;break;
            }
            default:break;
        }
        if(pref)changed();
        panel.redraw();uiDue=0;
    }
    void slide(int id,V pt){
        using P=Panel;
        if(id==P::Timeline){
            panel.playing=false;
            int n=panel.frameCount();
            float u=sat((pt.x-33.f)/218.f);
            panel.playhead()=panel.duration()*(rnd(u*(n-1))+.001f)/n;
            panel.redraw();
        }else if(id==P::Size){
            int v=sizes[std::clamp(rnd((pt.x-389)/37),0,7)];
            if(config.size!=v){config.size=v;changed();}
        }
    }
    LRESULT panelMessage(HWND w,UINT msg,WPARAM wp,LPARAM lp){
        switch(msg){
        case WM_GETOBJECT:
            if(LONG(lp)==LONG(OBJID_CLIENT))return panel.accessible(wp);
            break;
        case Panel::Invoke:
            if(panel.isOpen()&&panel.findHit(int(wp)))doPanel(int(wp));
            return 0;
        case WM_CLOSE:hidePanel();return 0;
        case WM_SYSCOMMAND:
            if((wp&0xfff0)==SC_MINIMIZE){hidePanel();return 0;}
            if((wp&0xfff0)==SC_MOVE){hideLayers();editing=true;}
            break;
        case WM_ENTERSIZEMOVE:case WM_ENTERMENULOOP:hideLayers();editing=true;return 0;
        case WM_EXITSIZEMOVE:case WM_EXITMENULOOP:editing=false;nextFrame=0;return 0;
        case WM_ERASEBKGND:return TRUE;
        case WM_PAINT:{
            PAINTSTRUCT ps{};HDC dc=BeginPaint(w,&ps);panel.paint(dc,config,suspended(),ps.rcPaint);
            EndPaint(w,&ps);return 0;
        }
        case WM_DPICHANGED:{
            if(!panel.window)break;
            RECT* rc=reinterpret_cast<RECT*>(lp);
            Monitor screen;screen.update({(rc->left+rc->right)/2,(rc->top+rc->bottom)/2});
            panel.setup(w,screen,{rc->left,rc->top},true);panel.redraw();return 0;
        }
        case WM_SETCURSOR:{
            if(LOWORD(lp)==HTCLIENT){
                POINT pt=mousePoint();ScreenToClient(w,&pt);
                int id=panel.at(vec(pt)/panel.dpi);
                if(id==Panel::Field)SetCursor(panel.previewConfig(config).pointerMode()?nullptr:arrow);
                else SetCursor(id?hand:arrow);
                return TRUE;
            }
            break;
        }
        case WM_MOUSEMOVE:{
            if(!panel.trackMouse){
                TRACKMOUSEEVENT tr{sizeof(tr),TME_LEAVE,w,0};
                panel.trackMouse=TrackMouseEvent(&tr);
            }
            V pt=panel.xy(lp);int h=panel.at(pt);
            if(panel.tab==3){
                int old=panel.game.selected;
                panel.game.move(pt);
                if(panel.game.selected!=old)panel.redraw();
            }
            if(h!=panel.hover){panel.hover=h;panel.redraw();}
            if(panel.down)slide(panel.down,pt);
            break;
        }
        case WM_MOUSELEAVE:
            panel.trackMouse=false;panel.hover=0;panel.game.over=false;panel.game.pointKnown=false;
            panel.redraw();return 0;
        case WM_MOUSEWHEEL:case WM_MOUSEHWHEEL:{
            POINT pos{GET_X_LPARAM(lp),GET_Y_LPARAM(lp)};ScreenToClient(w,&pos);
            if(panel.tab==3&&panel.game.inside(vec(pos)/panel.dpi)){
                panel.game.wheel(vec(pos)/panel.dpi,GET_WHEEL_DELTA_WPARAM(wp));
                panel.redraw();return 0;
            }
            break;
        }
        case WM_RBUTTONDOWN:case WM_MBUTTONDOWN:
            if(panel.tab==3&&panel.game.inside(panel.xy(lp))){
                SetCapture(w);panel.game.press(panel.xy(lp),msg==WM_RBUTTONDOWN?2:4);
                panel.redraw();return 0;
            }
            break;
        case WM_RBUTTONUP:case WM_MBUTTONUP:
            if(panel.tab==3){
                panel.game.release(msg==WM_RBUTTONUP?2:4,panel.xy(lp));
                if(!panel.game.engine.buttons&&GetCapture()==w)ReleaseCapture();
                return 0;
            }
            break;
        case WM_LBUTTONDOWN:{
            V pt=panel.xy(lp);panel.down=panel.at(pt);panel.focus=0;
            if(panel.down){SetCapture(w);slide(panel.down,pt);}
            if(panel.down==Panel::Field)panel.game.press(pt,1);
            panel.redraw();return 0;
        }
        case WM_LBUTTONUP:{
            V pt=panel.xy(lp);int id=panel.down;panel.down=0;
            if(id==Panel::Field)panel.game.release(1,pt);
            if(GetCapture()==w&&!panel.game.engine.buttons)ReleaseCapture();
            if(id!=Panel::Field&&panel.at(pt)==id&&id!=Panel::Size&&id!=Panel::Timeline)doPanel(id);
            panel.redraw();return 0;
        }
        case WM_CAPTURECHANGED:
            panel.down=0;
            if(panel.tab==3){panel.game.engine.buttons=0;panel.game.engine.isDrag=false;panel.game.holding=false;}
            return 0;
        case WM_KEYDOWN:
            if(wp==VK_F1){doPanel(Panel::Guide);return 0;}
            if(wp==VK_ESCAPE){
                if(panel.tab==3&&panel.game.popup){panel.game.popup=false;panel.redraw();}
                else if(panel.trial)doPanel(Panel::Guide);
                else if(panel.outfit.active())doPanel(Panel::MailBack);
                else if(panel.editingMarker)doPanel(Panel::MarkerDone);
                else hidePanel();
                return 0;
            }
            if(wp==VK_TAB){panel.moveFocus(GetKeyState(VK_SHIFT)<0?-1:1);return 0;}
            if(wp==VK_RETURN||wp==VK_SPACE){
                // No implicit Enter action. Holding a key must not toggle a button repeatedly.
                if(!(lp&(LPARAM(1)<<30))&&GetKeyState(VK_SHIFT)>=0&&GetKeyState(VK_CONTROL)>=0){
                    if(panel.focus)doPanel(panel.focus);
                    else if(wp==VK_SPACE&&panel.tab!=3)doPanel(Panel::Play);
                }
                return 0;
            }
            if(wp==VK_LEFT||wp==VK_RIGHT){
                int dir=wp==VK_LEFT?-1:1;
                if(panel.outfit.active()&&panel.focus!=Panel::Timeline&&
                   panel.focus!=Panel::Prev&&panel.focus!=Panel::Next&&panel.focus!=Panel::Play){
                    if(!(lp&(LPARAM(1)<<30)))doPanel(dir<0?Panel::MailPrev:Panel::MailNext);
                }else if(panel.focus==Panel::Size){
                    int i=int(std::find(std::begin(sizes),std::end(sizes),config.size)-sizes);
                    config.size=sizes[std::clamp(i+dir,0,7)];changed();
                }else doPanel(dir<0?Panel::Prev:Panel::Next);
                return 0;
            }
            if(wp>='1'&&wp<='5'&&GetKeyState(VK_CONTROL)>=0){doPanel(Panel::Tab1+int(wp-'1'));return 0;}
            break;
        }
        return DefWindowProcW(w,msg,wp,lp);
    }
    bool inPanel(POINT pt)const{
        if(daily.window&&IsWindowVisible(daily.window)){
            RECT r{};
            if(GetWindowRect(daily.window,&r)&&PtInRect(&r,pt)&&
               GetAncestor(WindowFromPoint(pt),GA_ROOT)==daily.window)return true;
        }
        if(!panel.isOpen())return false;
        RECT win{};
        if(!GetWindowRect(panel.window,&win)||!PtInRect(&win,pt))return false;
        return GetAncestor(WindowFromPoint(pt),GA_ROOT)==panel.window;
    }
    bool busyEditing(V at)const{
        return config.avoidText&&(editingButtons||space.protects(at)||writing.owns(point(at)));
    }
    const MSG* dispatchedInput=nullptr;
    InputStream input;
    bool retryPressDpi=false;
    void resolvePressDpi(){
        if(!retryPressDpi)return;
        retryPressDpi=false;
        // A display may have been unavailable during a mode change.
        // Retry once, only for the original position and before travel.
        if(motion.buttons&&!motion.isDrag){
            float dpi=monitor.pressDpi(point(motion.pressAt),false);
            if(dpi)motion.pressScale=dpi;
        }
    }
    // Raw input and polling must follow the same decision. A selection
    // that starts inside the editor keeps its ownership until button-up,
    // including an excursion just outside the field during auto-scroll.
    void mouseButton(double t,int bit,bool pressed,V at,bool expired=false){
        if(resumeHeld&bit){
            if(!pressed)resumeHeld&=~bit;
            return;
        }
        if(bool((motion.buttons|editingButtons)&bit)==pressed)return;
        bool click=bit==1&&!pressed&&!expired;
        bool inside=busyEditing(at);
        if(pressed&&inside)editingButtons|=bit;
        if(editingButtons&bit){
            writing.mouseAction(t,click,true);
            if(!pressed)editingButtons&=~bit;
            return;
        }
        float dpi=monitor.dpi;
        if(pressed&&!motion.buttons){
            float atPress=monitor.pressDpi(point(at),redisplay);
            retryPressDpi=atPress==0;
            if(atPress)dpi=atPress;
        }else resolvePressDpi();
        if(expired)motion.releaseTap(t);
        writing.mouseAction(t,click&&!motion.isDrag&&!motion.releaseMoved(at),inside);
        PointerInput{t,at}.edge(motion,bit,pressed,dpi);
    }
    void wheel(double t,float delta,V at){
        bool inside=busyEditing(at);
        writing.mouseAction(t,false,inside);
        motion.allowRoll=config.roll&&config.playful();
        PointerInput{t,at}.wheel(motion,delta,inside);
    }
    bool beforeResume(ULONGLONG tick,DWORD stamp)const{
        LONG delay=LONG(DWORD(tick)-stamp);
        return delay>0&&ULONGLONG(delay)>tick-rawSince;
    }
    void rawInput(HRAWINPUT h){
        if(!raw||suspended()||showingMenu||editing)return;
        const MSG* msg=dispatchedInput;
        if(msg&&HRAWINPUT(msg->lParam)!=h)msg=nullptr;
        // RIDEV_REMOVE does not retract reports already in the queue.
        ULONGLONG tick=GetTickCount64();
        if(msg&&beforeResume(tick,msg->time))return;
        RAWINPUT input{};
        UINT bytes=sizeof(input);
        auto n=GetRawInputData(h,RID_INPUT,&input,&bytes,sizeof(RAWINPUTHEADER));
        if(n==UINT(-1)||input.header.dwType!=RIM_TYPEMOUSE)return;
        const auto& m=input.data.mouse;
        WORD f=m.usButtonFlags;
        if(!f&&!m.lLastX&&!m.lLastY&&!(m.usFlags&MOUSE_MOVE_ABSOLUTE))return;
        double t=now();
        if(!motion.lively(t)||(f&(RI_MOUSE_LEFT_BUTTON_DOWN|RI_MOUSE_RIGHT_BUTTON_DOWN|RI_MOUSE_MIDDLE_BUTTON_DOWN)))nextFrame=0;
        if(!f&&(!motion.buttons||motion.isDrag))return;
        // MSG.pt and MSG.time describe this specific queued edge. Using
        // the live cursor for every message loses a short drag or merges
        // both presses of a double click after a stalled frame.
        POINT pt=msg?msg->pt:mousePoint();
        if(inPanel(pt)||(panel.isOpen()&&GetCapture()==panel.window))return;
        mousePacket(t,DWORD(tick),msg?msg->time:DWORD(tick),pt,f,static_cast<SHORT>(m.usButtonData));
    }
    void mousePacket(double arrival,DWORD tick,DWORD stamp,POINT pt,WORD f,SHORT delta){
        input.dispatch(arrival,motion.t0,tick,stamp,vec(pt),f,delta,
            [&](PointerInput e){
                if(motion.buttons&&!motion.isDrag)resolvePressDpi();
                e.travel(motion);
            },
            [&](PointerInput e,int bit,bool down,bool expired){mouseButton(e.time,bit,down,e.at,expired);},
            [&](PointerInput e,float amount){wheel(e.time,amount,e.at);});
    }
    template<class HasPending>
    void pollButtons(double t,V at,int observed,HasPending hasPending){
        InputStream::reconcile(motion,editingButtons|resumeHeld,observed,hasPending,
            [&](int bit,bool pressed){mouseButton(t,bit,pressed,at);});
    }
    void pollButtons(double t,V at,int observed){
        pollButtons(t,at,observed,[this](){
            MSG queued{};
            return raw&&PeekMessageW(&queued,ctrl,WM_INPUT,WM_INPUT,PM_NOREMOVE);
        });
    }
    LRESULT mainMessage(HWND w,UINT msg,WPARAM wp,LPARAM lp){
        if(taskbar&&msg==taskbar){
            hideLayers();notify(true);topDue=nextFrame=0;
            if(!notified&&!blocked)showPanel();
            return 0;
        }
        switch(msg){
        case WM_INPUT:rawInput((HRAWINPUT)lp);break;
        case WM_REOPEN:
            showPanel();
            return 0;
        case WM_HOTKEY:if(wp==WPARAM(pauseKey.id)&&(pauseKey.key||test||isolated))togglePause();return 0;
        case WM_VOLUME_EVENT:
            if(config.volume&&config.playful()&&!suspended()){
                motion.voice(now());
                if(wp)motion.wantSound=false;
                nextFrame=0;
            }
            return 0;
        case WM_TRAY:{
            auto code=LOWORD(lp);
            if(code==NIN_SELECT||code==NIN_KEYSELECT||code==WM_LBUTTONUP)showPanel();
            if(code==WM_CONTEXTMENU||code==WM_RBUTTONUP)showMenu();
            return 0;
        }
        case WM_DEVICECHANGE:checkAudio=now()+.8;return 0;
        case WM_DISPLAYCHANGE:case WM_DWMCOMPOSITIONCHANGED:
            refreshCapture();updateContrast();redisplay=true;nextFrame=0;break;
        case WM_SETTINGCHANGE:updateContrast();redisplay=true;nextFrame=0;break;
        case WM_WTSSESSION_CHANGE:
            if(wp==WTS_SESSION_LOCK||wp==WTS_SESSION_UNLOCK)systemPause(Locked,wp==WTS_SESSION_LOCK);
            if(wp==WTS_CONSOLE_DISCONNECT||wp==WTS_REMOTE_DISCONNECT)systemPause(Disconnected,true);
            if(wp==WTS_CONSOLE_CONNECT||wp==WTS_REMOTE_CONNECT)systemPause(Disconnected,false);
            return 0;
        case WM_POWERBROADCAST:
            if(wp==PBT_POWERSETTINGCHANGE&&lp){
                auto* change=reinterpret_cast<const POWERBROADCAST_SETTING*>(lp);
                if(change->PowerSetting==GUID_SESSION_DISPLAY_STATUS&&change->DataLength==sizeof(DWORD)){
                    DWORD state;
                    std::memcpy(&state,change->Data,sizeof(state));
                    if(state<=PowerMonitorDim)systemPause(DisplayOff,state==PowerMonitorOff);
                }
            }else if(wp==PBT_APMSUSPEND)systemPause(Sleeping,true);
            else if(wp==PBT_APMRESUMEAUTOMATIC||wp==PBT_APMRESUMESUSPEND)systemPause(Sleeping,false);
            return TRUE;
        case WM_QUERYENDSESSION:systemPause(Ending,true);return TRUE;
        case WM_ENDSESSION:if(wp)running=false;else systemPause(Ending,false);return 0;
        case WM_CLOSE:case WM_QUIT_INK:hideLayers();running=false;return 0;
        }
        return DefWindowProcW(w,msg,wp,lp);
    }
    // Game, text and resize cursors stay under control of the owning application.
    bool paintPet(V center,float size,const Pose& pose,float renderScale=1){
        const float unit=size/56.f;
        // Keep a fixed buffer even during a run. The extended cat tail
        // can reach just beyond 56 units when it swings through a turn.
        int half=int(std::ceil((isCat(config.pet)?57.f:56.f)*unit))+5;
        int up=int(std::ceil(70*unit))+4,below=int(std::ceil(58*unit+15*bodyScale.dpi.reserve))+4;
        if(!pet.frame.resize(2*half,up+below))return false;
        POINT xy=point(center);xy.x-=half;xy.y-=up;
        artist.paint(pet.frame.pixels,pet.frame.width,pet.frame.height,size*renderScale,center-vec(xy),pose,config.style(),true,true);
        BYTE alpha=petAlpha(motion.t0,xy,pose);
        if(returnAt>=0){
            float fade=sat(float((motion.t0-returnAt)/.14));
            if(fade>=1||config.reduced)returnAt=-1;
            else {alpha=BYTE(rnd(alpha*sm(0,1,fade)));frameState=FrameStats::Active;activeHz=monitor.target(config.rate);}
        }
        if(opacity.moving()){frameState=FrameStats::Active;activeHz=monitor.target(config.rate);}
        return pet.present(xy,alpha);
    }
    BYTE petAlpha(double t,POINT origin,const Pose& pose){
        const RECT& band=writing.s.line;
        bool blocked=config.avoidText&&config.fadeText&&space.away()&&
                     PetOpacity::covers(band,origin,pet.frame.pixels,pet.frame.width,pet.frame.height,opacity.obscured);
        bool precise=config.precise()&&(pose.gripping||editingButtons||cursor.shape==cross||
                     (motion.buttons&&t-motion.clicked>.095));
        return opacity.update(t,blocked,precise);
    }
    void react(Shortcut action,double t,bool preview){
        if(suspended()||!config.reactions()||!config.allows(action))return;
        if(preview){
            for(unsigned i=0;i<shortcuts.size();++i)if(shortcuts[i].action==action){
                panel.startKey(int(i));panel.redraw();uiDue=0;break;
            }
        }else{
            float yaw=space.away()?space.lastShown.yaw:motion.facingNow();
            keys.play(action,t,std::sin(yaw),config.sleepLook&&motion.previousRest.sleep>.5f);
            nextFrame=0;
        }
    }
    void checkShortcuts(double t){
        // Check only the down bit. Never register an editing shortcut,
        // inject a command or consume the original application's input.
        bool preview=panel.keyPage()&&panel.isOpen()&&panel.window==GetForegroundWindow();
        if(showingMenu||(!pet.visible&&!preview)){
            shortcutKeys={};nextKeys=t+.035;
            return;
        }
        auto down=[](int key){return (GetAsyncKeyState(key)&0x8000)!=0;};
        bool ctrl=down(VK_CONTROL);
        bool excluded=ctrl&&(down(VK_MENU)||down(VK_LWIN)||down(VK_RWIN));
        Shortcut action=shortcutKeys.update(ctrl,ctrl&&down(VK_SHIFT),excluded,down,config.disabledKeys);
        react(action,t,preview);
        // Even a sleeping pet should notice a short chord. Keep the
        // animation itself at its low idle rate until an actual press.
        nextKeys=t+(ctrl?.006:.016);
    }
    void graphics(double t){
        // A restore can finish asynchronously while the pointer is inside
        // settings or the pet is hidden. Check before renderFrame exits early.
        if(guard.data&&!guard.data->wantHidden&&guard.data->actual!=CursorState::Visible)
            guard.request(false);
        const CursorSample sample=CursorSample::read();
        const bool exclusive=cursor.needsCheck(t,sample)&&
            (!space.away()||writing.s.owner!=GetForegroundWindow())&&exclusivePointer(sample.at);
        renderFrame(t,sample,exclusive);
        syncPointerStatus();
    }
    void resumeFromEditor(double t,V at,V& center,Pose& pose){
        // The virtual pointer path may have moved a long way during a
        // selection. Launch a new approach from the actual visible body,
        // retaining the planted feet and any click or wheel reaction.
        const Pose& last=space.origin;
        space.routed=true;
        center=follow.steps.previous;
        motion.angle=pose.yaw=std::remainder(last.yaw+last.spin-pose.spin,tau);
        motion.resetAim(at);motion.holdHeading();
        motion.gaze.seed(last.gaze);pose.gaze=last.gaze;
        motion.previousRest.remember(last);
        motion.sit=pose.sit=last.sit;
        pose.down=last.down;pose.sleep=last.sleep;pose.settle=last.settle;
        motion.quickWake(t);
        follow.started=false;follow.rate={};
        follow.pursuit.center=center;
        follow.pursuit.velocity=follow.pursuit.targetVelocity={};
        follow.pursuit.behind=true;
        pose.step=last.step;pose.run=last.run;pose.phase=last.phase;
    }
    // Live input, the offscreen renderer and regression tests use the same
    // final path. Nothing may move the rendered body after foot placement.
    V advancePet(double t,V at,float size,float& zoom,bool loading,RECT zone,Pose& pose){
        resolvePressDpi();
        const float requested=size;
        Monitor body=monitor;
        float logical=size/monitor.dpi;
        if(size>=432.f)logical=std::max(logical,float(config.size));
        bodyScale.sample(t,monitor,at,follow.steps.previous,follow.steps.last>=0,logical);
        body.dpi=bodyScale.dpi.value;
        size=bodyScale.pixels.value;
        motion.allowShake=config.shake&&config.playful();
        motion.rest=float(config.rest);motion.response=config.response;
        motion.precise=config.precise()||config.mode==3||menuZoom.inside;
        bool staying=busyEditing(at)&&space.away();
        bool forceRecall=!config.avoidText||(menuZoom.inside&&!staying)||writing.departed;
        staying=staying&&!forceRecall;
        V path=staying?space.anchor:at;
        pose=follow.sample(motion,t,path,body.dpi,loading&&!staying,size*zoom/body.dpi,config.maxSpeed);
        if(motion.wantSound){play(motion.sound);motion.wantSound=false;}
        int limit=monitor.target(config.rate);
        frameState=motion.lively(t)?FrameStats::Active:pose.sleep>.96f?FrameStats::Asleep:FrameStats::Resting;
        if(!staying)space.prepareAction(t,pose,motion);
        V center=follow.next(t,path,pose,body,size*zoom,Pet(config.pet),false);
        bool resume=motion.buttons||t-motion.clicked<.095||t-motion.lastScroll<.12;
        if(space.stage==TextSpace::Following&&!forceRecall&&!resume&&usableField(zone)&&
           writing.s.targets.contains(zone,point(at))&&!TextSpace::overlaps(center,size,zone))
            space.keepClear(at,center,zone,pose);
        bool wasAway=space.away();
        center=space.place(t,at,center,size,body.dpi,monitor.work,zone,resume,pose,motion,forceRecall,
                           editingButtons!=0,writing.s.targets);
        if(wasAway&&space.stage==TextSpace::Returning&&follow.steps.last>=0)
            resumeFromEditor(t,at,center,pose);
        // Keep reactions at the actual pet position, including during text
        // avoidance. They must never initiate a recall or change the grip.
        if(config.reactions()&&keys.active(t)){
            pose.keys=keys.frame(t);
            if(keys.animating(t))frameState=FrameStats::Active;
        }
        if(sleepLook.apply(pose,t,keys,config.reactions()&&config.sleepLook))frameState=FrameStats::Active;
        center=follow.finish(t,center,at,pose,body,size*space.renderScale*zoom,Pet(config.pet),!space.away());
        if(follow.between&&space.away())motion.lastInput=t;
        if(space.moving()||menuZoom.moving()||bodyScale.moving()||follow.pursuit.behind||follow.between)
            frameState=FrameStats::Active;
        activeHz=frameState==FrameStats::Active?limit:std::min(limit,frameState==FrameStats::Asleep?18:32);
        cue.update(t,config.pointerMode(),motion,at,follow.pursuit.tip,size,editingButtons!=0);
        zoom*=size/requested;
        return center;
    }
    template<class Present>
    bool displayChanged(const Monitor& previous,Present present){
        redisplay=false;
        bodyScale.checkLayout(monitor,present);
        panel.refresh=monitor.hz;
        if(panel.isOpen())panel.redraw();
        if(previous.which==monitor.which&&previous.dpi==monitor.dpi&&
           EqualRect(&previous.work,&monitor.work)&&EqualRect(&previous.screen,&monitor.screen))return false;
        // The pet must walk back from its last pose. Drop the old editor's
        // hit area before polling buttons, without resetting the stride.
        menuZoom.pollAt=0;writing.reset();
        space.reserved={};space.targets={};
        return space.away();
    }
    void renderFrame(double t,const CursorSample& sample,bool exclusive){
        if(!cursor.update(t,sample,exclusive)){
            if(pet.visible||mark.layer.visible)hideLayers();
            activeHz=25;return;
        }
        POINT point=sample.at;
        Monitor previous=monitor;
        bool leaveEditor=monitor.update(point,redisplay)&&displayChanged(previous,Monitor::present);
        if(showingMenu||editing||inPanel(point)||(panel.isOpen()&&GetCapture()==panel.window)){
            if(pet.visible||mark.layer.visible)hideLayers();
            motion.resume(t,vec(point));activeHz=30;return;
        }
        V at=vec(point);
        pollButtons(t,at,physicalButtons());
        bool loading=(cursor.shape==wait||cursor.shape==busy)&&
                     (sample.shown()||t-cursor.missing<.15);
        float size=std::min(432.f,config.size*monitor.dpi);
        bool staying=busyEditing(at)&&space.away();
        float zoom=test?1.f:menuZoom.sample(t,point,size/monitor.dpi,staying);
        RECT zone{};
        if(config.avoidText&&!test&&(!menuZoom.inside||staying))
            zone=writing.check(t,point,cursor.shape,sample.shown(),(motion.buttons|editingButtons)!=0,monitor,size,panel.window,editingButtons!=0);
        // Writing::check clears its per-frame departure flag at entry.
        if(leaveEditor)writing.departed=true;
        Pose pose;
        V center=advancePet(t,at,size,zoom,loading,zone,pose);
        // Reserve the larger surface once, not a new DIB on every spring tick.
        float buffer=bodyScale.pixels.reserve;
        if(!paintPet(center,buffer,pose,space.renderScale*zoom*(size/buffer))){hideLayers();return;}
        bool ordinary=cursor.shape==arrow||cursor.shape==hand||loading;
        bool custom=!isolated&&config.pointerMode()&&!guard.failed&&ordinary;
        if(config.mode==3&&(space.away()||returnAt>=0))custom=false;
        int marker=cue.mode;
        if(!custom){
            guard.request(false);
            bool ping=!isolated&&config.playful()&&ordinary&&cue.pulse>0&&!space.away()&&!editingButtons;
            if(guard.restorePending){
                if(!mark.draw(point,1,monitor.dpi,false,1,0))mark.layer.hide();
            }else if(!ping||!mark.draw(point,0,monitor.dpi,false,1,cue.pulse))mark.layer.hide();
        }else if((marker&&!mark.draw(point,marker,monitor.dpi,cue.down,cue.alpha,cue.pulse,config.marker(marker)))||!guard.request(true)){
            guard.request(false);mark.layer.hide();
        }else if(!marker)mark.layer.hide();
        if(t>topDue){
            // Keep the two transparent windows in order without swapping them
            // periodically when the marker is already above the pet.
            HWND front=mark.layer.visible?mark.layer.window:pet.window;
            if(GetWindow(front,GW_HWNDPREV)||
               (mark.layer.visible&&GetWindow(pet.window,GW_HWNDPREV)!=front)){
                pet.raise();mark.layer.raise();
            }
            topDue=t+1.35;
        }
        // Only a submitted primary stroke qualifies. In a queued pair the
        // visible wrist may still belong to the previous press.
        bool stroke=pose.fixedPress&&motion.strike==Left&&motion.taps.count==1&&
                    motion.clickResponse==Motion::Strike&&(pose.lift>0||pose.reach>0||pose.paw>0);
        double submitted=now();
        stats.push(submitted,submitted-t,monitor,config.rate,frameState,activeHz,stroke?motion.clicked:-1);
    }
    bool previewActive()const{
        return !blocked&&panel.isOpen()&&(panel.playing||panel.tab==3);
    }
    bool watchVolume()const{return loud&&!suspended()&&config.volume&&config.playful();}
    bool watchForeground()const{
        // Auto-hide must keep detecting when we leave the matched app.
        return !test&&!isolated&&!blocked&&!paused&&!presenting&&!showingMenu&&!editing&&config.rules.enabled();
    }
    bool watchShortcuts()const{return config.reactions()&&!suspended()&&!isolated&&!test;}
    FrameClock deadlines()const{
        FrameClock clock;
        clock.include(!suspended()&&!isolated,nextFrame);
        clock.include(watchForeground(),watch.next);
        clock.include(watchShortcuts(),nextKeys);
        clock.include(previewActive(),uiDue);
        clock.include(writeDue>0,writeDue);
        clock.include(watchVolume(),checkAudio);
        return clock;
    }
    void run(){
        Timer timer;
        while(running){
            MSG msg;
            int batch=0;
            while(batch++<128&&PeekMessageW(&msg,nullptr,0,0,PM_REMOVE)){
                if(msg.message==WM_QUIT){running=false;break;}
                if(daily.window&&IsDialogMessageW(daily.window,&msg))continue;
                if(msg.message==WM_INPUT&&msg.hwnd==ctrl)dispatchedInput=&msg;
                TranslateMessage(&msg);DispatchMessageW(&msg);
                dispatchedInput=nullptr;
                if(!running)break;
            }
            if(!running)break;
            double t=now();
            if(watchForeground()&&t>=watch.next){
                Foreground current;
                if(watch.read(t,current,!config.rules.items.empty())){
                    bool was=suspended();
                    if(policy.observe(t,current,config.rules))applyPolicy(was);
                }else policy.waiting=false;
            }
            if(writeDue>0&&t>=writeDue)deliverWriteAt(t,Settings::file(true));
            if(loud&&t>=checkAudio){
                bool lost=false;
                if(watchVolume())lost=!loud->connect(ctrl);
                else loud->disconnect();
                if(lost!=panel.volumeFailed){panel.volumeFailed=lost;panel.redraw();}
                checkAudio=t+(lost?4:12);
            }
            if(watchShortcuts()&&t>=nextKeys)checkShortcuts(t);
            if(!suspended()&&!isolated&&t>=nextFrame){
                graphics(t);
                FrameClock::advance(nextFrame,t,activeHz);
            }
            bool view=previewActive();
            if(view&&t>=uiDue){
                RECT area{0,rnd(57*panel.dpi),rnd(Panel::leftW*panel.dpi),rnd(409*panel.dpi)};
                if(panel.tab==3){
                    int prev=panel.game.liveClip();
                    panel.game.advance(t,panel.previewConfig(config));
                    if(panel.game.engine.wantSound){
                        play(panel.game.engine.sound);panel.game.engine.wantSound=false;
                    }
                    int current=panel.game.liveClip();
                    if(prev!=current)panel.redraw();
                    area={0,rnd(61*panel.dpi),rnd(Panel::W*panel.dpi),rnd((current>=0?445:384)*panel.dpi)};
                }else panel.advance(t);
                InvalidateRect(panel.window,&area,FALSE);
                UpdateWindow(panel.window);
                FrameClock::advance(uiDue,t,std::min(panel.tab==3?240:120,monitor.target(config.rate)));
            }
            if(!running)break;
            auto clock=deadlines();
            if(clock.scheduled)timer.restUntil(clock.wake);
            else timer.waitMessages();
        }
    }
};
inline LRESULT CALLBACK router(HWND hwnd,UINT msg,WPARAM wp,LPARAM lp){
    auto* app=reinterpret_cast<App*>(GetWindowLongPtrW(hwnd,GWLP_USERDATA));
    if(msg==WM_NCCREATE){
        app=static_cast<App*>(reinterpret_cast<CREATESTRUCTW*>(lp)->lpCreateParams);
        if(app)SetWindowLongPtrW(hwnd,GWLP_USERDATA,reinterpret_cast<LONG_PTR>(app));
    }
    if(!app)return DefWindowProcW(hwnd,msg,wp,lp);
    if(hwnd==app->ctrl||!app->ctrl)return app->mainMessage(hwnd,msg,wp,lp);
    return app->panelMessage(hwnd,msg,wp,lp);
}
} // namespace ink
