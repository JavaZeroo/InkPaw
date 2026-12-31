#pragma once
// The final rig is what goes to the artist. Compare in physical desktop
// pixels at full precision, separately for the declared contacts and for
// visibly flat pads, so a silent contact reset cannot hide a slide.
struct TractionMeter {
    static constexpr float limit=.0025f;
    struct Foot { V last{},anchor{},flatStart{};bool pin=false,flat=false; };
    Foot feet[4]{};
    void start(){for(auto& f:feet)f={};}
    int frames=0,locks=0,flats=0,bad=0,slides=0,landings=0;
    int spans=0,spanBad=0;
    float peak=0,flatPeak=0,spanPeak=0,stretch=0;
    bool stable()const{return !bad&&!slides&&!spanBad;}
    void observe(const Pose& p,Pet kind,V c,float px,int scene,double t){
        Rig rig(p,kind);++frames;
        for(const auto& leg:rig.feet){
            int i=(leg.front?0:2)+int(leg.side<0);
            Foot& f=feet[i];
            V toe=c+rig.screen(leg.pad)*(px/56.f);
            bool pin=p.ground.contact[i].support;
            // Both flat-pad checks deliberately ignore the action labels.
            // A wrist can already be flat while the shoulder rebounds.
            bool flat=rig.air<.0005f&&std::abs(leg.pad.z-3.42f)<.0005f;
            if(pin&&!f.pin){f.anchor=toe;++landings;}
            if(pin&&f.pin){
                float d=(toe-f.anchor).len();
                if(d>limit&&bad++<4)
                    printf("Anchor %.6f px scene %d t %.5f foot %d pos %.1f,%.1f\n",d,scene,t,i,c.x,c.y);
                peak=std::max(peak,d);++locks;
            }
            // Support can toggle during a single flat interval. Measure
            // each later frame against both the previous and first frame.
            if(flat&&!f.flat){f.flatStart=toe;++spans;}
            if(flat&&f.flat){
                float d=(toe-f.last).len();
                if(d>limit&&slides++<4)
                    printf("Flat %.6f px scene %d t %.5f foot %d pin %d->%d grip %.5f sit %.4f down %.4f air %.6f fall %.4f ball %.4f\n",
                           d,scene,t,i,f.pin,pin,p.drag,p.sit,p.down,rig.air,p.fall,p.ball);
                flatPeak=std::max(flatPeak,d);++flats;
                float span=(toe-f.flatStart).len();
                if(span>limit)++spanBad;
                spanPeak=std::max(spanPeak,span);
            }
            if(pin)stretch=std::max(stretch,std::abs(leg.pad.f-leg.root.f));
            f.last=toe;f.pin=pin;f.flat=flat;
        }
    }
    int report(const char* label)const{
        printf("%s: %d frames, %d landings, %d anchor checks, %d flat pairs, %d flat spans. "
               "Anchor / pair / span maximum %.7f / %.7f / %.7f physical px, %d / %d / %d slips, support reach %.2f.\n",
               label,frames,landings,locks,flats,spans,peak,flatPeak,spanPeak,bad,slides,spanBad,stretch);
        CHECK(frames>0&&landings>0&&spans>0&&locks>frames/3&&flats>frames/3);
        CHECK(stable());
        return 0;
    }
};

static int testFlatSpans(){
    // One rig unit equals one physical pixel. Keep the other three pads
    // pinned so the anchor and pair checks have valid coverage throughout.
    Pose p=sample(Idle,0,0);
    for(auto& contact:p.ground.contact)contact.support=true;
    auto& paw=p.ground.contact[0];
    TractionMeter drift,lift;
    for(int frame=0;frame<4;++frame){
        paw.shift.x=.001f*frame;
        paw.support=frame%2==0;
        drift.observe(p,Ink,{},56,0,frame/120.);
        CHECK(drift.stable()==(frame<3));
        if(frame<3)lift.observe(p,Ink,{},56,0,frame/120.);
    }
    CHECK(drift.spans==4&&drift.flats==12&&drift.locks==9);
    CHECK(!drift.bad&&!drift.slides&&drift.spanBad==1);
    CHECK(std::abs(drift.flatPeak-.001f)<.00001f&&std::abs(drift.spanPeak-.003f)<.00001f);

    // Lift just the drifting foot before the fourth frame, then plant
    // it elsewhere. Only this foot may acquire a new flat reference.
    paw.rise=1;
    lift.observe(p,Ink,{},56,0,3./120);
    paw.rise=0;paw.shift.x=8;
    lift.observe(p,Ink,{},56,0,4./120);
    lift.observe(p,Ink,{},56,0,5./120);
    CHECK(lift.stable()&&lift.spans==5&&lift.flats==18);
    CHECK(std::abs(lift.spanPeak-.002f)<.00001f);
    printf("Flat drift self-test: %.7f px per frame, %.7f px on frame 4, lift reset verified.\n",
           drift.flatPeak,drift.spanPeak);
    return 0;
}

