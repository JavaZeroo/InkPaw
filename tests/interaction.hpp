#pragma once
// Drive the desktop entry points, including the release path that may
// run between updates. Input is synthetic and never sent to Windows.
static int testTapCadence(){
    TractionMeter meter;
    int paths=0,contacts=0;
    float worst=0,turn=0;
    const V origin{-360,420};
    for(int hz:{30,60,144,240,540})for(int dir=0;dir<8;++dir)
    for(int bit:{1,2,4})for(int gap:{80,120,160,210,280,400})
    for(int phase=0;phase<4;++phase){
        int k=dir+phase+gap/10+bit;
        Pet kind=Pet(k%PetCount);
        float dpi=1+(k%3)*.5f;
        DesktopTrace d(origin,dir*pi/4,sizes[(k/2)%8],dpi,kind,k%4);
        double start=phase==2?5.5:phase==3?2.:.82;
        for(double t=0;t<start-.001;t+=.05)d.frame(t);
        V second=origin+vec(point(forward(k*pi/4)*((k%4)*dpi)));
        float yaw=d.pose.yaw;
        meter.start();
        bool resting=false;
        int hits=0,event=0;
        double presses[]={0,.032,gap*.001,gap*.001+.032};
        for(int i=0;i<(.61+gap*.001)*hz;++i){
            double dt=(i+.25*phase)/hz;
            while(event<4&&presses[event]<=dt+1.e-7){
                if(event==2)d.at=second;
                d.app.mouseButton(start+presses[event],bit,event%2==0,d.at);++event;
            }
            d.frame(start+dt,{},false,&meter);
            const Pose& p=d.pose;
            turn=std::max(turn,std::abs(angleDiff(yaw,p.yaw)));
            bool contact=p.reach==1;
            if(contact&&!resting){
                Rig rig(p,kind);V pad{};int n=0;
                for(const auto& leg:rig.feet)if(leg.swat){pad=pad+rig.screen(leg.pad);++n;}
                CHECK(n==(bit==4?2:1));
                V hit=d.center+pad*(d.px/(56*n));
                float error=(hit-(hits?second:origin)).len();
                if(error>.005f)printf("Off target %d Hz dir %d bit %d gap %d phase %d hit %d time %.5f err %.6f\n",
                                      hz,dir,bit,gap,phase,hits,dt,error);
                worst=std::max(worst,error);
                ++hits;++contacts;
            }
            resting=contact;
        }
        if(hits!=2)printf("Beats %d Hz dir %d bit %d gap %d phase %d got %d\n",hz,dir,bit,gap,phase,hits);
        CHECK(hits==2&&!d.pose.paw);
        ++paths;
    }
    printf("Double taps: %d pairs, %d contacts. Max target error %.6f px and yaw %.7f rad.\n",paths,contacts,worst,turn);
    CHECK(worst<.005f&&turn<.0001f);
    return meter.report("Double taps");
}

