// Native, off-screen replay of one pickup() case from validate-pulls.cpp.
// Compile against each revision separately. No windows, hooks or real input.
#include "application.hpp"
#include <cstdio>
#include <fcntl.h>
#include <io.h>
using namespace ink;
#define CHECK(v) do{if(!(v)){std::fprintf(stderr,"%s:%d failed: %s\n",__FILE__,__LINE__,#v);return 1;}}while(false)
#include "../tests/traction.hpp"

namespace {
constexpr int W=448,H=426,S=2,hz=60;
constexpr float size=84,rate=.70f,heading=45*pi/180,zoom=1.51f;
constexpr V origin{-100,0},target{215,202};
constexpr Color brown=0x412f27,muted=0x806650,canvas=0xfff5e3,card=0xfffcf4;
constexpr Color colors[]={0xd95a32,0x087c79};
#ifdef BASELINE
constexpr auto version=L"1.15.0";
constexpr auto expected="AABBA";
#else
constexpr auto version=L"1.16.0";
constexpr auto expected="BAB";
#endif

struct Overlay {
    std::string landings;
    int first=-1,previous=-1,repeats=0,shortSteps=0;
    bool held[2]{};
    void sample(const Pose& p,int frame){
        if(first<0&&p.gripping&&p.drag>.999f)first=frame;
        for(int i=0;i<2;i++){
            bool down=p.ground.contact[i+2].support;
            if(first>=0&&frame<first+hz&&down&&!held[i]){
                char foot=char('A'+i);
                if(!landings.empty()&&landings.back()==foot)++repeats;
                if(previous>=0&&frame-previous<int(.5f*hz/RunningGait::maxHz))++shortSteps;
                previous=frame;
                landings+=foot;
                std::fprintf(stderr,"%ls  frame %d  %c\n",version,frame,foot);
            }
            held[i]=down;
        }
    }
    void draw(Painter& g,int frame,V mouse,const V paws[2])const{
        g.label(version,{27,12,170,48},25,brown,true);
        wchar_t label[32];
        std::swprintf(label,32,L"%d %ls",repeats,repeats==1?L"repeat":L"repeats");
        g.fill({293,21,124,32},repeats?0xffe4d6:0xf4ecdc,16);
        g.label(label,{293,20,124,32},16,repeats?0xa2391c:muted,true,1);
        for(int i=0;i<2;++i){
            auto q=paws[i];
            g.disk(q.x,q.y,8,card);
            g.disk(q.x,q.y,6.3f,colors[i]);
            if(!held[i])g.disk(q.x,q.y,4,card);
            float x=48+i*134.f;
            g.ring(x,390,11.5f,colors[i],2);
            if(held[i])g.disk(x,390,11,colors[i]);
            g.label(i?L"B":L"A",{x-13,375,26,28},14,held[i]?0xffffff:colors[i],true,1);
            g.label(held[i]?L"planted":L"lifted",{x+17,370,87,38},15,brown,true);
        }
        g.disk(mouse.x,mouse.y,7.5f,brown);
        g.disk(mouse.x,mouse.y,5.7f,0xffc047);
        g.label(L"Landings",{33,299,120,43},17,brown,true);
        for(int i=0;i<5;i++){
            const float x=171.f+i*53;
            if(i>=int(landings.size())){g.disk(x,321,4,0xdcd1bf);continue;}
            int leg=landings[i]-'A';
            if(i&&landings[i]==landings[i-1])g.line(x-39,321,x-14,321,colors[leg],4);
            g.disk(x,321,16,colors[leg]);
            g.label(leg?L"B":L"A",{x-17,303,34,34},17,0xffffff,true,1);
        }
        g.fill({35,354,W-70,4},0xf2e7d4,2);
        g.fill({35,354,(W-70)*(frame+1)/85.f,4},0xe8a143,2);
        g.label(L"1/3 speed",{301,370,113,38},15,muted,true,2);
    }
};

int run(){
    Surface screen;
    CHECK(screen.resize(W*S,H*S));
    Artist artist;
    std::vector<Color> image(W*S*H*S);
    Monitor mon;mon.screen=mon.work={-7000,-3000,7000,3000};
    Motion motion;Follow follow;TractionMeter meter;
    motion.start(0,origin,heading);
    motion.rest=0;motion.response=2;motion.allowShake=false;
    motion.button(0,1,true,origin);
    meter.start();
    Overlay overlay;
    _setmode(_fileno(stdout),_O_BINARY);
    for(int j=0;j<85;++j){
        double t=double(j)/hz;
        V at=vec(point(origin+forward(heading)*(float(t)*size*rate)));
        Pose p=follow.sample(motion,t,at,1,false,size,quickFollow);
        V c=follow.next(t,at,p,mon,size,Ink);
        meter.observe(p,Ink,c,size,0,t);
        overlay.sample(p,j);
        // Fixed camera. Apply the same magnification to the rig and pointer.
        V center=target+(c-origin)*zoom,mouse=target+(at-origin)*zoom;
        V paws[2]{};
        Rig rig(p,Ink);
        for(const auto& l:rig.feet)if(!l.front)
            paws[int(l.side<0)]=center+rig.screen(l.pad)*(size*zoom/56.f);
        artist.paint(image.data(),W*S,H*S,size*zoom*S,center*S,p);
        std::fill_n(screen.pixels,W*S*H*S,canvas);
        {
            Painter g(screen.dc,S);
            g.fill({7,8,W-14,H-16},card,23,0xead8bd,1.4f);
            for(int x=44;x<416;x+=30)for(int y=77;y<=288;y+=30)
                g.disk(float(x),float(y),1.3f,0xe8d9c5);
            g.g.Flush(gd::FlushIntentionSync);
        }
        for(int i=0;i<W*S*H*S;++i){
            Color a=image[i];
            if(a>>24)screen.pixels[i]=a+attenuate(screen.pixels[i],255-(a>>24));
        }
        {
            Painter g(screen.dc,S);
            overlay.draw(g,j,mouse,paws);
            g.g.Flush(gd::FlushIntentionSync);
        }
        int header[]={j,rnd(at.x),rnd(at.y)};
        CHECK(fwrite(header,sizeof(header),1,stdout)==1);
        CHECK(fwrite(screen.pixels,4,W*S*H*S,stdout)==W*S*H*S);
    }
    std::fprintf(stderr,"%ls  first %d, %s, %d repeats, %d short steps, %d anchor and %d flat slips\n",
        version,overlay.first,overlay.landings.c_str(),overlay.repeats,overlay.shortSteps,meter.bad,meter.slides);
    CHECK(overlay.first==25&&overlay.landings==expected);
    CHECK(meter.flats&&meter.locks&&!meter.bad&&!meter.slides);
    return 0;
}
}
int main(){
    ULONG_PTR token=0;gd::GdiplusStartupInput options;
    if(gd::GdiplusStartup(&token,&options,nullptr)!=gd::Ok)return 2;
    int code=run();gd::GdiplusShutdown(token);return code;
}
