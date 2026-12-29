// Compile against each source tree with -I<tree>/src. Pipe the older
// executable's --left BGRA stream into the newer executable's stdin.
// No desktop capture: both halves replay the same events and timestamps.
#include "application.hpp"
#include <io.h>
#include <fcntl.h>
using namespace ink;
namespace {
constexpr int fps=60, width=1280,height=720;
constexpr float zoom=4.f/3.f;
constexpr int tileW=568,tileH=420;
struct Scene { int length;const wchar_t* title;const wchar_t* caption; };
constexpr Scene scenes[]={
    {234,L"追上鼠标，再停住",L"看圆点和猫爪的距离，留意急转弯后的小碎步。"},
    {216,L"慢走和疾跑",L"侧面慢放，观察前后腿的落地、收拢与腾空。"},
    {192,L"左爪、右爪和双爪",L"半速回放，看蓄力、拍下和收爪的节奏。"},
    {348,L"趴下、睡着、醒来",L"先坐稳再趴下，醒来时先睁眼抬头，再伸展前腿。"},
    {144,L"仰头叫一声",L"看眼睛的弧线、小尖牙和气泡的位置。"},
    {202,L"连续滚动滚轮",L"持续滚动时保持蜷团，停止后再站起来。"},
    {216,L"重摇后转圈摔倒",L"看前后爪、旋转的眼睛和头顶的星星。"},
    {156,L"轻摇后转身",L"眯起眼睛，踏着小步转一圈。"}
};
struct Replay {
    Artist painter;
    Surface current,old,film;
    Monitor area;
    Motion motion;
    Follow follow;
    V dot{};
    float size=159;
    int which=0;
    Replay(){
        current.resize(tileW,tileH);old.resize(tileW,tileH);
        film.resize(width,height);
        area.screen=area.work={0,0,tileW,tileH};
    }
    void draw(int n){
        float t=n/float(fps);
        V center{tileW*.5f,232};
        size=218;
        Pose p;
        double clock=100.+n/double(fps);
        if(which==0){
            dot={133+120*sm(.13f,1.23f,t)+218*sm(1.23f,1.5f,t)-362*sm(1.94f,2.43f,t)+174*sm(2.87f,3.46f,t),
                 265+17*std::sin(tau*.8f*sm(0,3.46f,t))};
            size=133;
            if(!n){motion.start(clock,dot);motion.allowShake=false;motion.angle=pi/2;follow.reset();}
            p=motion.update(clock,dot,1,false,size);
            center=follow.next(clock,dot,p,area,size,Ink);
        }else if(which==1){
            p.time=t*.55f;p.yaw=-pi/2;p.step=1;p.run=sm(1.46f,1.96f,t);
            p.phase=(std::min(1.72f,t)/.72f+std::max(0.f,t-1.72f)/.44f)*.55f;
            center.x-=p.run*19;
        }else if(which==2){
            float k=.5f*t;
            if(k<.50f)p=sample(Left,std::min(k,.4199f),-pi/4);
            else if(k<1.f)p=sample(Right,std::min(k-.50f,.4199f),-pi/4);
            else p=sample(Both,std::min(k-1.f,.5199f),-pi/4);
        }else if(which==3){
            if(n<126)p=sample(Lie,t,-pi/4);
            else if(n<180)p=sample(ink::Sleep,t-2.1f,-pi/4);
            else p=sample(Wake,t-3.f,-pi/4);
        }else if(which==4){
            p=sample(Call,std::min(std::fmod(t,1.2f),1.099f),n<72?0.f:-pi/4);
            center.y=267;size=212;
        }else if(which==5){
            if(!n){motion.start(clock,center);motion.angle=-.725f;}
            if(n%9==0&&n<144)motion.scroll(clock,120);
            p=motion.update(clock,center,1,false,size);
        }else if(which==6){
            p=sample(Dizzy,t,-pi/4);size=198;
        }else{
            p=sample(Purr,t,-pi/4);
        }
        painter.paint(current.pixels,tileW,tileH,size,center,p);
    }
    void combine(int n){
        auto& scene=scenes[which];
        float progress=n/float(scene.length-1);
        {
            Painter a(film.dc,zoom);
            a.g.Clear(Painter::rgb(0xfffcf5));
            wchar_t num[14];
            swprintf(num,14,L"%02d  /  %02d",which+1,int(std::size(scenes)));
            a.fill({29,25,79,32},0xffdf99,16);
            a.label(num,{29,24,79,33},14,0x68491a,true,1);
            a.label(scene.title,{122,15,495,49},25,graphite,true);
            a.label(scene.caption,{122,56,739,29},15,0x776950);
            a.spark(794,40,11,0xf8b332);
            a.label(L"墨爪  InkPaw",{806,20,128,40},16,graphite,true,2);
            for(int k=0;k<2;k++){
                float x=k?491:28;
                a.fill({x,104,441,353},k?0xfff1cc:0xf0eee9,19);
                a.fill({x+16,119,107,30},k?0xffca5a:0xe3dfd8,15);
                a.label(k?L"新版  1.3":L"旧版  1.2",{x+16,118,107,31},15,graphite,true,1);
                for(int i=0;i<16;i++)for(int j=0;j<10;j++)
                    a.disk(x+26+26*i,171+27*j,.94f,k?0xf4dfb1:0xdfdbd3);
                if(which==1){
                    a.label(n<104?L"慢走":L"奔跑",{x+312,117,106,30},15,0x87682f,true,2);
                    a.line(x+41,380,x+400,380,k?0xedd59c:0xd5d1c7,1.3f);
                }
            }
            float spacing=13,span=(899-spacing*(std::size(scenes)-1))/std::size(scenes);
            for(int i=0;i<int(std::size(scenes));i++){
                float start=30+(span+spacing)*i;
                a.fill({start,482,span,4},i<which?0xdca039:0xeae5da,2);
                if(i==which&&progress>.02f)a.fill({start,482,span*progress,4},0xdca039,2);
            }
            a.label(L"同一组模拟输入",{29,493,264,31},13,0x8a7a60);
            a.label(L"60 FPS    ·    Windows  x64",{574,493,356,31},13,0x8a7a60,false,2);
        }
        BLENDFUNCTION blend{AC_SRC_OVER,0,255,AC_SRC_ALPHA};
        for(int k=0;k<2;k++){
            int x=rnd((k?499:36)*zoom),y=rnd(131*zoom);
            auto& sprite=k?current:old;
            GdiAlphaBlend(film.dc,x,y,tileW,tileH,sprite.dc,0,0,tileW,tileH,blend);
            if(which==0){
                Painter a(film.dc,1);
                a.disk(x+dot.x,y+dot.y,9,0xffffff);
                a.disk(x+dot.x,y+dot.y,7,graphite);
                a.disk(x+dot.x,y+dot.y,4.4f,amber);
            }
        }
        GdiFlush();
    }
    int run(bool left){
        for(which=0;which<int(std::size(scenes));which++){
            for(int i=0;i<scenes[which].length;i++){
                draw(i);
                if(left){
                    if(fwrite(current.pixels,4,tileW*tileH,stdout)!=tileW*tileH)return 1;
                }else{
                    if(fread(old.pixels,4,tileW*tileH,stdin)!=tileW*tileH)return 2;
                    combine(i);
                    if(fwrite(film.pixels,4,width*height,stdout)!=width*height)return 3;
                }
            }
        }
        return 0;
    }
};
}
int wmain(int argc,wchar_t** argv){
    _setmode(_fileno(stdin),_O_BINARY);_setmode(_fileno(stdout),_O_BINARY);
    ULONG_PTR token=0;gd::GdiplusStartupInput input;gd::GdiplusStartup(&token,&input,nullptr);
    int result=Replay{}.run(argc==2&&!wcscmp(argv[1],L"--left"));
    gd::GdiplusShutdown(token);
    return result;
}