static int testTapInterruptions(){
    TractionMeter meter;
    int drops=0,tiny=0,chains=0,cuts=0;
    float wrist=0;
    V origin{650,-225};
    for(int rate:{60,120,240})for(int dir=0;dir<8;++dir)for(int bit:{1,2})
    for(float dpi:{1.f,1.5f,2.f})for(float offset:{0.f,4.f,5.f,18.f,172.f}){
        DesktopTrace d(origin,dir*pi/4,84,dpi);
        d.frame(0);d.frame(.78);meter.start();
        d.app.mouseButton(.8,bit,true,origin);
        if(dir%2)d.frame(.81,{},false,&meter);
        d.at=origin+V{offset*dpi,0};
        d.app.mouseButton(.854,bit,false,d.at);
        bool hit=false;
        for(int i=0;i<rate*.68;++i){
            d.frame(.95+double(i)/rate,{},false,&meter);
            hit|=d.pose.reach==1;
        }
        CHECK(hit==(offset<5));
        CHECK(d.app.writing.s.clicked==(bit==1&&offset<5));
        if(hit)++tiny;else ++drops;
    }
    for(int rate:{60,120,240})for(int dir=0;dir<8;++dir)for(int phase:{0,1})
    for(int ms:{50,75,90,120,160,200,260}){
        DesktopTrace d(origin,dir*pi/4);
        d.frame(0);d.frame(.5);meter.start();
        int hits=0,next=0;bool down=false;
        for(int j=0;j<(ms*.005+.56)*rate;++j){
            double age=(j+.5*phase)/rate;
            while(next<12){
                double at=(next/2)*ms*.001+(next%2)*.025;
                if(at>age+1.e-7)break;
                d.at=origin+V{float((next/2)%2)*3,0};
                d.press(.6+at,next%2==0);++next;
            }
            d.frame(.6+age,{},false,&meter);
            if(d.pose.reach==1&&!down){CHECK(age<ms*.005+.25);++hits;}
            down=d.pose.reach==1;
        }
        CHECK(hits<=6&&hits>0&&(ms<75||hits==6)&&!d.pose.paw);
        ++chains;
    }
    for(int pet=0;pet<PetCount;++pet)for(int dir=0;dir<8;dir+=2)
    for(int when:{140,165,175,185,195,210,240,265})for(int action:{0,1,2,3}){
        DesktopTrace d(origin,dir*pi/4,84,1,Pet(pet));
        d.frame(0);d.frame(.75);meter.start();
        bool first=true,second=true;V prev{};
        for(int j=0;j<200;++j){
            double age=(j+.125)/240.,t=.8+age;
            if(!j)d.press(.8,true);
            if(first&&age>=.04){d.press(.84,false);first=false;}
            if(second&&age>=.12){d.at=origin+V{3,0};d.press(.92,true);second=false;}
            if(age>=when*.001){
                float dx=action==0?7+47*sm(0,.113f,float(age-when*.001)):24;
                d.at=origin+V{dx+3,0};
                if(action==3&&d.app.motion.buttons==1)d.app.mouseButton(t,2,true,d.at);
            }
            if(age>=(action==0?when+90:action==1?when:action==2?156:when+45)*.001){
                if(d.app.motion.buttons&1)d.press(t,false);
                if(d.app.motion.buttons&2)d.app.mouseButton(t,2,false,d.at);
            }
            d.frame(t,{},false,&meter);
            V palm=pawOnScreen(Rig(d.pose,Pet(pet)),d.center,d.px/56,0);
            if(age>=.12&&age<=.35)wrist=std::max(wrist,(palm-prev).len());
            prev=palm;
            if(action<=1&&age>when*.001+.055)CHECK(d.pose.reach<.99f);
        }
        CHECK(!d.pose.hit&&!d.app.motion.buttons);
        ++cuts;
    }
    printf("Interrupted input: %d short drags, %d clicks, %d six-click series, %d handoffs, max wrist step %.4f px at 240 Hz.\n",
           drops,tiny,chains,cuts,wrist);
    CHECK(wrist<12.f);
    return meter.report("Rapid handoffs");
}