[[maybe_unused]] static int testMixedTraction(){
    CHECK(testFlatSpans()==0);
    TractionMeter totals[6];int paths=0,recalls=0,parks=0,over=0,notHome=0;
    int held=0,free=0,pulls=0,landed=0;
    float worst=0;
    for(int mode=0;mode<6;++mode)
    for(int hz:{30,60,120,165,240,540})for(int pref:{easyFollow,autoFollow,quickFollow,0,1200,2400})
    for(float size:{40.f,84.f,208.f})for(float scale:{1.f,1.5f,2.f}){
        Monitor mon;mon.dpi=scale;
        mon.screen=mon.work={-7000,-3000,7000,3000};
        Motion m;Follow f;TextSpace space;ShortcutPlayer keys;
        Pet kind=Pet(paths%PetCount);
        V a{-270,204},last{};
        m.start(0,a,pi/2);m.rest=2;m.response=paths%3;m.allowShake=false;
        totals[mode].start();
        uint32_t seed=uint32_t(paths+317);
        f.steps.seed=seed;
        double t=0,prior=-1;float end=mode==3?11.f:6.5f;
        for(int frame=0;t<end;++frame){
            float u=float(t);
            auto event=[&](double at){return prior<at&&t>=at;};
            bool busy=false,resume=false;
            V offset{};RECT box{};float zoom=1;int speed=pref;
            if(mode==0){
                // Capped fast lateral and diagonal pulls including a
                // turn, a hold and a release into a reverse chase.
                float v=std::clamp((u-.48f)*26.f,0.f,10.f);
                v-=std::clamp((u-3.f)*3.3f,0.f,5.1f);
                offset={v,1.1f*std::sin(v*.44f)};
                if(event(.30))m.button(t,1,true,a);
                if(event(4.62))m.button(t,1,false,a+offset*(size*scale));
                if(u>4.65f)offset.x-=std::clamp((u-4.65f)*22,0.f,6.f);
            }else if(mode==1){
                // Combined pointer warps, stops, hotkeys, taps and an
                // interruption during the approach, at uneven frame times.
                if(u>.25f&&u<3.8f){
                    float w=(u-.25f)*3.55f;
                    offset={6*std::sin(w),3.5f*std::sin(w*1.72f)};
                }
                for(int j=1;j<=8;j++)if(event(j*.45))keys.play(Shortcut(j),t,j%2?1.f:-1.f);
                for(int j=0;j<3;j++)if(event(.6+j*1.25)){
                    int bit=1<<j;
                    m.button(t,bit,true,a+offset*(size*scale));
                    m.button(t+.00001,bit,false,a+offset*(size*scale));
                }
            }else if(mode==2){
                // Spin, belly roll, call, loading, and return to rest.
                if(event(.17))m.shake(t,Purr);
                if(event(1.52))m.shake(t,Dizzy);
                if(event(3.25))m.scroll(t,-120);
                if(event(3.63))m.scroll(t,120);
                if(event(4.12))m.voice(t);
                busy=u>4.62f&&u<5.22f;
                if(u>4.3f)offset={std::clamp((u-4.3f)*9,0.f,3.9f),.1f};
            }else if(mode==3){
                // Start asleep in a text field. Move clear with no
                // cursor input, then return on a real move or tap.
                if(u>4.6f&&u<7.7f){
                    POINT pt=point(a);LONG r=rnd(370*scale),h=rnd(44*scale);
                    box={pt.x-r,pt.y-h,pt.x+r,pt.y+h};
                }
                if(u>=7.7f){
                    if(paths%2)offset={2.6f,0};
                    else if(event(7.7)){
                        m.button(t,1,true,a);m.button(t+.00001,1,false,a);
                    }
                    resume=true;
                }
            }else if(mode==4){
                // Cross a screen boundary twice and resize while moving.
                if(event(.75)||event(2.14))f.changeScreen();
                mon.dpi=u>.75f&&u<2.14f?2.5f-scale*.5f:scale;
                offset.x=std::clamp((u-.25f)*11.f,0.f,9.f)-std::clamp((u-1.82f)*14.f,0.f,8.8f);
                offset.y=1.57f*std::sin(offset.x*.81f);
                zoom=1-.48f*gate(1.05f,1.27f,1.65f,2.14f,u);
                if(u>1.02f&&u<1.99f)speed=quickFollow;
                if(u>2.05f&&u<2.32f)speed=easyFollow;
            }else{
                // Fixed speed and a one-pixel ripple on a stopped drag.
                float x=std::clamp((u-.20f)*3.4f,0.f,3.4f);
                offset={x,0};
                if(event(.12))m.button(t,1,true,a);
                if(event(3.2))m.button(t,1,false,a+offset*(size*scale));
                if(u>1.38f&&u<3.1f)offset.x+=(frame%2?1.f:-1.f)/(size*scale);
                speed=350;
            }

            V at=vec(point(a+offset*(size*scale)));
            float px=size*mon.dpi*zoom;
            Pose p=f.sample(m,t,at,mon.dpi,busy,size*zoom,speed);
            space.prepareAction(t,p,m);
            V c=f.next(t,at,p,mon,px,kind,false);
            c=space.place(t,at,c,px,mon.dpi,mon.work,box,resume,p,m,mode==3&&event(7.7));
            p.keys=keys.frame(t);
            px*=space.renderScale;
            c=f.finish(t,c,at,p,mon,px,kind,space.stage==TextSpace::Following);
            totals[mode].observe(p,kind,c,px,mode,t);
            if(mode==3){
                if(event(7.55)){
                    if(space.stage==TextSpace::Parked&&!TextSpace::overlaps(c,px,box))++parks;
                }
                if(event(10.85)&&space.stage==TextSpace::Following&&!f.between&&!f.pursuit.behind)++recalls;
            }
            if(mode==0&&p.gripping){
                if(p.drag>.99f)++held;
                if(p.drag<.01f&&p.step>.8f)++free;
                if(p.ground.hauling&&p.pull>.2f){
                    ++pulls;
                    for(int i:{2,3})if(p.ground.contact[i].support)++landed;
                }
            }
            if(frame){
                float dt=float(t-prior);
                V delta=c-last;
                float d=delta.len();
                if(d>.001f){
                    float safe=px*RunningGait::travelBudget(p.maxPace,std::min(dt,.09f),forward(p.yaw),delta/d);
                    worst=std::max(worst,d-safe);
                    if(d>safe+.003f&&over++<6)
                        printf("Speed exceeded #%d at %.5f (%.5f / %.5f) size %.0f zoom %.2f\n",mode,t,d,safe,size,zoom);
                }
            }
            last=c;prior=t;
            seed=seed*1664525u+1013904223u;
            double period=1./hz;
            if(mode==1||mode==4){
                period*=.74+.52*(seed>>16)/65536.;
                if(frame%89==73)period+=.036;
                if(frame%313==112)period+=.157;
            }
            t+=period;
        }
        if((f.between||f.pursuit.behind)&&notHome++<5)
            printf("Late #%d at %.5f speed %d size %.0f, gap %.2f px.\n",mode,t,pref,size,(f.pursuit.target-f.pursuit.center).len());
        ++paths;
    }
    printf("Mixed paths %d, speed excess %.6f px, %d over, %d late. Typing %d parks / %d returns. Drag %d grips, %d chase, %d pulls, %d rear supports.\n",
           paths,worst,over,notHome,parks,recalls,held,free,pulls,landed);
    const char* label[]={"Hold & release","Actions & stalls","Roll & shake","Text & sleep","Screen & zoom","Tremor during grip"};
    int errors=0;
    for(int i=0;i<6;i++)errors+=totals[i].report(label[i]);
    CHECK(!errors&&!over&&!notHome);
    CHECK(parks==paths/6&&recalls==parks&&held&&free&&pulls&&landed>pulls/6);
    return 0;
}

