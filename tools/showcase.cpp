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
                float back=sm(finish+64,finish+166,float(f));
                if(scene==0)pointer=origin+vec(point({168*(pull-back),-12*(pull-back)}));
                else{
                    // Loop around the landing spot so the next pass starts
                    // with a short, forward approach to the gripped dot.
                    float approach=sm(finish+174,finish+237,float(f));
                    pointer=origin+vec(point({138*pull-191*back+53*approach,
                                              9*(pull-back)-26*(back-approach)}));
                }
                if(f==24||f==finish+16)app.mouseButton(t,1,f==24,pointer);
                if(scene==0){click(521);click(539);}
            }else if(scene==2){
                if(f>=45&&f<319)field={816,548,1104,636};
                app.writing.s.box=field;
                app.writing.departed=f==319;
                if(f==232)app.wheel(t,120,pointer);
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
    bool setup(int id,int width,int height){
        w=width;h=height;
        if(!background.resize(w,h)||!frame.resize(w,h))return false;
        Painter g(background.dc,1);
        g.g.Clear(Painter::rgb(paper));
        if(id==0){
            story.reset(Tabby,.72f);
            constexpr Color pine=0x133f39,honey=0xffce78,meadow=0xe1f2e5;
            g.g.Clear(Painter::rgb(pine));
            g.disk(1012,159,514,meadow);
            for(int i=0;i<17;i++)for(int j=0;j<9;j++){
                float x=522+34*i,y=24+34*j;
                if((V{x,y}-V{1012,159}).len()<498)g.disk(x,y,1.55f,0xbddcc5);
            }
            g.spark(586,90,18,green);g.spark(612,69,9,green);
            g.spark(1019,260,20,accent);g.spark(1046,239,9,accent);
            g.disk(72,74,12,honey);
            for(V v:{V{58,62},V{69,54},V{82,56},V{90,67}})g.disk(v.x,v.y,5.1f,honey);
            g.label(L"WINDOWS DESKTOP PET",{105,43,270,49},19,meadow,true);
            g.fill({371,49,102,37},honey,18.5f);
            g.label(L"v1.15.0",{371,48,102,37},19,pine,true,1);
            g.label(L"墨爪",{47,86,185,111},77,cream,true);
            g.label(L"InkPaw",{220,92,331,105},67,honey,true);
            g.label(L"按住鼠标，看看它怎么迈步。",{53,204,455,55},30,meadow);
        }else if(id==1){
            story.reset(Brown,pi*.5f);
            for(int x=18;x<w;x+=30)for(int y=16;y<h;y+=30)g.disk(x,y,1.35f,0xdddcca);
            g.spark(68,58,12,accent);g.spark(326,61,9,green);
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
        if(scene==4){
            for(int i=0;i<PetCount;++i){
                float yaw=(i==2?0.f:(i<4?1.f:-1.f)*(.15f+.16f*(i%2)));
                drawPet({60.f+i*120,86},86,sample(Sit,.07f,yaw),Style{petOrder[i]});
            }
        }else{
            // Prime the loop with one copy of the actual input, so the
            // first frame inherits the final heading and settled feet.
            story.advance(scene,period+f,period);
            V base{707,237};
            float scale=1.55f;
            if(scene==1){scale=1.18f;base={118,182};}
            if(scene==2){
                scale=1;base={192,205};
                Painter g(frame.dc,1);
                std::wstring msg=L"小猫在旁边等你。";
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
int render(int scene){
    // scene, width, height, frame count and simulation ticks per frame.
    constexpr int clips[][5]={{0,1088,320,232,4},{1,384,268,129,4},{2,384,268,120,4},
                              {3,384,268,108,4},{4,1080,190,1,1}};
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