// Replay irregular input with clustered button transitions, menu zoom,
// changes of direction, missed frames and shortcuts. Check every foot,
// including a swing interrupted by a different action at high refresh.
static int testMixedInput(){
    constexpr int rates[]={30,60,90,120,144,165,240,360,540};
    TractionMeter pins;
    int commands=0;
    float peak=0;
    for(int path=0;path<1296;++path){
        unsigned seed=uint32_t(path*8807+73541);
        auto random=[&](){seed=1664525u*seed+1013904223u;return float(seed>>8)*(1.f/16777216.f);};
        int hz=rates[path%std::size(rates)];
        int size=sizes[(path/std::size(rates))%std::size(sizes)];
        float dpi=1+int(random()*6)*.25f;
        float angle=tau*random(),heading=tau*random();
        Pet kind=Pet((path/72+path)%PetCount);
        V p={-1950,-815};
        DesktopTrace d(p,angle,float(size),dpi,kind,path%4);
        auto& app=d.app;
        d.size=std::min(432.f,d.size);
        app.monitor.hz=hz;
        app.monitor.screen=app.monitor.work={-5300,-3200,5300,3200};
        app.config.shake=true;
        app.config.response=path%3;
        app.config.maxSpeed=speedLimits[(path/3)%3];
        app.config.precision=path%2;
        app.follow.steps.seed=seed;
        double t=0;
        float speed=0;
        double next=.15,send=.30,popup=-1,busy=-1,hold=-1;
        pins.start();
        while(t<11.){
            float dt=(.55f+random()*.9f)/hz;
            if(random()<.0015f)dt+=.01f+random()*.21f;
            t+=dt;
            if(t>next){
                heading+=tau*(random()-.5f);
                speed=random();
                speed=speed<.29?0:std::pow(speed,4)*16;
                next=t+.038+.39*random();
                if(random()<.07)p=p+forward(heading)*(random()*1500);
                if(random()<.03)popup=t+.65;
                if(random()<.045)busy=t+.3;
                if(random()<.05){hold=t+.7;speed=0;}
                if(random()<.056)app.config.precision=!app.config.precision;
            }
            if(hold<t)p=p+forward(heading)*(dt*speed*d.size);
            p.x=std::clamp(p.x,-4500.f,4500.f);
            p.y=std::clamp(p.y,-2300.f,2300.f);
            d.at=vec(point(p));
            if(t>=send){
                int cmd=int(random()*14);double td=t-dt*.2;
                if(cmd<7){
                    int bit=cmd<4?1:cmd<6?2:4;
                    app.mouseButton(td,bit,!(app.motion.buttons&bit),d.at);
                }else if(cmd==7){
                    d.press(td,true);
                    d.press(td+.0001,false);
                }else if(cmd==8)app.wheel(td,120,d.at);
                else if(cmd==9)app.motion.voice(td);
                else app.react(cmd==10?Shortcut::Paste:shortcuts[int(random()*shortcuts.size())].action,td,false);
                send=t+.015+random()*.195;
                ++commands;
            }
            float zoom=app.menuZoom.advance(t,t<popup,d.size/dpi);
            d.center=app.advancePet(t,d.at,d.size,zoom,t<busy,{},d.pose);
            d.px=d.size*zoom*app.space.renderScale;
            V before[4];
            for(int i=0;i<4;++i)before[i]=pins.feet[i].last;
            pins.observe(d.pose,kind,d.center,d.px,path,t);
            if(t>.20&&dt<.006f)for(int i=0;i<4;++i){
                float advance=(pins.feet[i].last-before[i]).len()/d.px;
                peak=std::max(peak,advance);
            }
        }
    }
    std::printf("Mixed input: %d commands, maximum pad travel below 6 ms %.5f body sizes.\n",commands,peak);
    CHECK(peak<.22f&&pins.stretch<42.f);
    return pins.report("Mixed input");
}

static int testMenuScale(){
    int samples=0;
    float peak=0;
    for(int rate:{30,60,144,240,540})for(float size:{40.f,84.f,208.f}){
        MenuZoom z;
        double t=0;
        float last=z.advance(0,false,size);
        for(int n=0;n<rate*4;++n){
            // The first frame over the popup is late. Then interrupt
            // expansion and reverse it without resetting velocity.
            t+=n==rate/2||n==rate*2?.175:1./rate;
            bool over=(n>=rate/2&&n<rate*2)||(n>=rate*2.17&&n<rate*2.45);
            float next=z.advance(t,over,size);
            peak=std::max(peak,std::abs(next/last-1));
            CHECK(next<=1&&next*size>=27.999f);
            if(n==rate*2-1)CHECK(next==std::max(.5f,28.f/size)&&!z.moving());
            ++samples;last=next;
        }
        CHECK(last==1&&!z.moving());
    }
    printf("Popup zoom: %d samples, maximum per-frame change %.3f%%.\n",samples,100*peak);
    CHECK(peak<.043f);
    return 0;
}

// Opening an editor's context menu must not accumulate an invisible
// zoom while the pet is parked, then apply it all on leaving the field.
static int testEditorPopup(){
    constexpr V at{680,420};
    RECT box{430,394,930,456};
    TractionMeter meter;
    float peak=0;
    for(int rate:{30,60,120,240,540}){
        DesktopTrace d(at,.9f);
        for(int i=0;i<rate;++i)d.frame(double(i)/rate);
        auto& app=d.app;
        app.writing.s.box=box;
        for(int i=rate;i<rate*3;++i)d.frame(double(i)/rate,box);
        CHECK(app.space.stage==TextSpace::Parked);
        float last=1;
        meter.start();
        for(int i=0;i<=rate*3;++i){
            double t=3.+double(i)/rate;
            if(i==rate)d.at.x+=365;
            bool parked=app.busyEditing(d.at)&&app.space.away();
            float zoom=app.menuZoom.advance(t,i<rate*2,84,parked);
            d.center=app.advancePet(t,d.at,d.size,zoom,false,i<rate?box:RECT{},d.pose);
            if(i<rate)CHECK(zoom==1&&app.space.stage==TextSpace::Parked);
            if(i==rate*2-1)CHECK(zoom==.5f);
            peak=std::max(peak,std::abs(zoom/last-1));
            last=zoom;
            meter.observe(d.pose,XiaoHei,d.center,d.size*zoom*app.space.renderScale,rate,t);
        }
        CHECK(last==1);
    }
    printf("Editor popup: maximum per-frame scale change %.3f%%.\n",peak*100);
    CHECK(peak<.043f);
    return meter.report("Editor popup");
}

