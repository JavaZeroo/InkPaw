// Render the same engine that runs on the desktop, with scripted input only.
// No screen capture, clipboard access, input injection or user settings.
#include "application.hpp"
#include "run-coverage.hpp"
#include <cstdio>
#include <fcntl.h>
#include <io.h>
using namespace ink;

namespace {
constexpr Color green=0x15533e,dark=0x15352e,paper=0xfaf7ed,cream=0xfffefa;
constexpr Color leaf=0xd5edcf,accent=0xec9a3c;
struct KeyFrame {
    int tick;
    Shortcut action;
    const wchar_t* label;
};
constexpr KeyFrame shortcuts[]={
    {20,Shortcut::Copy,L"Ctrl + C"},{156,Shortcut::Paste,L"Ctrl + V"},
    {216,Shortcut::Paste,L"Ctrl + V"},{308,Shortcut::Save,L"Ctrl + S"}
};

// One leg of the journey lasts 2.5 s. Only the mouse is choreographed.
// The desktop follower handles the turn, stride changes, brake and tap.
constexpr int legTicks=240,departure=20,arrival=136,tap=185;
float travel(int tick,int duration,int ramp){
    float x=std::clamp(float(tick),0.f,float(duration));
    float edge=std::min(x,duration-x);
    float easeIn=edge<ramp?edge*edge/(2*ramp):edge-ramp*.5f;
    float u=easeIn/(duration-ramp);
    return x<duration*.5f?u:1-u;
}
struct Story {
    App app;
    V origin{960,600},pointer{},center{};
    Pose pose;
    float size=84;
    int tick=-84;
    RunCoverage legs[2];
    std::array<V,4> firstLanding{};
    bool checkLoop(V pos,float renderedSize,bool first){
        // This clip begins and ends at rest. Check the actual exported
        // frames, including the join where the GIF player wraps to frame 0.
        Rig rig(pose,Ink);
        for(auto& leg:rig.feet){
            int i=(leg.front?0:2)+int(leg.side<0);
            V toe=pos+rig.screen(leg.pad)*(renderedSize/56.f);
            if(first)firstLanding[i]=toe;
            else if((toe-firstLanding[i]).len()>.0025f)return false;
        }
        return true;
    }
    void reset(Pet kind,float heading,V start={960,600}){
        origin=pointer=start;
        app.test=true;
        app.config.pet=kind;app.config.mode=1;app.config.size=84;app.config.response=2;
        app.config.shake=app.config.sound=false;
        app.config.keyFx=true;app.config.maxSpeed=quickFollow;
        app.monitor.work=app.monitor.screen={0,0,1920,1080};app.monitor.hz=120;
        app.motion.start(0,start,heading);
        app.follow.steps.seed=111;
    }
    void advance(int scene,int until,int period){
        for(;tick<=until;++tick){
            int f=tick%period;
            double t=(tick+84)/120.;
            auto click=[&](int at){
                if(f==at||f==at+9)app.mouseButton(t,1,f==at,pointer);
            };
            RECT field{};
            if(scene==0){
                // Repeat the same random stride sequence at rest on each
                // GIF loop. Within the run the normal variation is intact.
                if(!f)app.follow.steps.seed=111;
                float u=travel(f%legTicks-departure,arrival-departure,20);
                if(f>=legTicks)u=1-u;
                pointer=origin+vec(point({586*u,0}));
                click(tap);click(legTicks+tap);
            }else if(scene==1){
                // Slow one-pixel drag, then loop back around the landing spot.
                constexpr int finish=265;
                float pull=travel(f-24,finish-24,24);
                float back=sm(finish+64,finish+166,float(f));
                float approach=sm(finish+174,finish+237,float(f));
                pointer=origin+vec(point({138*pull-191*back+53*approach,
                                          9*(pull-back)-26*(back-approach)}));
                if(f==24||f==finish+16)app.mouseButton(t,1,f==24,pointer);
            }else if(scene==2){
                // Two upward IME selections on a synthetic bottom field.
                // Use the same hit areas and avoidance path as the desktop.
                auto& edit=app.writing.s;
                if(f>=36&&f<496){
                    FieldInfo info;info.edit=true;
                    info.field={680,574,1240,626};
                    LONG x=f<260?960:1012;
                    info.caret={x,586,x+2,614};
                    field=protectedText(info,point(origin),app.monitor.work,1,84,&edit.targets);
                    edit.line=readingLine(info,point(origin),1);
                }
                edit.box=field;
                app.writing.departed=f==496;
                float first=sm(161,205,float(f))-sm(234,267,float(f));
                float second=sm(330,375,float(f))-sm(404,445,float(f));
                pointer=origin+vec(point({66*first+118*second,-64*(first+second)}));
                click(214);click(384);
            }else if(scene==3){
                for(auto key:shortcuts)if(f==key.tick)app.react(key.action,t,false);
            }
            float zoom=1;
            center=app.advancePet(t,pointer,84,zoom,false,field,pose);
            size=84*zoom*app.space.renderScale;
            if(scene==0&&tick>=period)legs[f/legTicks].observe(pose);
        }
    }
};

struct Film {
    int w=0,h=0;
    Surface background,frame,pet,marker;
    Canvas dot;
    Story story;
    MailTheme sea;
    bool setup(int id,int width,int height){
        w=width;h=height;
        if(!background.resize(w,h)||!frame.resize(w,h))return false;
        if(id==0||id==5){
            sea=MailTheme::read(L"themes\\sea.inkpaw");
            if(!sea.custom)return false;
        }
        Painter g(background.dc,1);
        g.g.Clear(Painter::rgb(paper));
        if(id==0){
            story.reset(Ink,-pi*.5f,{660,600});
            story.app.config.mail=true;
            story.app.config.theme=sea;
            story.app.config.mode=2;
            story.app.config.rest=12;
            trail(g);
        }else if(id==1){
            story.reset(Brown,pi*.5f);
            for(int x=18;x<w;x+=30)for(int y=16;y<h;y+=30)g.disk(x,y,1.35f,0xdddcca);
            g.spark(68,58,12,accent);g.spark(326,61,9,green);
        }else if(id==2){
            story.reset(Ink,-.36f);
            story.app.monitor.work.bottom=634;
            story.app.config.avoidText=true;
            g.g.Clear(Painter::rgb(0xe1eee6));
            for(int x=13;x<w;x+=24)for(int y=16;y<205;y+=24)g.disk(x,y,1.2f,0xc6dece);
            g.fill({15,210,354,46},cream,12,0x8cb5a0,1.5f);
            g.line(342,227,348,233,green,2);
            g.line(348,233,342,239,green,2);
        }else if(id==3){
            story.reset(Tabby,-.37f);
            g.g.Clear(Painter::rgb(0xffefd6));
            g.spark(84,80,12,accent);g.spark(320,149,16,accent);
        }else if(id==4||id==5){
            story.reset(Ink,0);
            for(int i=0;i<PetCount;i++){
                float x=67.5f+i*135;
                g.disk(x,79,51,(i%2)?0xf7e6c8:leaf);
                g.label(petNames[petOrder[i]],{x-60,141,120,36},20,dark,true,1);
            }
        }else return false;
        return true;
    }
    // A fixed backdrop keeps movement relative to the ground easy to see.
    void trail(Painter& g){
        constexpr Color sky=0xfff5de,pine=0x133f39,orange=0xf79d55;
        g.g.Clear(Painter::rgb(sky));
        g.disk(658,133,54,0xffc777);
        auto cloud=[&](float x,float y,float k){
            g.disk(x,y,15*k,cream);g.disk(x+20*k,y-5*k,20*k,cream);
            g.disk(x+45*k,y,12*k,cream);g.fill({x-24*k,y,91*k,14*k},cream,9*k);
        };
        cloud(444,125,.93f);cloud(555,98,.64f);cloud(743,138,.89f);
        for(float x:{548.f,577.f,614.f}){
            float y=x==577?52:66;
            g.line(x-7,y-4,x,y,0x347c70,2.3f);
            g.line(x,y,x+7,y-4,0x347c70,2.3f);
        }
        auto hill=[&](float x,float y,float rx,float ry,Color col){
            gd::SolidBrush paint(Painter::rgb(col));g.g.FillEllipse(&paint,x-rx,y,2*rx,2*ry);
        };
        hill(90,109,297,133,0xc8ded0);hill(545,148,430,107,0xc8ded0);
        hill(944,102,336,147,0xc8ded0);
        hill(295,145,275,105,0x90bfa7);hill(780,167,286,117,0x90bfa7);
        hill(1040,135,164,114,0x90bfa7);
        auto tree=[&](float x,float y,float k,Color c){
            g.line(x,y,x,y-54*k,c,4*k);
            for(int j=0;j<3;j++){
                float d=(16-j*3)*k,base=y-(12+j*14)*k;
                g.tri({x-d,base},{x+d,base},{x,base-25*k},c);
            }
        };
        for(float x:{23.f,55.f,89.f,349.f,369.f,814.f,834.f,988.f,1021.f,1062.f})
            tree(x,204,.51f+.95f*std::abs(x-540)/540,0x55977e);
        hill(25,179,297,64,0x377a68);hill(900,197,463,71,0x55977e);
        hill(1062,167,226,77,0x377a68);
        for(float x:{25.f,36.f,72.f,255.f,654.f,849.f,902.f,1023.f,1051.f}){
            float y=204+5*std::sin(x);
            g.disk(x,y,3,0xffce75);g.line(x+6,y+3,x+9,y-2,0xc7e4b9,2);
        }
        g.fill({0,215,1088,129},0xfff4db);
        g.fill({0,215,1088,7},0xf7dca8);
        for(int i=0;i<20;i++){
            float x=24+i*55,y=297+std::sin(i*5.f)*6;
            g.line(x,y,x+12+5*std::cos(float(i)),y,0xeed4a2,3);
        }
        g.fill({0,320,1088,24},0x84b59b);
        g.fill({0,325,1088,19},pine);
        for(float x:{31.f,60.f,420.f,441.f,949.f,1028.f,1047.f}){
            g.line(x,324,x-4,314,pine,3);g.line(x,324,x+6,318,pine,3);
        }
        for(float x:{49.f,431.f,1016.f}){
            g.line(x,324,x,308,pine,3);
            for(int i=0;i<5;i++)g.disk(x+5*std::cos(tau*i/5),306+5*std::sin(tau*i/5),4,orange);
            g.disk(x,306,3,cream);
        }
        g.fill({42,39,52,35},pine,6);
        g.line(45,44,68,59,cream,2.5f);g.line(68,59,91,44,cream,2.5f);
        g.disk(68,58,6,orange);
        g.label(L"墨爪",{104,18,138,75},48,pine,true);
        g.label(L"InkPaw",{217,18,238,75},45,pine,true);
        g.fill({416,40,96,34},0xffd18c,17);
        g.label(L"v1.20.0",{416,39,96,34},18,pine,true,1);
    }
    void trailAction(int tick){
        Painter g(frame.dc,1);
        constexpr Color pine=0x133f39;
        int f=tick%legTicks;
        // These cues show the input. The pet brakes under its own inertia.
        int active=f>=tap&&f<tap+38?2:f>=departure&&f<arrival?0:1;
        const wchar_t* actions[]={L"RUN",L"STOP",L"TAP"};
        for(int i=0;i<3;++i){
            float x=788+86*i;
            if(i==active)g.fill({x,37,80,39},pine,19.5f);
            g.label(actions[i],{x,36,80,39},19,i==active?cream:pine,true,1);
        }
    }
    void over(const Surface& src,V where){
        BLENDFUNCTION blend{AC_SRC_OVER,0,255,AC_SRC_ALPHA};
        GdiAlphaBlend(frame.dc,rnd(where.x)-src.width/2,rnd(where.y)-src.height/2,
                      src.width,src.height,src.dc,0,0,src.width,src.height,blend);
    }
    void drawPet(V location,float size,const Pose& pose,Style style){
        int x=rnd(size*1.15f)+6,y=rnd(size*1.39f)+6;
        if(!pet.resize(x*2,y*2))std::abort();
        V local=V{float(x),float(y)}+location-vec(point(location));
        story.app.artist.paint(pet.pixels,pet.width,pet.height,size,local,pose,style);
        over(pet,location);
    }
    bool output(int scene,int f,int period,bool last){
        BitBlt(frame.dc,0,0,w,h,background.dc,0,0,SRCCOPY);
        if(scene==4||scene==5){
            for(int i=0;i<PetCount;++i){
                float yaw=(i<4?1.f:-1.f)*(.15f+.16f*(i%2));
                float x=67.5f+i*135;
                Style style{petOrder[i]};
                Pose pose=sample(Sit,.07f,yaw);
                if(scene==5){
                    // The staggered swatch change is a demonstration. All
                    // pets share a single installed palette on the desktop.
                    float u=float(f)/period;
                    float offset=.038f*i;
                    float wash=sm(.04f+offset,.115f+offset,u)
                              -sm(.55f+offset,.625f+offset,u);
                    style.mail=true;
                    style.leather=tint(style.leather,sea.leather,wash);
                    style.trim=tint(style.trim,sea.trim,wash);
                    style.flap=tint(style.flap,sea.flap,wash);
                    float glance=.5f-.5f*std::cos(tau*(u-offset));
                    pose=sample(Sit,.07f+1.9f*glance,yaw);
                    pose.blink=gate(.15f+offset,.162f+offset,.169f+offset,.188f+offset,u);
                    Painter g(frame.dc,1);
                    g.disk(x,79,51,tint(i%2?0xf7e6c8:leaf,0xccece9,wash));
                    float glint=4*wash*(1-wash);
                    if(glint>.01f)g.spark(x+(i<4?47:-47),40,10*glint,sea.leather);
                }
                drawPet({x,86},86,pose,style);
            }
        }else{
            // Prime the loop with one copy of the actual input, so the
            // first frame inherits the final heading and settled feet.
            story.advance(scene,period+f,period);
            V base{141,257};
            float scale=1.375f;
            if(scene==0)trailAction(f);
            if(scene==1){scale=1.18f;base={118,182};}
            if(scene==2){
                scale=.76f;base={96,233};
                Painter g(frame.dc,1);
                const bool second=f>=260;
                const bool shown=(f>=129&&f<228)||(f>=284&&f<398);
                std::wstring msg=f<228||f>=496?L"下班去":f<398?L"下班去公园":L"下班去公园散步";
                g.label(msg.c_str(),{29,210,304,46},20,dark);
                if(f%120<85||shown){
                    float x=34.f+20*msg.size();
                    g.line(x,221,x,245,green,2);
                }
                if(shown){
                    float left=second?120:80;
                    g.fill({left,131,236,69},0xffffff,10,0x86af99,1.4f);
                    g.label(second?L"san bu":L"gong yuan",{left+10,132,200,28},15,green,true);
                    g.fill({left+8,161,65,30},green,6);
                    g.label(second?L"1 散步":L"1 公园",{left+11,161,61,30},16,cream,true,1);
                    g.label(second?L"2 三步   3 散布":L"2 公元   3 贡院",{left+81,161,151,30},16,dark);
                    if(f>=161&&(!second||f>=330)){
                        V p=base+(story.pointer-story.origin)*scale;
                        g.disk(p.x,p.y,7,cream);g.disk(p.x,p.y,story.app.cue.down?4:5.5f,accent);
                    }
                }
            }
            if(scene==3){
                scale=1.23f;base={166,202};
                Painter g(frame.dc,1);
                auto key=shortcuts[0];
                for(auto stroke:shortcuts)if(f>=stroke.tick&&f<404)key=stroke;
                bool down=f>=key.tick&&f<key.tick+24;
                g.fill({134,204,116,43},down?green:cream,12,green,1.5f);
                g.label(key.label,{134,203,116,43},21,down?cream:dark,true,1);
            }
            V pos=base+(story.center-story.origin)*scale;
            V hot=base+(story.pointer-story.origin)*scale;
            if(scene==0&&(f==0||last)&&!story.checkLoop(pos,story.size*scale,f==0))return false;
            drawPet(pos,story.size*scale,story.pose,story.app.config.style());
            if(scene!=2&&scene!=3){
                auto& cue=story.app.cue;
                int mode=story.app.config.mode;
                auto style=story.app.config.marker(mode);
                int n=Marker::diameter(scale,style);
                if(!marker.resize(n,n))return false;
                Marker::raster(dot,marker.pixels,n,scale,mode,cue.down,255,cue.pulse,style);
                over(marker,hot);
            }
        }
        GdiFlush();
        return fwrite(frame.pixels,4,w*h,stdout)==size_t(w*h);
    }
};
// Use the settings window's actual handler and painter, without opening a
// visible window or loading a user profile. Advance only the preview clock.
int tryOn(bool still){
    App app;app.test=app.isolated=true;app.config=Settings::firstUse();
    auto sea=MailTheme::read(L"themes\\sea.inkpaw");
    if(!sea.custom)return 2;
    app.doPanel(Panel::MailTry);
    auto& p=app.panel;
    p.outfit.palette.choose(sea);
    Surface frame;
    constexpr int w=Panel::W,h=Panel::H;
    if(!frame.resize(w,h))return 3;
    constexpr int actions[]={Panel::MailWalk,Panel::MailSit,Panel::MailCopy,Panel::MailPaste};
    constexpr int fps=24,hold=29;
    static_assert(PetCount==2*std::size(actions));
    if(still){
        // Keep the static palette guide in sync with the native dialog.
        for(int i=0;i<PetCount&&p.outfit.model!=Golden;++i)app.doPanel(Panel::MailNext);
        if(p.outfit.model!=Golden)return 5;
        p.focus=Panel::MailSit;app.doPanel(p.focus);p.seconds=1.53f;
        p.paint(frame.dc,app.config,false,{0,0,w,h});
        GdiFlush();
        return fwrite(frame.pixels,4,w*h,stdout)==size_t(w*h)?0:4;
    }
    for(int i=0;i<PetCount;++i){
        if(i)app.panelMessage(nullptr,WM_KEYDOWN,VK_RIGHT,1);
        if(i%2==0){
            p.focus=actions[i/2];
            app.doPanel(p.focus);
        }
        if(p.outfit.model!=petCatalog[i]||app.config.pet!=Ink)return 5;
        for(int j=0;j<hold;++j){
            p.playhead()=std::fmod(float((i%2)*hold+j)/fps,p.duration());
            p.paint(frame.dc,app.config,false,{0,0,w,h});
            GdiFlush();
            for(int k=0;k<w*h;++k)frame.pixels[k]|=0xff000000;
            if(fwrite(frame.pixels,4,w*h,stdout)!=size_t(w*h))return 4;
        }
    }
    return 0;
}
int render(int scene){
    if(scene==6||scene==7)return tryOn(scene==7);
    // scene, width, height, frame count and simulation ticks per frame.
    constexpr int clips[][5]={{0,1088,344,2*legTicks/3,3},{1,384,268,129,4},{2,384,268,158,4},
                              {3,384,268,108,4},{4,1080,190,1,1},{5,1080,190,144,5}};
    if(scene<0||scene>=int(std::size(clips)))return 2;
    const auto& c=clips[scene];
    Film film;
    if(!film.setup(scene,c[1],c[2]))return 3;
    for(int i=0;i<c[3];++i)if(!film.output(scene,i*c[4],c[3]*c[4],i+1==c[3]))return 4;
    if(scene==0){
        for(auto& leg:film.story.legs)if(!leg.covered())return 5;
    }
    return 0;
}
}
int main(int argc,char** argv){
    if(argc!=2)return 2;
    _setmode(_fileno(stdout),_O_BINARY);
    ULONG_PTR token=0;gd::GdiplusStartupInput input;
    if(gd::GdiplusStartup(&token,&input,nullptr)!=gd::Ok)return 1;
    int rc=render(std::atoi(argv[1]));gd::GdiplusShutdown(token);
    return rc;
}
