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
            if(scene==0){
                float a=sm(33,112,float(f)),b=sm(321,417,float(f)),c=sm(436,469,float(f));
                pointer=origin+vec(point({132*a-138*b+6*c,-12*a-21*b+33*c}));
                click(166);
                if(f==231)app.wheel(t,120,pointer);
            }else if(scene==1){
                click(38);click(175);click(202);
            }else if(scene==2){
                if(f>=45&&f<319)field={816,548,1104,636};
                app.writing.s.box=field;
                app.writing.departed=f==319;
                if(f==232)app.wheel(t,120,pointer);
            }else if(scene==3){
                if(f==21)app.react(Shortcut::Copy,t,false);
                if(f==132)app.react(Shortcut::Paste,t,false);
                if(f==243)app.react(Shortcut::Save,t,false);
            }else if(scene==5){
                click(39);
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
    bool setup(int id,int width,int height,int part=0,bool old=false){
        w=width;h=height;
        if(!background.resize(w,h)||!frame.resize(w,h))return false;
        Painter g(background.dc,1);
        g.g.Clear(Painter::rgb(paper));
        if(id==0){
            // Leave the full right half clear for a chasing and rolling cat.
            story.reset(XiaoHei,.72f);
            g.disk(809,138,307,leaf);
            for(int i=0;i<17;i++)for(int j=0;j<9;j++){
                float x=519+34*i,y=22+34*j;
                if((V{x,y}-V{809,138}).len()<285)g.disk(x,y,1.5f,0xb3d5ae);
            }
            g.spark(542,86,19,green);g.spark(570,57,9,green);
            g.spark(1000,232,23,accent);g.spark(1032,208,10,accent);
            g.disk(72,74,12,green);
            for(V v:{V{58,62},V{69,54},V{82,56},V{90,67}})g.disk(v.x,v.y,5.1f,green);
            g.label(L"WINDOWS   /   DESKTOP PET",{105,43,373,49},19,green,true);
            g.label(L"墨爪",{47,86,185,111},77,dark,true);
            g.label(L"InkPaw",{220,92,331,105},67,green,true);
            g.label(L"追着鼠标跑，打字时让开。",{53,204,455,55},30,dark);
        }else if(id==1){
            story.reset(XiaoHei,pi);
            for(int x=18;x<w;x+=30)for(int y=16;y<h;y+=30)g.disk(x,y,1.35f,0xdddcca);
            g.spark(98,60,10,accent);g.spark(304,158,14,green);
        }else if(id==2){
            story.reset(Ink,-.36f);
            g.g.Clear(Painter::rgb(0xe1eee6));
            g.fill({48,153,288,88},cream,14,0xb1cabb,1.6f);
            g.label(L"便笺",{65,156,106,36},16,green,true);
            g.line(308,170,314,176,0x83a390,2);
            g.line(314,176,308,182,0x83a390,2);
        }else if(id==3){
            story.reset(Tabby,-.37f);
            g.g.Clear(Painter::rgb(0xffefd6));
            g.spark(84,80,12,accent);g.spark(320,149,16,accent);
        }else if(id==4){
            story.reset(XiaoHei,0);
            for(int i=0;i<PetCount;i++){
                float x=60.f+i*120;
                g.disk(x,79,51,(i%2)?0xf7e6c8:leaf);
                g.label(petNames[petOrder[i]],{x-60,141,120,36},20,dark,true,1);
            }
        }else{
            story.reset(XiaoHei,pi-(part==1?.70f:0),part==2?V{960,120}:V{960,600});
            if(!old)g.g.Clear(Painter::rgb(0xe7f3e1));
            g.fill({34,27,124,42},old?0x73776a:green,21);
            g.label(old?L"1.12.1":L"1.12.2",{34,26,124,42},23,cream,true,1);
            const wchar_t* titles[]={L"背身单击",L"斜背身单击",L"屏幕上沿"};
            g.label(titles[part],{176,20,340,54},26,dark,true,2);
            if(part==2)g.line(32,103,528,103,0xa0ada1,1.6f);
            for(int x=40;x<530;x+=30)for(int y=118;y<400;y+=30)
                g.disk(x,y,1.27f,old?0xdfdfd0:0xc6ddc1);
            g.label(L"同一鼠标输入   /   0.5 倍速",{40,404,480,38},19,0x627867,false,1);
        }
        return true;
    }
    void over(const Surface& src,V where){
        BLENDFUNCTION blend{AC_SRC_OVER,0,255,AC_SRC_ALPHA};
        GdiAlphaBlend(frame.dc,rnd(where.x)-src.width/2,rnd(where.y)-src.height/2,
                      src.width,src.height,src.dc,0,0,src.width,src.height,blend);
    }
    void drawPet(V location,float size,const Pose& pose,Style style,V hot={},float scale=1){
        int x=rnd(size*1.15f)+6,y=rnd(size*1.39f)+6;
        if(!pet.resize(x*2,y*2))std::abort();
        V local=V{float(x),float(y)}+location-vec(point(location));
        story.app.artist.paint(pet.pixels,pet.width,pet.height,size,local,pose,style);
#ifdef INKPAW_BASELINE
        PointerCue cue=story.app.cue;
        cue.hot=hot-location+local;
        cue.clearTarget(pet.pixels,pet.width,pet.height,{},scale);
#else
        (void)hot;(void)scale;
#endif
        over(pet,location);
    }
    bool output(int scene,int f,int part,int period){
        BitBlt(frame.dc,0,0,w,h,background.dc,0,0,SRCCOPY);
        if(scene==4){
            for(int i=0;i<PetCount;++i){
                float yaw=(i==2?0.f:(i<4?1.f:-1.f)*(.15f+.16f*(i%2)));
                drawPet({60.f+i*120,86},86,sample(Sit,.07f,yaw),Style{petOrder[i]});
            }
        }else{
            // Prime the loop with one copy of the actual input, so the
            // first frame inherits the final heading and settled feet.
            story.advance(scene,scene<4?period+f:f,period);
            V base{716,234};
            float scale=1.6f;
            if(scene==1){scale=1.47f;base={192,178};}
            if(scene==2){
                scale=1;base={192,205};
                Painter g(frame.dc,1);
                std::wstring msg=L"今天也要记得喝水。";
                msg.resize(f>=319?0:std::clamp((f-42)/19,0,int(msg.size())));
                g.label(msg.c_str(),{63,187,252,43},22,dark);
                if(f%120<85){
                    float x=69.f+22*msg.size();
                    g.line(x,197,x,222,green,2);
                }
            }
            if(scene==3){
                scale=1.23f;base={166,202};
                Painter g(frame.dc,1);
                int n=f>336?0:std::clamp((f-15)/111,0,2);
                const wchar_t* keys[]={L"Ctrl + C",L"Ctrl + V",L"Ctrl + S"};
                bool down=f>=21&&((f-21)%111)<25;
                g.fill({134,204,116,43},down?green:cream,12,green,1.5f);
                g.label(keys[n],{134,203,116,43},21,down?cream:dark,true,1);
            }
            if(scene==5){
                scale=part==2?1.6f:2.28f;
                base=part==2?V{236,295}:V{280,324};
                if(part==1)base.x+=31;
            }
            V pos=base+(story.center-story.origin)*scale;
            V hot=base+(story.pointer-story.origin)*scale;
            drawPet(pos,story.size*scale,story.pose,story.app.config.style(),hot,scale);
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
int render(int scene){
    // scene, width, height, frame count and simulation ticks per frame.
    constexpr int clips[][5]={{0,1088,320,192,4},{1,384,268,76,4},{2,384,268,120,4},
                              {3,384,268,88,4},{4,1080,190,1,1},{5,560,464,144,1}};
    if(scene<0||scene>=int(std::size(clips)))return 2;
    const auto& c=clips[scene];
    for(int part=0;part<(scene==5?3:1);++part){
        Film film;
#ifdef INKPAW_BASELINE
        constexpr bool old=true;
#else
        constexpr bool old=false;
#endif
        if(!film.setup(scene,c[1],c[2],part,old))return 3;
        for(int i=0;i<c[3];++i)if(!film.output(scene,i*c[4],part,c[3]*c[4]))return 4;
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