// Measure the head separately from every leg. A sleeping glance may
// continue across multiple searches, but cannot restart the sleep clock.
static int testSleepingShortcuts(){
    int n=0,opened=0;
    float peak=0;
    for(int hz:{30,60,144,240})for(int dir=0;dir<8;++dir)
    for(int pet=0;pet<PetCount;++pet)for(auto binding:shortcuts){
        DesktopTrace d({143,-450},dir*pi/4,84,1,Pet(pet));
        for(int i=0;i<120;++i)d.frame(i/20.);
        V center=d.center;float yaw=d.pose.yaw,seen=0;
        double idle=d.app.motion.lastInput;
        CHECK(d.pose.sleep==1);
        int presses=0;double prior=0;float prev=0;
        for(int i=0;i<=2*hz;++i){
            double t=6.+double(i)/hz;
            if(presses<3&&t>=6+presses*.18){
                d.app.react(binding.action,t,false);
                ++presses;
            }
            d.frame(t);
            CHECK(d.app.motion.lastInput==idle&&d.pose.sleep==1&&d.pose.down==1);
            CHECK(std::abs(angleDiff(yaw,d.pose.yaw))<.0001f&&(d.center-center).len()<.001f);
            if(binding.action==Shortcut::Find&&i>0&&t<6.76){
                CHECK(d.app.keys.age(t)>=prior-.00001);
                CHECK(d.pose.notice>=prev-.001f);
            }
            prior=d.app.keys.age(t);prev=d.pose.notice;
            Pose base=d.pose;base.notice=0;
            Rig r(d.pose,Pet(pet)),before(base,Pet(pet));
            CHECK((r.screen(r.pelvis)-before.screen(before.pelvis)).len()<.0001f);
            CHECK((r.screen(r.chest)-before.screen(before.chest)).len()<.0001f);
            for(int j=0;j<4;++j){
                V delta=r.screen(r.feet[j].pad)-before.screen(before.feet[j].pad);
                peak=std::max(peak,delta.len()*d.px/56);
            }
            if(d.pose.keys.current.weight>.25f&&std::max({d.pose.eyeSleep(),d.pose.blink,r.key.shut})<.55f)
                seen=std::max(seen,d.pose.notice);
        }
        CHECK(d.pose.notice==0);
        // Copy leaves just the sheet at the ready for a later paste.
        CHECK(d.pose.keys.visible()==(binding.action==Shortcut::Copy));
        d.frame(9.25);CHECK(!d.pose.keys.visible());
        if(seen>0)++opened;
        if(binding.action==Shortcut::Find)CHECK(seen>.85f);
        d.app.config.sleepLook=false;
        d.app.react(Shortcut::Find,9.26,false);
        d.frame(9.5);CHECK(!d.pose.notice&&d.pose.keys.visible()&&d.pose.sleep==1);
        ++n;
    }
    printf("Sleep: %d repeated shortcuts, %d with eyes open, max paw change %.7f px.\n",n,opened,peak);
    CHECK(peak<.0001f);
    return 0;
}

static int testReadingLine(){
    FieldInfo f;
    f.edit=true;f.field={-920,20,-60,700};f.caret={-650,35,-649,57};
    RECT line=readingLine(f,{-80,220},1);
    CHECK(line.right-line.left==108&&line.bottom-line.top==24&&line.top==34);
    f.caret={};
    auto retained=readingLine(f,{-70,60},1,line);
    CHECK(EqualRect(&line,&retained));
    CHECK(!usableField(readingLine(f,{120,80},1)));
    auto fallback=readingLine(f,{-700,200},2);
    CHECK(fallback.right-fallback.left==216&&fallback.bottom-fallback.top==48);

    // Exactly 10% coverage to enter and 3% to retain. Source pixels
    // stay untouched, including antialiasing on the rim of the sprite.
    std::array<Color,100> pixels{};
    RECT band{-64,10,-54,20};POINT at{-64,10};
    auto cover=[&](bool held){
        return PetOpacity::covers(band,at,pixels.data(),10,10,held);
    };
    std::fill_n(pixels.begin(),9,0x80000000);
    CHECK(!cover(false)&&cover(true));
    pixels[9]=0x7f000000;CHECK(!cover(false));
    pixels[9]=0x80000000;CHECK(cover(false));
    CHECK(!PetOpacity::covers(band,{42,10},pixels.data(),10,10,false));
    CHECK(!PetOpacity::covers(band,{-55,10},pixels.data(),10,10,false));
    for(int hz:{30,60,120,144,240,540}){
        PetOpacity fade;int flips=0;bool was=false;
        for(int i=0;i<=hz*2;++i){
            double t=double(i)/hz;
            bool mask=t<1.2&&i%5!=3;
            int v=fade.update(t,mask,false);
            CHECK(v>=58&&v<=255);
            if(i==0)CHECK(v==255);
            if(t>=.075&&t<1.20)CHECK(v<64);
            if(was!=(v<128))++flips;
            was=v<128;
            if(t>1.55)CHECK(v==255&&!fade.moving());
        }
        CHECK(flips==2);
    }
    std::puts("PASS: caret, hidden caret, negative origin, coverage thresholds, IME gaps and continuous fade.");
    return 0;
}

