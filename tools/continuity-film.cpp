// Offline comparison. Build this file twice, once against each release.
// Input paths are integer desktop reports. Neither build uses a real mouse.
#include "application.hpp"
#include <cstdio>
#include <array>
#include <vector>
#include <fcntl.h>
#include <io.h>

using namespace ink;
namespace {
constexpr int w=560,h=368,W=1280,H=720;
struct Scene {
    const wchar_t *title,*gesture,*old,*fresh;
    V start,origin;
    float angle,zoom;
    int frames,advance;
};
const Scene shots[]={
    {L"停下后，还会突然掉头吗？",L"鼠标向右移 40 像素，用时 100 毫秒，随后保持静止",
     L"停下后转身，绕到另一侧",L"保持原来的朝向，走完这几步",
     {950,740},{107,132},-pi/2,2,198,1},
    {L"收步时点一下",L"向下移 32 像素，刚到终点就按左键，约 67 毫秒后松开",
     L"前爪轻伸，没碰到圆点",L"后脚落稳，左爪顺势拍到圆点",
     {950,740},{140,111},0,2,162,1},
    {L"在两块屏幕的交界处轻晃",L"两侧缩放分别为 100% 和 150%，指针每次只移动 1 像素",
     L"指针一过界，猫身就变大或变小",L"身体保持原来的大小和位置",
     {-1,500},{191,137},pi/2,1.93f,204,1},
    {L"按住左键，慢慢拖过分界线",L"向右拖动 180 像素，越过分界线后松手",
     L"指针过界时立即放大",L"猫身也越过边界后逐渐放大",
     {-58,500},{140,165},pi/2,1.52f,372,2},
    {L"复制的纸条，接着贴下去",L"按一次 Ctrl + C，稍等片刻，再连续按两次 Ctrl + V",
     L"复制和粘贴分别播放",L"接过同一张纸，再贴一次时动作更短",
     {950,740},{157,136},.46f,2,396,2}
};
struct Input {
    int id,tick,x,y,button,key;
    bool equal(const Input& q)const{
        return id==q.id&&tick==q.tick&&x==q.x&&y==q.y&&button==q.button&&key==q.key;
    }
};
Input input(int id,int tick){
    auto s=shots[id];
    V v=s.start;
    int press=0,key=0;
    if(id==0)v.x+=rnd(40*sm(30,42,float(tick)));
    if(id==1){
        v.y+=rnd(32*sm(30,42,float(tick)));
        press=tick==42?1:tick==50?-1:0;
    }
    if(id==2&&tick>=60&&tick<180)v.x=((tick-60)/15)%2?-1.f:0.f;
    if(id==3){
        press=tick==18?1:tick==303?-1:0;
        v.x+=rnd(180*sm(41,282,float(tick)));
    }
    if(id==4)key=tick==24?1:(tick==205||tick==265)?2:0;
    return {id,tick,rnd(v.x),rnd(v.y),press,key};
}
Color overPixel(Color back,Color front){
    unsigned alpha=front>>24;
    if(!alpha)return back;
    if(alpha==255)return front;
    Color out=0;
    for(int k:{0,8,16,24}){
        unsigned v=((front>>k)&255)+(((back>>k)&255)*(255-alpha)+127)/255;
        out|=std::min(255u,v)<<k;
    }
    return out;
}
struct Replay {
    App app;
    Canvas brush;
    std::vector<Color> mark;
    bool right=false;
    Replay(const Scene& s){
        app.test=true;
        app.config.size=84;app.config.response=2;app.config.rest=12;
        app.config.sound=app.config.shake=app.config.volume=false;
        app.config.mode=1;app.config.pet=XiaoHei;app.config.maxSpeed=quickFollow;
        app.monitor.hz=120;app.monitor.screen=app.monitor.work={-1920,0,2560,1440};
        app.motion.start(0,s.start,s.angle);app.follow.steps.seed=111;
    }
    void next(const Input& ev,Color* image){
        double t=ev.tick/120.;
        V at{float(ev.x),float(ev.y)};
        const auto& s=shots[ev.id];
        if(ev.id==2||ev.id==3){
            bool side=at.x>=0;
            app.monitor.screen=app.monitor.work=side?RECT{0,0,2560,1440}:RECT{-1920,0,0,1080};
            app.monitor.dpi=side?1.5f:1.f;
            if(right!=side){
#ifdef INKPAW_1122
                app.follow.changeScreen();app.space.reset();app.menuZoom={};
#else
                app.menuZoom.pollAt=0;
#endif
                app.writing.reset();right=side;
            }
        }
        if(ev.button)app.mouseButton(t,1,ev.button>0,at);
        if(ev.key)app.react(ev.key==1?Shortcut::Copy:Shortcut::Paste,t,false);
        Pose pose;float z=1,size=84*app.monitor.dpi;
        V center=app.advancePet(t,at,size,z,false,{},pose);
        if(!image)return;
        V body=(s.origin+(center-s.start))*s.zoom;
        V cursor=(s.origin+(at-s.start))*s.zoom;
        app.artist.paint(image,w,h,s.zoom*size*z*app.space.renderScale,body,pose,app.config.style());
        float scale=s.zoom*app.monitor.dpi;
        const auto& cue=app.cue;
        int n=2*std::max(8,rnd(scale*13))+1;
        mark.resize(n*n);
        Marker::raster(brush,mark.data(),n,scale,cue.mode,cue.down,rnd(sat(cue.alpha)*255),cue.pulse);
        for(int j=0;j<n;++j)for(int i=0;i<n;++i){
            int x=rnd(cursor.x)+i-n/2,y=rnd(cursor.y)+j-n/2;
            if(x>=0&&x<w&&y>=0&&y<h)image[y*w+x]=overPixel(image[y*w+x],mark[j*n+i]);
        }
    }
};

#ifndef INKPAW_1122
constexpr Color forest=0x163f35,muted=0x566b63,leaf=0x236f54,sun=0xf8bd5c;
void compose(Surface& frame,const Input& ev,const Color* left,const Color* right){
    const auto& s=shots[ev.id];
    {
        Painter a(frame.dc,1);
        a.fill({0,0,W,H},0xf6f4ed);
        a.fill({44,31,76,40},forest,20);
        wchar_t label[60];
        swprintf(label,60,L"0%d / 05",ev.id+1);
        a.label(label,{44,31,76,40},17,0xffffff,true,1);
        a.label(s.title,{137,20,860,60},36,forest,true);
        a.label(s.gesture,{45,80,960,39},20,muted);
        a.label(L"墨爪    InkPaw",{970,28,267,44},26,forest,true,2);
        a.label(s.advance==1?L"0.5 ×  慢放":L"1 ×  原速",{1010,79,227,39},18,leaf,true,2);
        for(int i=0;i<2;++i){
            float x=float(40+i*614);
            a.fill({x,140,586,474},i?0xe3f2e6:0xffffff,24,i?0xc9e5d1:0xe5e2d9,1.3f);
            a.label(i?L"1.13.0":L"1.12.2",{x+24,148,200,48},22,i?leaf:muted,true);
            if(i){
                a.fill({x+112,158,60,28},forest,14);
                a.label(L"新版",{x+112,158,60,28},15,0xffffff,true,1);
            }
            if(ev.id==2||ev.id==3){
                float edge=x+13+(s.origin.x-s.start.x)*s.zoom;
                for(float y=199;y<545;y+=11)a.line(edge,y,edge,y+4,0xb1c9bc,1.5f);
                a.label(L"100%",{edge-93,157,78,30},17,muted,false,2);
                a.label(L"150%",{edge+15,157,90,30},17,muted);
            }else if(ev.id==4){
                bool paste=ev.tick>=205;
                if(ev.tick>=24&&ev.tick<341)
                    a.label(paste?(ev.tick>=265?L"Ctrl + V   × 2":L"Ctrl + V"):L"Ctrl + C",
                            {x+336,150,225,44},19,forest,true,2);
            }else if(ev.id==1&&ev.tick>=42&&ev.tick<93){
                a.disk(x+455,172,6,sun);
                a.label(L"左键单击",{x+464,148,100,46},18,forest,true,1);
            }
            a.label(i?s.fresh:s.old,{x+7,548,572,54},22,i?forest:muted,i,1);
        }
        a.label(L"相同输入    /    原生动画回放    /    120 Hz 模拟",{42,633,850,42},17,muted);
        swprintf(label,60,L"动作时间   %.2f s",ev.tick/120.);
        a.label(label,{915,633,321,42},17,muted,false,2);
        for(int i=0;i<5;++i){
            float x=43+i*241.f;
            a.fill({x,687,230,6},0xdedfd5,3);
            float progress=ev.id<i?0:ev.id>i?1:(ev.tick+s.advance)/float(s.frames);
            if(progress>0)a.fill({x,687,230*progress,6},i==ev.id?leaf:forest,3);
        }
        a.g.Flush(gd::FlushIntentionSync);
    }
    for(int i=0;i<2;++i)for(int y=0;y<h;++y){
        Color* dst=frame.pixels+(y+185)*W+53+614*i;
        const Color* line=(i?right:left)+y*w;
        for(int x=0;x<w;++x)dst[x]=overPixel(dst[x],line[x]);
    }
}
#endif
int render(){
    std::vector<Color> image(w*h);
#ifndef INKPAW_1122
    Surface frame;
    if(!frame.resize(W,H))return 2;
    std::vector<Color> baseline(w*h);
    _setmode(_fileno(stdin),_O_BINARY);
#endif
    _setmode(_fileno(stdout),_O_BINARY);
    int frames=0;
    for(int id=0;id<int(std::size(shots));++id){
        const Scene& s=shots[id];
        Replay run(s);
        int x0=w,y0=h,x1=-1,y1=-1;
        for(int j=0;j<s.frames;++j){
            Input ev=input(id,j);
            bool visible=(j%s.advance)==0;
            run.next(ev,visible?image.data():nullptr);
#ifdef INKPAW_1122
            if(std::fwrite(&ev,sizeof(ev),1,stdout)!=1)return 3;
            if(visible&&std::fwrite(image.data(),sizeof(Color),image.size(),stdout)!=image.size())return 4;
#else
            Input old{};
            if(std::fread(&old,sizeof(old),1,stdin)!=1||!ev.equal(old))return 5;
            if(visible){
                if(std::fread(baseline.data(),sizeof(Color),baseline.size(),stdin)!=baseline.size())return 6;
                compose(frame,ev,baseline.data(),image.data());
                if(std::fwrite(frame.pixels,sizeof(Color),W*H,stdout)!=W*H)return 7;
            }
#endif
            if(!visible)continue;
            ++frames;
            for(int y=0;y<h;++y)for(int x=0;x<w;++x)if(image[y*w+x]>>24){
                x0=std::min(x0,x);x1=std::max(x1,x);y0=std::min(y0,y);y1=std::max(y1,y);
            }
        }
        std::fprintf(stderr,"Scene %d: %d..%d x %d..%d (%d frames)\n",id+1,x0,x1,y0,y1,frames);
        if(x0<=0||y0<=0||x1>=w-1||y1>=h-1)return 8;
    }
    return 0;
}
}
int main(){
    ULONG_PTR token=0;
    gd::GdiplusStartupInput setup;
    if(gd::GdiplusStartup(&token,&setup,nullptr)!=gd::Ok)return 1;
    int rc=render();
    gd::GdiplusShutdown(token);
    return rc;
}