[[maybe_unused]] static int testPlaygroundTraction(){
    TractionMeter meter;
    for(int hz:{30,60,120,240})for(int preset:speedLimits)
    for(int action=0;action<Playground::count;++action){
        Settings cfg;cfg.maxSpeed=preset;
        meter.start();
        Playground pg;pg.reset(0);pg.advance(0,cfg);
        pg.choose(action,.05);
        for(int j=1;j<3*hz;++j){
            double t=.05+double(j)/hz;
            pg.advance(t,cfg);
            meter.observe(pg.pose,Ink,pg.position,pg.size,action,t);
        }
    }
    return meter.report("Playground");
}

[[maybe_unused]] static int testLandingAfterTap(){
    TractionMeter meter;
    int paths=0;
    for(int hz:{30,60,90,120,165,240,540})for(int pref:speedLimits)
    for(float size:{40.f,84.f,208.f})for(int bit:{1,2,4})for(int offset:{-3,0,4}){
        Monitor mon;mon.screen=mon.work={-9000,-8500,9100,9500};
        V base{210,540};
        Motion m;Follow f;m.start(0,base,pi*.5f);
        meter.start();
        int event=rnd((74.f+offset)*hz/120);
        for(int j=-rnd(hz*.3f);j<3*hz;++j){
            double t=double(j+rnd(hz*.3f))/hz;
            float u=float(j)/hz-.25f;
            float x=std::clamp(u*1700,0.f,739.f);
            V at=vec(point(base+V{x,72*std::sin(x*.0085f)}));
            if(j==event){
                m.button(t,bit,true,at);m.button(t+.0001,bit,false,at);
            }
            auto p=f.sample(m,t,at,1,false,size,pref);
            V c=f.next(t,at,p,mon,size,Ink);
            meter.observe(p,Ink,c,size,10,t);
        }
        ++paths;
    }
    printf("Tap and rebound: %d paths.\n",paths);
    return meter.report("Tap after chase");
}

