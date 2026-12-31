#include "../src/application.hpp"
#include <cstdio>
using namespace ink;
#define CHECK(v) do{if(!(v)){std::fprintf(stderr,"Check failed on line %d: %s, error %lu\n",__LINE__,#v,GetLastError());return 1;}}while(false)
#include "footwork.hpp"
#include "pursuit.hpp"
#include "gallop.hpp"
#include "traction.hpp"
#include "daily.hpp"
#include "input115.hpp"
#include "support115.hpp"
#include "input116.hpp"
#include "panel116.hpp"
#include "reliable116.hpp"
#include "rules116.hpp"
#include "backtap.hpp"
#include "held-route.hpp"
#include "slow-pull.hpp"
#include "transfer.hpp"
#include "continuity.hpp"
#include "interaction.hpp"
#include "workspace118.hpp"
#include "experience119.hpp"
static void pump(double seconds){
    double end=now()+seconds;
    while(now()<end){
        MSG msg;
        while(PeekMessageW(&msg,nullptr,0,0,PM_REMOVE)){
            TranslateMessage(&msg);DispatchMessageW(&msg);
        }
        ::Sleep(2);
    }
}
static int testCursorTracking(){
    int samples=0;
    for(int hz:{30,60,90,120,144,165,240,360,540}){
        CursorTrack track;
        HCURSOR arrow=LoadCursorW(nullptr,IDC_ARROW),beam=LoadCursorW(nullptr,IDC_IBEAM);
        CursorSample normal{{-20,350},arrow,CURSOR_SHOWING,true,true};
        auto hidden=normal;hidden.flags=0;
        CHECK(!track.update(0,hidden,false));
        CHECK(track.update(0,normal,false));
        for(int j=1;j<=10*hz;++j){
            auto sample=normal;
            if(j%hz==0)sample.shape=beam;
            else if(j%hz==hz/2)sample.shape=arrow;
            else if(j%3==0)sample.flags=0;
            else sample.shape=nullptr;
            CHECK(track.update(double(j)/hz,sample,false));
            CHECK(track.shape==(j%hz<hz/2&&j>=hz?beam:arrow));
            samples++;
        }
        CHECK(track.update(10.1,hidden,false));
        CHECK(track.needsCheck(10.5,hidden));
        CHECK(!track.update(10.5,hidden,true));
        CHECK(!track.update(10.51,hidden,false));
        CHECK(track.update(11,normal,false));
        hidden.at.x+=30;
        CHECK(track.update(11.01,hidden,false));
        CHECK(!track.update(11.25,hidden,false));
        CHECK(track.update(12,normal,false));
        hidden=normal;hidden.flags=CURSOR_SUPPRESSED;
        CHECK(!track.update(12.01,hidden,false));
        CHECK(track.update(13,normal,false));
        hidden=normal;hidden.queried=false;
        CHECK(track.update(13.02,hidden,false));
        CHECK(!track.update(13.20,hidden,false));
        CHECK(track.update(14,normal,false));
        hidden.located=false;
        CHECK(!track.update(14.01,hidden,false));
    }
    CHECK(markerFor(3,false)==0&&markerFor(3,true)==1);
    std::printf("PASS: %d cursor samples across 9 rates, hidden/text/arrow changes, touch, capture, loss and recovery\n",samples);
    return 0;
}
static int testKeyFrames(App& app,bool marker){
    const POINT point=mousePoint();
    CursorSample normal{point,app.arrow,CURSOR_SHOWING,true,true};
    app.config.mode=marker?1:0;
    app.panel.focus=0;app.panel.playing=true;
    double t=now();
    app.motion.start(t,vec(point));
    app.renderFrame(t,normal,false);
    CHECK(app.pet.visible&&app.follow.started);
    int count=0;
    for(int key:{VK_RETURN,VK_SHIFT,VK_SHIFT,VK_RETURN}){
        SendMessageW(app.panel.window,WM_KEYDOWN,key,1);
        auto s=normal;
        if(key==VK_RETURN)s.shape=nullptr;
        else s.flags=0;
        for(int j=0;j<36;++j){
            if(j%6==2)SendMessageW(app.panel.window,WM_KEYDOWN,key,0x40000001);
            app.redisplay=j==9;
            app.renderFrame(t+=1./120,s,false);
            CHECK(app.pet.visible&&IsWindowVisible(app.pet.window));
            CHECK(app.motion.t0==t&&app.follow.started&&app.cursor.shape==app.arrow);
            CHECK(app.panel.playing&&!app.paused);
            if(marker)CHECK(app.mark.layer.visible&&IsWindowVisible(app.mark.layer.window));
            count++;
        }
        SendMessageW(app.panel.window,WM_KEYUP,key,0xc0000001);
        app.renderFrame(t+=1./120,normal,false);
    }
    app.panel.focus=Panel::Play;
    // SendMessage doesn't update modifier state. Isolate this synthetic
    // Enter from any real modifier held during a long test run. This changes
    // only the test thread's input queue and never injects desktop keys.
    BYTE modifiers[256]{};
    modifiers[VK_SHIFT]=0x80;
    CHECK(SetKeyboardState(modifiers));
    SendMessageW(app.panel.window,WM_KEYDOWN,VK_RETURN,1);
    CHECK(app.panel.playing);
    modifiers[VK_SHIFT]=0;modifiers[VK_CONTROL]=0x80;
    CHECK(SetKeyboardState(modifiers));
    SendMessageW(app.panel.window,WM_KEYDOWN,VK_RETURN,1);
    CHECK(app.panel.playing);
    modifiers[VK_CONTROL]=0;
    CHECK(SetKeyboardState(modifiers));
    SendMessageW(app.panel.window,WM_KEYDOWN,VK_RETURN,1);
    CHECK(!app.panel.playing);
    SendMessageW(app.panel.window,WM_KEYDOWN,VK_RETURN,0x40000001);
    CHECK(!app.panel.playing);
    SendMessageW(app.panel.window,WM_KEYUP,VK_RETURN,0xc0000001);
    app.panel.focus=0;
    for(auto native:{IDC_IBEAM,IDC_SIZENS,IDC_SIZEWE,IDC_CROSS,IDC_NO}){
        auto s=normal;s.shape=LoadCursorW(nullptr,native);
        app.renderFrame(t+=1./60,s,false);
        CHECK(app.pet.visible&&!app.mark.layer.visible);
        if(marker)CHECK(app.guard.data&&!app.guard.data->wantHidden);
    }
    if(marker){
        for(int mode:{2,3,1}){
            app.config.mode=mode;
            app.renderFrame(t+=1./60,normal,false);
            CHECK(app.pet.visible&&app.guard.data&&app.guard.data->wantHidden);
            CHECK(app.mark.layer.visible==bool(app.cue.mode));
            CHECK(mode==3||app.cue.mode==markerFor(mode,app.motion.buttons!=0));
        }
    }
    auto suppressed=normal;suppressed.flags=CURSOR_SUPPRESSED;
    app.renderFrame(t+=1./60,suppressed,false);
    CHECK(!app.pet.visible&&!app.mark.layer.visible);
    if(marker)CHECK(app.guard.data&&!app.guard.data->wantHidden);
    app.guard.close();app.config.mode=0;
    std::printf("PASS: Enter/Shift and repeats, %d hidden-cursor frames with no pet gaps, native text and resize pointers\n",count);
    return 0;
}
static int testTextSpace(){
    ActivityClock a;
    CHECK(!a.sample(.0,100,false));
    CHECK(!a.sample(.1,114,true)&&!a.count);
    CHECK(a.sample(.2,120,false)&&a.count==1);
    CHECK(!a.sample(.3,120,false)&&a.count==1);
    CHECK(a.sample(.4,230,false)&&a.count==2);
    CHECK(a.sample(.5,310,false)&&a.count==3);
    CHECK(!a.sample(.7,330,true)&&!a.count);
    int count=0;
    for(int hz:{30,60,120,144,240,360,540}){
        for(float scale:{1.f,1.25f,1.5f,2.f}){
            for(float px:{40.f,68.f,84.f,132.f,208.f}){
                for(int layout=0;layout<8;layout++){
                    auto dx=[&](float v){return LONG(rnd((v-(layout%2?1440:0))*scale));};
                    auto dy=[&](float v){return LONG(rnd((v-90)*scale));};
                    RECT work{dx(0),dy(0),dx(1440),dy(900)};
                    float x=layout==3?82:layout==4?1370:690;
                    float y=layout==0?60:layout==1?847:layout==2?650:430;
                    POINT pt{dx(x),dy(y)};
                    V at=vec(pt);
                    FieldInfo field;
                    if(layout<6){
                        field.field={dx(std::max(0.f,x-384)),dy(y-48),
                                     dx(std::min(1440.f,x+384)),dy(y+48)};
                        field.edit=true;
                    }else if(layout==6){
                        field.field=work;
                        field.caret={pt.x,pt.y,pt.x+2,dy(y+20)};
                    }
                    float size=px*scale;
                    RECT box=protectedText(field,pt,work,scale,size);
                    Motion m;m.start(0,at);m.rest=6;
                    TextSpace desk;
                    V base=at+V{.31f*size,-.41f*size};
                    V last=base;
                    bool walking=false;
                    for(int i=0;i<=hz;++i){
                        double t=10.0+i/double(hz);
                        Pose p=m.update(t,at,scale,false,px);
                        if(!i)CHECK(p.sleep>.95f);
                        V here=desk.place(t,at,base,size,scale,work,box,false,p,m);
                        if(!i)CHECK((here-base).len()<.001f);
                        CHECK((here-last).len()<std::max(2.f,4450.f/hz));
                        if(p.step>.4f)walking=true;
                        last=here;
                    }
                    CHECK(walking&&desk.stage==TextSpace::Parked);
                    CHECK(desk.renderScale>=.25f&&desk.renderScale<=1.f);
                    if(px<=84)CHECK(desk.renderScale==1.f);
                    if(TextSpace::overlaps(last,size*desk.renderScale,box)){
                        std::printf("collision layout=%d scale=%.2f size=%.0f hz=%d center=(%.1f,%.1f) zone=[%ld %ld %ld %ld]\n",
                                    layout,scale,size,hz,last.x,last.y,box.left,box.top,box.right,box.bottom);
                        CHECK(false);
                    }
                    CHECK(last.x>=work.left&&last.x<work.right&&last.y>=work.top&&last.y<work.bottom);
                    Pose idle=m.update(45,at,scale,false,px);
                    V still=desk.place(45,at,base,size,scale,work,{},false,idle,m);
                    CHECK(idle.sleep>.96f&&desk.away()&&(still-last).len()<.1f);
                    CHECK(idle.gaze.amount>0&&idle.gaze.heading==RestGaze::bearing(desk.heading));
                    CHECK(idle.yaw==desk.heading&&m.gaze.pose.heading==idle.gaze.heading);
                    // A tiny sensor wobble must not recall the pet.
                    V jitter=desk.place(45.01,at+V{1,0},base,size,scale,work,box,false,idle,m);
                    CHECK((jitter-still).len()<.1f);
                    V pointer=at+V{8*scale,0},end=base+V{8*scale,0};
                    desk.place(45.02,pointer,end,size,scale,work,{},false,idle,m);
                    CHECK(desk.away());
                    pointer=at+V{44*scale,0};end=base+V{44*scale,0};
                    desk.place(45.06,pointer,end,size,scale,work,{},false,idle,m);
                    desk.place(45.29,pointer,end,size,scale,work,{},false,idle,m);
                    if(PtInRect(&box,point(pointer))){
                        CHECK(desk.stage==TextSpace::Parked);
                        desk.place(45.30,pointer,end,size,scale,work,{},true,idle,m);
                        CHECK(desk.stage==TextSpace::Parked);
                        desk.place(45.31,pointer,end,size,scale,work,{},false,idle,m,true);
                    }
                    CHECK(desk.stage==TextSpace::Returning);
                    V back=desk.place(45.65,pointer,end,size,scale,work,{},false,idle,m);
                    CHECK(desk.stage==TextSpace::Following&&desk.renderScale==1&&(back-end).len()<.001f);
                    count++;
                }
            }
        }
    }
    std::printf("PASS: %d typing layouts, including sleeping, multiline fields, screen edges, negative coordinates, IME space and smooth return\n",count);
    return 0;
}
static int testScreenEdges(){
    Monitor mon;mon.screen={-1600,-450,320,630};
    Artist artist;
    constexpr int w=160,h=156,cx=80,cy=85;
    std::vector<Color> buf(w*h);
    int checks=0;
    for(int pet=0;pet<PetCount;pet++)for(int clip=0;clip<ClipCount+int(shortcuts.size());clip++)
    for(int dir=0;dir<8;dir++)for(float u:{.02f,.055f,.10f,.25f,.414f,.51f,.57f,.677f,.81f,.86f,.91f,.98f}){
        Clip action=clip<ClipCount?Clip(clip):(dir%2?Sit:Idle);
        auto p=sample(action,lengths[action]*u,dir*tau/8);
        if(clip>=ClipCount)p.keys.current=ShortcutPlayer::sample(shortcuts[clip-ClipCount].action,
            u*ShortcutPlayer::duration,std::sin(p.yaw)<-.16f?-1.f:1.f);
        Follow follow{Follow::Enclosed};
        for(V at:{V{-1600,-450},V{319,629},V{319,-450},V{-1600,629}}){
            V c=follow.next(1.+checks/120.,at,p,mon,56,Pet(pet));
            // A wrist is aimed after the torso has been constrained to
            // the monitor. Check that final per-corner pose, effects included.
            artist.paint(buf.data(),w,h,56,{cx,cy},p,Style{Pet(pet)});
            RECT occupied{w,h,0,0};
            for(int y=0;y<h;y++)for(int x=0;x<w;x++)if(buf[y*w+x]>>24>32){
                occupied.left=std::min<LONG>(occupied.left,x);
                occupied.top=std::min<LONG>(occupied.top,y);
                occupied.bottom=std::max<LONG>(occupied.bottom,y+1);
                occupied.right=std::max<LONG>(occupied.right,x+1);
            }
            RECT visible=occupied;
            OffsetRect(&visible,rnd(c.x)-cx,rnd(c.y)-cy);
            if(visible.left<mon.screen.left||visible.top<mon.screen.top||
               visible.right>mon.screen.right||visible.bottom>mon.screen.bottom){
                printf("Cropped pet %d clip %d, dir %d at %.3f: [%ld %ld %ld %ld]\n",
                       pet,clip,dir,u,visible.left,visible.top,visible.right,visible.bottom);
                CHECK(false);
            }
            ++checks;
        }
    }
    printf("PASS: %d enclosed preview corner placements including tails, impact marks, gestures and shortcut props.\n",checks);
    return 0;
}
static int testReversal(){
    float worst=0;int n=0;
    for(int hz:{30,60,120,144,240,360,540})for(float size:{40.f,84.f,208.f})
    for(int response:{0,1,2})for(float dpi:{1.f,1.5f,2.f}){
        V start{650,539};Monitor mon;mon.dpi=dpi;mon.screen={-1200,-300,3200,2000};
        Motion m;Follow follow;m.start(0,start);m.response=response;m.button(0,1,true,start);
        for(int i=1;i<=3*hz;i++){
            double t=double(i)/hz;
            // This path is within reach at every size. Faster drags are
            // checked separately for a running chase and re-grasp.
            V at=start+V{220.f*std::sin(float(t)*3.7f),130.f*std::sin(float(t)*5.59f)}*(dpi*size/200.f);
            Pose p=follow.sample(m,t,at,dpi,false,size,autoFollow);
            V c=follow.next(t,at,p,mon,size*dpi,Ink);
            if(t>.47){
                Rig rig(p,Ink);
                V grab{};
                for(auto& leg:rig.feet)if(leg.front)grab=grab+rig.screen(leg.pad)*.5f;
                V contact=c+(grab+forward(p.yaw)*4)*(size*dpi/56);
                float error=(contact-at).len()/dpi;
                worst=std::max(worst,error);
                CHECK(p.drag>.999f&&error<.05f);
                ++n;
            }
        }
    }
    printf("PASS: %d changing drag directions with 3 response settings. Worst grip error %.4f px.\n",n,worst);
    return 0;
}
static int testMenuAndGrip(){
    CHECK(MenuZoom::isMenuClass(L"#32768"));
    CHECK(MenuZoom::isMenuClass(L"ComboLBox"));
    CHECK(!MenuZoom::isMenuClass(L"EDIT"));
    int seen=0;
    for(int hz:{30,60,120,144,240,360,540}){
        for(float size:{40.f,84.f,208.f}){
            MenuZoom menu;float z=1;
            for(int i=0;i<=hz;++i){
                float next=menu.advance(double(i)/hz,true,size);
                CHECK(next<=z&&next*size>=27.999f);z=next;++seen;
            }
            CHECK(menu.inside&&!menu.moving()&&std::abs(z-std::max(28/size,.5f))<.001f);
            for(int i=1;i<=hz;++i){
                float next=menu.advance(1+double(i)/hz,false,size);
                CHECK(next>=z&&next<=1);z=next;++seen;
            }
            CHECK(z==1&&!menu.inside);
        }
        Monitor mon;mon.screen={-1480,-100,560,1020};
        Follow chase;Motion m;m.start(0,{-400,420});
        V at{-400,420};
        for(int i=1;i<=hz;++i){
            at.x=-400.f+300.f*i/hz;double t=double(i)/hz;
            auto p=m.update(t,at,1,true,84);
            V center=chase.next(t,at,p,mon,84,Ink);
            if(i==hz)CHECK(p.load>.98f&&p.sit<.02f&&p.step>.98f&&center.x<at.x-48&&center.y<at.y-18);
        }
        m.button(1.,1,true,at);
        for(int i=1;i<=hz;++i){
            at.x=-100+200.f*i/hz;double t=1.+double(i)/hz;
            auto p=m.update(t,at,1,false,84);
            V center=chase.next(t,at,p,mon,84,Ink);
            if(i>hz/2){
                Rig r(p,Ink);
                V grab{};
                for(auto& l:r.feet)if(l.front)grab=grab+r.screen(l.pad)*.75f;
                CHECK((center+grab+forward(p.yaw)*6-at).len()<.13f);
            }
        }
    }
    Settings config;Playground pg;double t=now();pg.reset(t);
    pg.choose(5,t);pg.move({260,215});pg.advance(t+.04,config);
    CHECK(pg.loading&&pg.pose.load>.85f);
    pg.choose(5,t+.1);CHECK(!pg.loading&&pg.selected<0);
    pg.press({710,122},1);pg.release(1);CHECK(pg.popup&&pg.engine.wantSound);
    pg.move({625,246});CHECK(pg.option(pg.mouse)==2);
    for(int i=1;i<=60;i++)pg.advance(t+.2+i/60.,config);
    CHECK(pg.size<49&&pg.size>=47);
    pg.press(pg.mouse,1);pg.release(1);CHECK(!pg.popup&&pg.selected==6);
    pg.reset(t);pg.press(pg.yarn,1);
    for(int i=1;i<=20;i++){pg.move({596.f-4*i,307});pg.advance(t+i*.01,config);}
    pg.release(1);float start=pg.yarn.x;
    for(int i=21;i<=120;i++)pg.advance(t+i*.01,config);
    CHECK(pg.yarn.x<start-3&&pg.yarn.x>start-50&&pg.coast.len()<.01f);
    std::printf("PASS: %d popup zoom samples, busy movement, grip, toy menu, yarn inertia.\n",seen);
    return 0;
}
// A static action can change the silhouette but should never cause
// the pointer offset to rotate around the hot spot.
static int testStationaryActions(){
    Monitor mon;mon.screen={-300,-300,2000,1200};
    V pointer{603,420};int frames=0,previews=0;
    float shift=0;
    for(int i=-8;i<8;++i){
        float heading=i*pi/8;
        for(int which=0;which<5;++which){
            Follow follow;Motion m;m.start(0,pointer,heading);m.rest=2;
            auto p=m.update(.1,pointer);
            auto center=follow.next(.1,pointer,p,mon,126,Ink);
            if(which==0)m.voice(.1);
            if(which==1)m.scroll(.1,120);
            if(which==2)m.shake(.1,Purr);
            for(int k=1;k<=540;++k){
                double t=.1+double(k)/120;
                auto pose=m.update(t,pointer,1.5f,which==3&&t<1.4,84);
                auto c=follow.next(t,pointer,pose,mon,126,Ink);
                shift=std::max(shift,(c-center).len());
                CHECK((c-center).len()<.01f);
                CHECK(std::abs(angleDiff(heading+pose.spin,Rig(pose,Ink).yaw))<.0001f);
                ++frames;
            }
        }
        Settings cfg;
        for(int tile:{1,2,3,4,5,6,7,8,9,10}){
            Playground pg;pg.reset(0);
            pg.pose.yaw=heading;
            pg.choose(tile,.1);
            for(int j=1;j<=192;++j){
                pg.advance(.1+j/48.,cfg);
                CHECK(std::abs(angleDiff(heading+pg.pose.spin,Rig(pg.pose,Ink).yaw))<.0001f);
                if(tile==4&&pg.selected==4){
                    CHECK(pg.yarn.x>25&&pg.yarn.x<737&&pg.yarn.y>87&&pg.yarn.y<360);
                }
                ++previews;
            }
        }
    }
    int recalls=0;
    RECT work{0,0,1600,980};
    for(int i=-8;i<8;++i)for(auto state:{TextSpace::Parked,TextSpace::Leaving,TextSpace::Returning})
    for(int button:{0,1,2,4}){
        Motion motion;motion.start(0,pointer);
        TextSpace desk;desk.stage=state;desk.position={820,650};
        desk.anchor=pointer;desk.lastShown.yaw=i*pi/8;
        if(button)motion.button(.2,button,true,pointer);
        else motion.scroll(.2,120);
        for(int j=1;j<=74;++j){
            double t=.2+j/120.;
            if(j==4&&button)motion.button(t,button,false,pointer);
            Pose p=motion.update(t,pointer);
            desk.prepareAction(t,p,motion);
            desk.place(t,pointer,{620,360},84,1,work,{},true,p,motion);
            CHECK(std::abs(angleDiff(i*pi/8,Rig(p,Ink).yaw))<.0001f);
        }
        CHECK(desk.stage==TextSpace::Following&&!desk.actionReturn);++recalls;
    }
    std::printf("PASS: %d stationary frames, max orbit %.6f px; %d playground frames and %d typing recalls.\n",frames,shift,previews,recalls);
    return 0;
}
static int systemtest(bool testPointer){
    CHECK(testInput115()==0);
    CHECK(testSupport115()==0);
    CHECK(testReliable116()==0);
    CHECK(testInput116()==0);
    CHECK(testRules116()==0);
    CHECK(testTapCadence()==0);
    CHECK(testTapInterruptions()==0);
    CHECK(testMixedInput()==0);
    CHECK(testMenuScale()==0);
    CHECK(testEditorPopup()==0);
    CHECK(testReadingLine()==0);
    CHECK(testTextSilhouette()==0);
    CHECK(testSleepingShortcuts()==0);
    CHECK(testWorkModes()==0);
    CHECK(testTranslatedCourse()==0);
    CHECK(testArrivalTap()==0);
    CHECK(testInterruptedStroke()==0);
    CHECK(testMonitorSeams()==0);
    CHECK(testWorkspace118()==0);
    CHECK(testExperience119()==0);
    CHECK(testLiveResize()==0);
    CHECK(testWheelInterrupts()==0);
    CHECK(testClickRange()==0);
    CHECK(testRearTaps()==0);
    CHECK(testTapLastReport()==0);
    CHECK(testEditingFlow()==0);
    CHECK(testEditorTurns()==0);
    CHECK(testSafeDock()==0);
    CHECK(testHeldRoutes()==0);
    CHECK(testSlowPull()==0);
    CHECK(testPixelReports()==0);
    CHECK(testGripRelease()==0);
    CHECK(testRasterTraction()==0);
    CHECK(testLandingAfterTap()==0);
    CHECK(testMixedTraction()==0);
    CHECK(testPlaygroundTraction()==0);
    CHECK(testPursuit()==0);
    CHECK(testAdaptiveSpeed()==0);
    CHECK(testRunPaws()==0);
    CHECK(testRunTransitions()==0);
    CHECK(testRunInterruptions()==0);
    CHECK(testRunCurves()==0);
    CHECK(testStationaryActions()==0);
    CHECK(testTapHeading()==0);
    CHECK(testPlantedWalk()==0);
    CHECK(testWalkVariety()==0);
    CHECK(testScreenEdges()==0);
    CHECK(testReversal()==0);
    CHECK(testMenuAndGrip()==0);
    CHECK(testTextSpace()==0);
    CHECK(testCursorTracking()==0);
    App app;
    app.test=true;
    CHECK(app.init(false));
    auto current=mousePoint();
    auto monitor=app.monitor;
    std::printf("Runtime dpi=%.2f  hz=%d\n",monitor.dpi,monitor.hz);
    Settings defaults,want,got;
    wchar_t path[4096]{};GetFullPathNameW(L"build\\test-only-settings.ini",4096,path,nullptr);
    want.precision=true;want.fadeText=want.sleepLook=false;want.disabledKeys=0x89;
    want.dot={0,3};want.paw={2,1};
    want.pet=Golden;want.size=104;want.rate=240;want.mode=2;want.rest=0;want.iris=4;
    want.maxSpeed=1200;want.hotkey=0;want.keyFx=want.avoidText=want.sound=want.volume=want.outline=want.shadow=want.shake=want.roll=false;
    CHECK(want.save(path));got.load(path);
    CHECK(got.precision&&!got.fadeText&&!got.sleepLook&&got.disabledKeys==0x89);
    CHECK(got.dot.size==0&&got.dot.color==3&&got.paw.size==2&&got.paw.color==1);
    CHECK(got.pet==want.pet&&got.size==want.size&&got.mode==2&&got.rest==0&&got.iris==4&&got.rate==240);
    CHECK(got.maxSpeed==1200&&!got.keyFx&&!got.avoidText&&!got.sound&&!got.volume&&!got.outline&&!got.hotkey&&!got.shadow&&!got.shake&&!got.roll);
    want.maxSpeed=quickFollow;CHECK(want.save(path));got.load(path);CHECK(got.maxSpeed==quickFollow);
    want.maxSpeed=0;want.hotkey=2;want.mode=3;want.response=0;want.rest=2;CHECK(want.save(path));got.load(path);
    CHECK(got.maxSpeed==quickFollow&&got.hotkey==2&&got.response==0&&got.rest==2&&got.mode==3&&(keyMods(got.hotkey)&MOD_SHIFT));
    want.pet=Tabby;CHECK(want.save(path));got.load(path);
    CHECK(got.pet==Tabby&&got.iris==4&&got.maxSpeed==quickFollow&&got.mode==3&&got.rate==240);
    CHECK(defaults.save(path));got.load(path);CHECK(got.maxSpeed==autoFollow&&got.hotkey==1&&got.response==1&&got.keyFx&&got.sound&&got.roll&&got.mode==defaults.mode&&got.size==68&&got.rest==12);
    CHECK(!got.precision&&got.fadeText&&got.sleepLook&&!got.disabledKeys&&got.dot.size==1&&got.dot.color==0);
    // Load a pre-1.14 file and tolerate bad, hand-edited style values.
    FILE* legacy=_wfopen(path,L"wb");CHECK(legacy);
    std::fputs("[InkPaw]\r\nMarker=2\r\nSize=104\r\nPawColor=5000\r\nDotSize=-8\r\n",legacy);std::fclose(legacy);
    Settings migrated;migrated.load(path);
    CHECK(!migrated.precision&&migrated.fadeText&&migrated.sleepLook&&migrated.reactions());
    CHECK(migrated.mode==2&&migrated.size==104&&!migrated.paw.color&&migrated.dot.size==1);
    std::puts("PASS: settings round-trip and legacy profiles");
    {
        double t=now(),before=app.motion.lastInput;
        float yaw=app.motion.angle;
        app.space.stage=TextSpace::Parked;
        app.space.lastShown.yaw=-pi/2;
        app.react(Shortcut::Copy,t,false);
        CHECK(app.keys.active(t)&&app.keys.frame(t+.14).current.side<0);
        app.react(Shortcut::Paste,t+.15,false);
        CHECK(app.keys.frame(t+.16).current.action==Shortcut::Paste);
        CHECK(app.space.stage==TextSpace::Parked&&app.motion.lastInput==before&&app.motion.angle==yaw);
        app.space.reset();
        app.doPanel(Panel::KeyFx);CHECK(!app.config.keyFx&&!app.keys.active(t+.2));
        app.react(Shortcut::Copy,t+.2,false);CHECK(!app.keys.active(t+.2));
        app.doPanel(Panel::KeyFx);CHECK(app.config.keyFx);
        app.togglePause();app.react(Shortcut::Copy,t+.21,false);
        CHECK(app.paused&&!app.keys.active(t+.21));
        app.togglePause();
        std::puts("PASS: shortcuts respect parked pose, direction, pause and opt-out.");
    }
    auto device=new Loudness;bool found=device->connect(app.ctrl);
    if(found)CHECK(device->connect(app.ctrl));
    device->disconnect();device->Release();
    std::printf("Audio endpoint available: %s\n",found?"yes":"no");
    app.audio.init();for(auto wave:app.audio.audio)CHECK(wave&&std::memcmp(wave,"RIFF",4)==0);
    std::puts("PASS: all four sound resources");
    DWORD style=GetWindowLongW(app.pet.window,GWL_EXSTYLE);
    CHECK((style&WS_EX_TRANSPARENT)&&(style&WS_EX_TOPMOST)&&(style&WS_EX_LAYERED)&&(style&WS_EX_NOACTIVATE));
    CHECK(SendMessageW(app.pet.window,WM_NCHITTEST,0,0)==HTTRANSPARENT);
    CHECK(SendMessageW(app.pet.window,WM_MOUSEACTIVATE,0,0)==MA_NOACTIVATE);
    CHECK(app.paintPet(vec(current)+V{40,-36},68,sample(Walk,.1f)));
    for(int mode:{1,2}){
        CHECK(app.mark.draw(current,mode,monitor.dpi,false));
        POINT moved{current.x+3,current.y-2};
        CHECK(app.mark.draw(moved,mode,monitor.dpi,false));
        RECT markerRect{};
        CHECK(GetWindowRect(app.mark.layer.window,&markerRect));
        CHECK(markerRect.left+app.mark.span/2==moved.x&&markerRect.top+app.mark.span/2==moved.y);
        CHECK(app.mark.draw(current,mode,monitor.dpi,true));
        CHECK(SendMessageW(app.mark.layer.window,WM_NCHITTEST,0,0)==HTTRANSPARENT);
        CHECK(WindowFromPoint(current)!=app.mark.layer.window&&WindowFromPoint(current)!=app.pet.window);
    }
    std::puts("PASS: visible, click-through layers");
    CHECK(testMarkerAppearance(app,{GetSystemMetrics(SM_XVIRTUALSCREEN)-220,0})==0);
    if(testPointer){
        CURSORINFO info{sizeof(info)};CHECK(GetCursorInfo(&info));auto before=info.flags;
        CHECK(app.guard.request(true));
        double until=now()+1.5;
        while(app.guard.data->actual>=0&&app.guard.data->actual!=CursorState::Hidden&&now()<until){
            app.mark.draw(mousePoint(),1,monitor.dpi,false);
            pump(.004);
        }
        LONG state=app.guard.data->actual;
        std::printf("cb after first call=%lu size=%d\n",info.cbSize,int(sizeof(info)));
        info=CURSORINFO{sizeof(info)};
        BOOL queried=GetCursorInfo(&info);DWORD err=GetLastError();
        std::printf("after hide: query=%d err=%lu\n",int(queried),err);
        std::printf("Guard status=%ld flags before=%lu during=%lu nonnull=%d\n",state,before,info.flags,int(info.hCursor!=nullptr));
        CHECK(app.guard.request(false));
        until=now()+1.5;
        while(app.guard.data&&app.guard.data->actual>=0&&
              app.guard.data->actual!=CursorState::Visible&&now()<until)pump(.004);
        CHECK(app.guard.data&&app.guard.data->actual==CursorState::Visible);
        CHECK(!app.guard.failed&&!app.guard.restorePending);
        info=CURSORINFO{sizeof(info)};CHECK(GetCursorInfo(&info));
        CHECK(info.flags==before);
        app.guard.close();
        CHECK(state==CursorState::Hidden&&!app.guard.failed&&!app.guard.restorePending);
        std::puts("PASS: marker mode enabled and system pointer restored");
    }
    app.togglePause();
    CHECK(app.paused&&!app.pet.visible&&!app.mark.layer.visible);
    app.togglePause();
    CHECK(!app.paused);
    app.config.mode=0;
    app.graphics(now());
    std::printf("System-follow layer visible=%d\n",int(app.pet.visible));
    app.hideLayers();
    app.panel.window=CreateWindowExW(WS_EX_APPWINDOW,EDIT_CLASS,APP_NAME,WS_OVERLAPPED|WS_SYSMENU|WS_CAPTION,
        0,0,1,1,nullptr,nullptr,module(),&app);
    CHECK(app.panel.window);
    CHECK(testKeyFrames(app,testPointer)==0);
    CHECK(testPanel116(app)==0);
    Surface surface;
    int identities=0,checked=0;DWORD handles=0;
    for(float dpi:{.75f,1.f,1.25f,1.5f,2.f}){
        Panel& panel=app.panel;panel.dpi=dpi;
        int w=rnd(Panel::W*dpi),h=rnd(Panel::H*dpi);
        CHECK(surface.resize(w,h));
        for(int j=0;j<5;j++){
            app.doPanel(Panel::Tab1+j);panel.paint(surface.dc,app.config,false,{0,0,w,h});
            for(auto& hit:panel.hits){
                CHECK(panel.at({hit.box.cx(),hit.box.cy()})==hit.id);identities++;
            }
            if(j==0){
                bool seen[PetCount]{};
                int count=0;
                for(const auto& hit:panel.hits){
                    int id=hit.id-Panel::Pet1;
                    if(id<0||id>=PetCount)continue;
                    CHECK(!seen[id]);seen[id]=true;++count;
                }
                CHECK(count==PetCount);
                app.doPanel(Panel::MarkerEdit);
                for(int style:{Panel::EditDot,Panel::EditPaw}){
                    app.doPanel(style);panel.paint(surface.dc,app.config,false,{0,0,w,h});
                    for(auto& hit:panel.hits){
                        CHECK(panel.at({hit.box.cx(),hit.box.cy()})==hit.id);++identities;
                    }
                }
                app.doPanel(Panel::MarkerDone);
                app.doPanel(Panel::Pet1+Tabby);
                CHECK(app.config.pet==Tabby&&panel.clip==Walk);
            }
            if(j==1){
                for(int i=0;i<ClipCount;i++){
                    app.doPanel(Panel::Clip1+i);CHECK(panel.clip==i);
                    app.doPanel(Panel::Next);CHECK(!panel.playing);
                    app.slide(Panel::Timeline,{84,393});
                    CHECK(panel.seconds>0&&panel.seconds<lengths[panel.clip]);
                    app.doPanel(Panel::Bones);
                    panel.paint(surface.dc,app.config,false,{0,0,w,h});checked++;
                }
            }
            if(j==2){
                const bool saved=app.config.roll;
                app.doPanel(Panel::RollIt);CHECK(app.config.roll!=saved);
                app.doPanel(Panel::RollIt);CHECK(app.config.roll==saved);
            }
            if(j==4){
                CHECK(panel.keyPage());
                float saved=panel.seconds;
                for(int i=0;i<int(shortcuts.size());++i){
                    app.doPanel(Panel::Shortcut1+i);
                    CHECK(panel.selectedKey==i&&panel.playing&&panel.keySeconds==0);
                    app.doPanel(Panel::Next);CHECK(!panel.playing);
                    app.slide(Panel::Timeline,{108,393});
                    CHECK(panel.keySeconds>.28f&&panel.keySeconds<.59f&&panel.seconds==saved);
                    panel.paint(surface.dc,app.config,false,{0,0,w,h});++checked;
                    int prev=(i+1)%int(shortcuts.size());
                    app.react(shortcuts[prev].action,now(),true);
                    CHECK(panel.selectedKey==prev&&panel.keySeconds==0&&panel.playing);
                }
            }
            if(j==3){
                HBITMAP stable=panel.preview.bmp;
                for(int i=0;i<Playground::count;i++){
                    app.doPanel(Panel::Play1+i);
                    auto& game=panel.game;
                    game.advance(game.started+.11,app.config);
                    CHECK(game.selected==i);
                    panel.paint(surface.dc,app.config,false,{0,0,w,h});checked++;
                    CHECK(stable==panel.preview.bmp);
                }
                auto& game=panel.game;
                game.move({243,185});
                app.doPanel(Panel::Play1+5);
                game.move({243,185});
                CHECK(game.selected==5);
                game.move({244,185});
                CHECK(game.selected==-1);
                for(int step=0;step<8;++step){
                    game.advance(game.last+.024,app.config);
                    panel.paint(surface.dc,app.config,false,{0,rnd(61*dpi),w,rnd(384*dpi)});
                    CHECK(panel.preview.bmp==stable);
                    int d=rnd((game.size*2.45f+15)*dpi)+8;
                    std::vector<Color> exact(d*d);
                    V pos=game.position*dpi;
                    POINT corner=point(pos-V{d*.5f,d*.514f});
                    Artist{}.paint(exact.data(),d,d,game.size*dpi,pos-vec(corner),game.pose,app.config.style());
                    for(int y=0;y<d;y++)
                        CHECK(!std::memcmp(exact.data()+y*d,panel.preview.pixels+y*panel.preview.width,d*sizeof(Color)));
                }
                game.press(game.yarn,1);
                CHECK(game.holding&&game.engine.buttons==1);
                // The ball responds immediately. The cat must cover the
                // gap on its feet before the two paws can lock to the rim.
                game.move({455,208});
                CHECK(game.yarn.x==455&&game.yarn.y==208);
                for(int n=0;n<120;++n){
                    V old=game.position;
                    game.advance(game.last+1./120,app.config);
                    CHECK(game.yarn.x==455&&game.yarn.y==208);
                    CHECK((game.position-old).len()<=game.size*game.pose.maxPace/120+.001f);
                }
                CHECK(game.pose.drag>.99f&&game.pose.ground.hauling);
                game.release(1);CHECK(!game.holding&&!game.engine.buttons);
                game.wheel({275,198},120);CHECK(game.engine.rolled>0);
                game.press({715,108},1);CHECK(game.engine.wantSound&&!game.engine.buttons);
                app.doPanel(Panel::Mode1+3);CHECK(app.config.mode==3);
                panel.paint(surface.dc,app.config,false,{0,0,w,h});
            }
        }
        DWORD n=GetGuiResources(GetCurrentProcess(),GR_GDIOBJECTS);
        if(!handles)handles=n;
        CHECK(n<=handles+3);
    }
    std::printf("PASS: %d UI hit targets, %d action previews, 5 scaling factors, %lu GDI handles\n",identities,checked,handles);
    app.doPanel(Panel::Rate1+6);CHECK(app.config.rate==240);
    int original=app.config.iris;
    app.doPanel(Panel::Pet1+Tabby);CHECK(app.config.style().pet==Tabby);
    app.doPanel(Panel::Pet1+Ink);CHECK(app.config.iris==original);
    app.doPanel(Panel::Pet1+Rabbit);CHECK(app.config.pet==Rabbit);
    for(int k=0;k<int(std::size(sleeps));++k){
        app.doPanel(Panel::Rest1+k);CHECK(app.config.rest==sleeps[k]);
    }
    CHECK(app.config.rest==0);
    for(int k:{2,0,1}){app.doPanel(Panel::Speed1+k);CHECK(app.config.maxSpeed==speedLimits[k]);}
    int rate=app.config.actualSpeed();
    app.doPanel(Panel::Slower);CHECK(app.config.actualSpeed()<rate);
    app.doPanel(Panel::Faster);CHECK(app.config.actualSpeed()==rate);
    app.doPanel(Panel::Speed1+1);CHECK(app.config.maxSpeed==autoFollow);
    for(int k:{0,2,1}){app.doPanel(Panel::Feel1+k);CHECK(app.config.response==k);}
    app.doPanel(Panel::Mode1+1);CHECK(app.config.mode==1);
    CHECK(app.config.avoidText);
    app.doPanel(Panel::AvoidText);CHECK(!app.config.avoidText);
    for(int key:{2,0,1,2}){
        app.doPanel(Panel::Key1+key);CHECK(app.config.hotkey==key);
    }
    app.doPanel(Panel::Reset);CHECK(app.config.pet==defaultPet&&!app.config.mode&&app.config.rate==0&&app.config.hotkey==1&&app.config.avoidText);
    std::puts("PASS: settings, pause and restore");
    return 0;
}
int wmain(int argc,wchar_t** argv){
    if(argc==5&&!wcscmp(argv[1],L"--pointer-guard")){
        auto from=[](wchar_t* s){return reinterpret_cast<HANDLE>(std::wcstoull(s,nullptr,10));};
        return watchCursor(from(argv[2]),from(argv[3]),from(argv[4]));
    }
    SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
    HRESULT hr=CoInitializeEx(nullptr,COINIT_APARTMENTTHREADED);
    ULONG_PTR token=0;gd::GdiplusStartupInput p;gd::GdiplusStartup(&token,&p,nullptr);
    int ok=systemtest(argc==2&&wcscmp(argv[1],L"--pointer")==0);
    if(token)gd::GdiplusShutdown(token);
    if(SUCCEEDED(hr))CoUninitialize();
    return ok;
}