// Measure the rendered silhouette, including transparent margins and
// negative desktop coordinates. Opacity must not change the walking path.
static int testTextSilhouette(){
    int covered=0,clear=0;
    for(float scale:{1.f,1.5f})for(int dir=0;dir<8;++dir){
        V at{-960,524};
        FieldInfo field;
        field.edit=true;field.field={-1240,480,-680,568};
        field.caret={-960,524-rnd(11*scale),-958,524+rnd(11*scale)};
        DesktopTrace d(at,pi*dir/4,84,scale),control(at,pi*dir/4,84,scale);
        control.app.config.fadeText=false;
        RECT zone=protectedText(field,point(at),d.app.monitor.work,scale,d.size);
        for(int i=0;i<96;++i){
            d.frame(i/120.);control.frame(i/120.);
        }
        for(auto* track:{&d,&control}){
            auto& w=track->app.writing.s;
            w.box=zone;w.line=readingLine(field,point(at),scale);
        }
        auto& image=d.app.pet.frame;
        CHECK(image.resize(352,352)&&control.app.pet.frame.resize(352,352));
        int lowest=255;
        bool hadCover=false;
        for(int i=0;i<=192;i++){
            double t=.8+i/120.;
            d.frame(t,zone);control.frame(t,zone);
            CHECK((control.center-d.center).len()<.0001f);
            if(i%2)continue;
            POINT origin=point(d.center-V{176,176});
            d.app.artist.paint(image.pixels,352,352,d.px,d.center-vec(origin),d.pose,d.app.config.style(),true,true);
            BYTE alpha=d.app.petAlpha(t,origin,d.pose);
            if(i==0)hadCover=d.app.opacity.obscured;
            if(hadCover&&i==6)CHECK(alpha<128);
            if(i>=174)CHECK(alpha==255);
            std::copy_n(image.pixels,352*352,control.app.pet.frame.pixels);
            CHECK(control.app.petAlpha(t,origin,control.pose)==255);
            lowest=std::min(lowest,int(alpha));
        }
        CHECK(d.app.space.stage==TextSpace::Parked);
        if(hadCover){++covered;CHECK(lowest<=64);}
        if(lowest==255)++clear;
    }
    printf("Painted text lines: %d initially covered, %d clear throughout.\n",covered,clear);
    CHECK(covered&&clear);
    return 0;
}