// Simulate the integer origin of the Windows layered surface. The subpixel
// remainder stays inside the bitmap. Verify both the rendered ink and the
// projected anchor when the window moves by a different whole pixel count.
[[maybe_unused]] static int testRasterTraction(){
    int frames=0,locked=0,visible=0,relocations=0;
    float peak=0;
    for(Pet kind:{Ink,Tabby})for(float size:{40.f,84.f,208.f})for(int pref:speedLimits)
    for(int angle:{90,27,-90}){
        Monitor mon;mon.screen=mon.work={-6400,-4500,6400,4500};
        mon.dpi=size==84?1.5f:1.f;
        float pixels=size*mon.dpi;
        int half=int(std::ceil(57*pixels/56))+5;
        int up=int(std::ceil(70*pixels/56))+4,below=int(std::ceil(50*pixels/56))+4;
        int w=2*half,h=up+below;
        std::vector<Color> bitmap(w*h);
        Artist artist;Style style;style.pet=kind;
        Motion m;Follow follow;
        V origin{-951,-437};
        m.start(0,origin,angle*pi/180);
        V screen[4]{},prior{};
        bool planted[4]{};
        for(int j=0;j<216;++j){
            double t=j/120.;
            float u=float(t);
            float distance=std::clamp((u-.075f)*13,0.f,4.3f)-std::clamp((u-.77f)*10,0.f,2.65f);
            V mouse=vec(point(origin+forward(angle*pi/180)*(pixels*distance)));
            Pose p=follow.sample(m,t,mouse,mon.dpi,false,size,pref);
            V center=follow.next(t,mouse,p,mon,pixels,kind);
            V corner=vec(point(center))-V{float(half),float(up)};
            artist.paint(bitmap.data(),w,h,pixels,center-corner,p,style);
            Rig rig(p,kind);
            for(auto& leg:rig.feet){
                int i=(leg.front?0:2)+int(leg.side<0);
                bool grounded=p.ground.contact[i].support;
                if(grounded){
                    V uv=artist.canvas.pix(rig.screen(leg.pad));
                    V pt=corner+uv;
                    int x=int(std::floor(uv.x)),y=int(std::floor(uv.y));
                    CHECK(x>=0&&x<w&&y>=0&&y<h);
                    // The actual pad, not a point in transparent padding.
                    CHECK((bitmap[y*w+x]>>24)>=245);
                    ++visible;
                    if(planted[i]){
                        float error=(pt-screen[i]).len();
                        peak=std::max(peak,error);
                        CHECK(error<.0025f);
                        if((corner-prior).len()>.5f)++relocations;
                        ++locked;
                    }else screen[i]=pt;
                }
                planted[i]=grounded;
            }
            prior=corner;++frames;
        }
    }
    printf("Raster: %d frames, %d opaque support centers, %d anchor checks, %d crossing integer windows. Maximum displacement %.7f physical px.\n",
        frames,visible,locked,relocations,peak);
    CHECK(relocations>frames/3&&locked>frames);
    return 0;
}
