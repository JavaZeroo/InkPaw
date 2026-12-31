// Render the same engine that runs on the desktop, with scripted input only.
// No screen capture, clipboard access, input injection or user settings.
#include "application.hpp"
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

constexpr int seal=611,deliver=747;
struct Story {
    App app;
    V origin{960,600},pointer{},center{};
    Pose pose;
    float size=84;
    int tick=-84;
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
            if(scene==0||scene==1){
                // Ramp into a steady pull with one-pixel mouse reports.
                // Keep the camera still, including while the pet brakes.
                const float start=24,finish=scene==0?308:265,edge=24;
                float x=std::clamp(f-start,0.f,finish-start);
                float u=x<edge?x*x/(2*edge):x-edge/2;
                if(x>finish-start-edge){
                    float remaining=finish-start-x;
                    u=finish-start-edge-remaining*remaining/(2*edge);
                }
                float pull=u/(finish-start-edge);
                if(scene==0){
                    // Release, pat, settle, stamp and deliver before returning.
                    float back=sm(887,1013,float(f)),approach=sm(1012,1087,float(f));
                    pointer=origin+vec(point({153*pull-200*back+47*approach,
                                              -10*pull-7*back+17*approach}));
                    click(358);
                    if(f==seal)app.react(Shortcut::Copy,t,false);
                    if(f==deliver)app.react(Shortcut::Paste,t,false);
                }
                else{
                    // Loop around the landing spot so the next pass starts
                    // with a short, forward approach to the gripped dot.
                    float back=sm(finish+64,finish+166,float(f));
                    float approach=sm(finish+174,finish+237,float(f));
                    pointer=origin+vec(point({138*pull-191*back+53*approach,
                                              9*(pull-back)-26*(back-approach)}));
                }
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
            story.reset(Ink,1.42f);
            story.app.config.mail=true;
            story.app.config.theme=sea;
            story.app.config.rest=12;
            constexpr Color pine=0x133f39,honey=0xffce78;
            g.g.Clear(Painter::rgb(pine));
            g.disk(1012,159,514,0xffefcd);
            for(int i=0;i<17;i++)for(int j=0;j<9;j++){
                float x=522+34*i,y=24+34*j;
                if((V{x,y}-V{1012,159}).len()<498)g.disk(x,y,1.55f,0xf0dba9);
            }
            g.spark(577,62,16,accent);g.spark(601,47,7,accent);
            g.spark(1018,271,17,green);g.spark(1042,251,8,green);
            g.fill({61,50,47,32},cream,5);
            g.line(62,54,84,70,pine,2.5f);g.line(84,70,107,54,pine,2.5f);
            g.disk(84,70,5.7f,0xe56b49);
            g.label(L"SEA POST",{122,41,210,50},22,cream,true);
            g.fill({355,46,108,39},honey,19.5f);
            g.label(L"v1.19.0",{355,45,108,39},20,pine,true,1);
            g.label(L"墨爪",{47,86,185,111},77,cream,true);
            g.label(L"InkPaw",{220,92,331,105},67,honey,true);
            g.line(198,241,233,241,honey,3);
            g.line(224,234,233,241,honey,3);g.line(224,248,233,241,honey,3);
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
    bool output(int scene,int f,int period){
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
            V base{700,236};
            float scale=1.75f;
            if(scene==0){
                Painter g(frame.dc,1);
                auto key=[&](float x,const wchar_t* label,int tick){
                    bool active=f>=tick&&f<tick+97;
                    float y=218+3*(sm(tick,tick+7,f)-sm(tick+17,tick+24,f));
                    g.fill({x,y,116,46},active?0xffce78:0x20574f,11,active?0xffce78:0x6c9785,2);
                    g.label(label,{x,y-1,116,46},22,active?dark:cream,true,1);
                };
                key(61,L"Ctrl + C",seal);key(254,L"Ctrl + V",deliver);
                g.spark(427,240,13,accent);g.spark(446,225,6,accent);
            }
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
            drawPet(pos,story.size*scale,story.pose,story.app.config.style());
            if(scene!=2&&scene!=3){
                auto& cue=story.app.cue;
                int n=2*rnd(14*scale)+1;
                if(!marker.resize(n,n))return false;
                Marker::raster(dot,marker.pixels,n,scale,1,cue.down,255,cue.pulse);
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
    constexpr int clips[][5]={{0,1088,320,286,4},{1,384,268,129,4},{2,384,268,158,4},
                              {3,384,268,108,4},{4,1080,190,1,1},{5,1080,190,144,5}};
    if(scene<0||scene>=int(std::size(clips)))return 2;
    const auto& c=clips[scene];
    Film film;
    if(!film.setup(scene,c[1],c[2]))return 3;
    for(int i=0;i<c[3];++i)if(!film.output(scene,i*c[4],c[3]*c[4]))return 4;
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