// No settings file is touched here. Exercise the same commands as both
// the panel and tray, including a manual pause under a presentation.
static int testWorkModes(){
    App app;app.test=true;app.config.mode=2;
    app.config.sound=app.config.keyFx=app.config.shake=app.config.volume=app.config.roll=true;
    app.motion.start(0,{32,32});
    app.react(Shortcut::Find,.05,false);
    CHECK(app.keys.active(.15));
    app.doPanel(Panel::Work1+1);
    CHECK(app.workMode()==WorkMode::Precision&&!app.config.pointerMode()&&!app.suspended());
    CHECK(app.config.mode==2&&!app.keys.active(.16));
    app.react(Shortcut::Paste,.2,false);
    app.wheel(.6,120,{32,32});
    CHECK(!app.keys.active(.26)&&app.motion.rolled<0);
    app.mainMessage(nullptr,WM_VOLUME_EVENT,1,0);CHECK(app.motion.called<0);
    Pose p;p.gripping=true;
    CHECK(app.petAlpha(.8,{},p)==255&&app.petAlpha(.89,{},p)<64);
    app.doPanel(Panel::Work1+2);
    CHECK(app.presenting&&app.suspended()&&app.panel.presenting&&!app.paused);
    CHECK(app.opacity.value==1&&!app.cue.mode);
    app.mainMessage(nullptr,WM_HOTKEY,1,0);
    CHECK(!app.presenting&&!app.suspended()&&app.workMode()==WorkMode::Precision);
    app.togglePause();CHECK(app.paused);
    app.doPanel(Panel::Work1+2);app.togglePause();
    CHECK(app.paused&&!app.presenting&&app.suspended());
    app.doPanel(Panel::Work1);CHECK(app.paused&&app.workMode()==WorkMode::Daily);
    app.togglePause();CHECK(!app.suspended()&&app.config.pointerMode()==2);
    CHECK(app.config.sound&&app.config.roll&&app.config.shake&&app.config.volume&&app.config.keyFx);
    CHECK(app.petAlpha(1.1,{},p)==255);
    for(int i=0;i<int(shortcuts.size());++i){
        double t=2+i;
        app.doPanel(Panel::KeyToggle1+i);
        CHECK(!app.config.allows(shortcuts[i].action));
        app.react(shortcuts[i].action,t,false);
        CHECK(!app.keys.active(t));
        app.doPanel(Panel::KeyToggle1+i);
        app.react(shortcuts[i].action,t,false);CHECK(app.keys.active(t));
        app.doPanel(Panel::KeyToggle1+i);CHECK(!app.keys.active(t+.1));
        app.doPanel(Panel::KeyToggle1+i);
    }
    for(int i=0;i<int(shortcuts.size());++i)app.doPanel(Panel::KeyToggle1+i);
    CHECK(app.config.keyFx&&!app.config.reactions());
    app.doPanel(Panel::KeyToggle1);
    CHECK(app.config.reactions()&&app.config.allows(shortcuts[0].action));
    app.doPanel(Panel::MarkerEdit);CHECK(app.panel.editingMarker==2&&!app.panel.focus);
    app.doPanel(Panel::MarkColor1+2);app.doPanel(Panel::MarkSize1+2);
    app.doPanel(Panel::EditDot);app.doPanel(Panel::MarkColor1+4);
    CHECK(app.config.dot.color==4&&app.config.dot.size==1&&app.config.paw.color==2&&app.config.paw.size==2);
    app.doPanel(Panel::MarkerReset);CHECK(!app.config.dot.color&&app.config.paw.color==2);
    app.doPanel(Panel::MarkerDone);CHECK(!app.panel.editingMarker&&!app.writeDue);
    app.doPanel(Panel::FadeText);app.doPanel(Panel::SleepEyes);
    CHECK(!app.config.fadeText&&!app.config.sleepLook);
    app.doPanel(Panel::Reset);
    CHECK(app.config.pet==defaultPet&&!app.config.mode&&app.config.fadeText&&app.config.sleepLook&&app.config.dot.size==1);
    std::puts("PASS: manual pause, presentation, precision overrides, shortcut opt-outs and two marker profiles.");
    return 0;
}

static int testMarkerAppearance(App& app,POINT at){
    int samples=0;
    auto& m=app.mark;
    for(int mode:{1,2})for(int size=0;size<int(std::size(markerSizes));++size)
    for(float dpi:{1.f,1.5f,2.f,3.f})for(bool pressed:{true,false}){
        std::vector<Color> prior;
        for(int color=0;color<int(std::size(markerColors));++color){
            MarkerStyle look{size,color};
            CHECK(m.draw(at,mode,dpi,pressed,1,0,look));
            auto pixels=m.layer.frame.pixels;
            int n=m.span;
            RECT rc{};CHECK(GetWindowRect(m.layer.window,&rc));
            CHECK(n%2==1&&rc.left+n/2==at.x&&rc.top+n/2==at.y);
            CHECK((pixels[n*n/2]>>24)>240);
            for(int j=0;j<n;++j){
                CHECK(!pixels[j]&&!pixels[n*(n-1)+j]);
                CHECK(!pixels[j*n]&&!pixels[j*n+n-1]);
            }
            CHECK(prior.empty()||std::memcmp(prior.data(),pixels,4*n*n));
            prior.assign(pixels,pixels+n*n);++samples;
        }
    }
    m.layer.hide();
    printf("PASS: %d marker changes, stationary hotspot, no cropped edges.\n",samples);
    return 0;
}
