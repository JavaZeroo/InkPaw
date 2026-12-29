// Build twice against the 1.14.0 and 1.15.0 headers. Both versions receive
// the same synthetic cursor positions and button times, with no real input.
#include "application.hpp"
#include <cstdio>
#include <fcntl.h>
#include <io.h>
#include <vector>
using namespace ink;

namespace {
struct Track {
    App a;
    V mouse{},center{};
    Pose p{};
    float px=0,actual=0;
    Track(float angle,int hz,int size,V start):mouse(start),actual(float(size)){
        a.test=true; a.config.size=size; a.config.pet=Ink;
        a.config.mode=1; a.config.sound=a.config.shake=a.config.volume=false;
        a.config.rest=12; a.config.response=2; a.config.maxSpeed=quickFollow;
        a.monitor.screen=a.monitor.work={0,0,1920,1080};
        a.monitor.hz=hz; a.monitor.dpi=1;
        a.motion.start(0,mouse,angle); a.follow.steps.seed=111;
    }
    void frame(double t){
        float zoom=1;
        center=a.advancePet(t,mouse,actual,zoom,false,{},p);
        px=actual*zoom*a.space.renderScale;
    }
    void press(double t,bool down){a.mouseButton(t,1,down,mouse);}
};

// Verify both the support anchors and all consecutive visibly flat pads
// in actual desktop pixels, before enlarging the scene for the film.
struct Pins {
    struct Pad {V fixed{},prev{};bool pin=false,flat=false;};
    Pad last[4]{};
    int anchorChecks=0,flatChecks=0,errors=0;
    void add(const Track& d){
        Rig r(d.p,Ink);
        for(const auto& leg:r.feet){
            int i=(leg.front?0:2)+int(leg.side<0);
            auto& f=last[i];
            V at=d.center+r.screen(leg.pad)*(d.px/56.f);
            bool pin=d.p.ground.contact[i].support;
            bool flat=r.air<.0005f&&std::abs(leg.pad.z-3.42f)<.0005f;
            if(pin&&!f.pin)f.fixed=at;
            if(pin&&f.pin){
                ++anchorChecks;
                if((at-f.fixed).len()>.0025f)++errors;
            }
            if(flat&&f.flat){
                ++flatChecks;
                if((at-f.prev).len()>.0025f)++errors;
            }
            f={f.fixed,at,pin,flat};
        }
    }
};

constexpr int W=1280,H=720,A=566,B=331;
struct Shot{
    const wchar_t *title,*input,*left,*right;
    int frames,first,repeat;
};
const Shot scenes[]={
    {L"慢拖时，后脚怎么落地？",L"40 px 黑猫，60 Hz。按住左键以 48 px/s 向下拖动，彩环标出承重的后脚。",L"同一只脚有时会连续落地",L"两只后脚轮流承重",300,96,1},
    {L"再看一次，放慢到四分之一",L"同一段拖动。下方的圆点按落地顺序亮起，两种颜色对应两只后脚。",L"同色相邻表示同一只脚连续落地",L"交替落地，着地的脚保持原位",240,163,4},
    {L"跨到 200% 的屏幕，立即按下",L"从 100% 跨到 200%，按下后移动 8 个物理像素。新屏拖动阈值为 10 像素。",L"沿用旧屏的比例，误判为拖动",L"按下点在新屏，识别为点击",216,0,2},
    {L"反方向跨屏，移动同样的距离",L"从 200% 跨到 100%，按下后仍移动 8 个物理像素。新屏拖动阈值为 5 像素。",L"误判为点击，松手后多拍一下",L"达到拖动阈值，松手不补拍",216,0,2}
};
struct Note {int id,n,t,mouseX,mouseY,press,count,history,drag;};
struct Scene {
    const Shot& shot;
    int id;
    Track run;
    int last=-1,hits=0,history=0,previous=-1,drag=-1;
    bool was[2]{};
    Pins pins;
    void screen(bool high){
        auto& m=run.a.monitor;
        m.screen=m.work=high?RECT{0,0,3840,2160}:RECT{-1920,0,0,1080};
        m.dpi=high?2.f:1.f;run.actual=84*m.dpi;
    }
    Scene(int i):shot(scenes[i]),id(i),run(i<2?0:pi/2,i<2?60:120,i<2?40:84,i<2?V{640,180}:V{i==2?-1.f:1.f,560}){
        if(i<2){run.press(0,true);for(int j=0;j<shot.first;j++)walk(j);}
        else {screen(i==3);for(int j=0;j<66;j++)run.frame(j/120.);}
    }
    void walk(int j){
        double t=j/60.;
        run.mouse=vec(point(V{640,180}+V{0,float(t)*48.f}));run.frame(t);
        for(int k=0;k<2;k++){
            bool down=run.p.ground.contact[k+2].support;
            if(j>=90&&down&&!was[k]){
                if(last==k)hits++;
                last=k;
                // Two bits per landing for the last eight colored dots.
                history=(history*4+k+1)&65535;
            }
            was[k]=down;
        }
    }
    Note tick(int j,Color* dst){
        int k=j/shot.repeat+shot.first;
        int ms=id<2?rnd(k/60.f*1000):rnd((k-30)/120.f*1000);
        if(k!=previous){
            previous=k;
            if(id<2)walk(k);
            else{
                double t=(k+66)/120.;
                // Deliver the press before the next display update.
                if(k==30){run.mouse.x*=-1;run.press(t,true);screen(id==2);}
                if(k==35)run.mouse.y+=8;
                if(k==36)run.press(t,false);
                run.frame(t);
                if(k==35)drag=run.a.motion.isDrag;
            }
            pins.add(run);
        }
        float z=id<2?3.8f:1.07f;
        V target=id<2?V{283,236}:V{300,229}+V{run.mouse.x,run.mouse.y-560}*z;
        V center=target+(run.center-run.mouse)*z;
        run.a.artist.paint(dst,A,B,run.px*z,center,run.p,run.a.config.style());
        // A faint ground grid scrolls by exactly the distance of the
        // synthetic pointer. Colored rings identify the load-bearing paws.
        if(id<2){
            Rig rig(run.p,Ink);
            for(const auto& leg:rig.feet){
                if(leg.front)continue;
                int k=int(leg.side<0);
                if(!run.p.ground.contact[2+k].support)continue;
                auto pos=point(center+rig.screen(leg.pad)*(run.px*z/56.f));
                for(int dy=-7;dy<=7;dy++)for(int dx=-7;dx<=7;dx++){
                    int r=dy*dy+dx*dx,u=pos.x+dx,v=pos.y+dy;
                    if(r<=36&&r>=12&&u>=0&&u<A&&v>=0&&v<B)
                        dst[v*A+u]=k?0xffe38c31:0xff009880;
                }
            }
        }
        int x=rnd(target.x),y=rnd(target.y);
        for(int m=-7;m<=7;++m)for(int n=-7;n<=7;++n){
            int r=m*m+n*n;
            if(r<=45)dst[(y+m)*A+x+n]=r>22?0xff71461a:0xffffbb49;
        }
        return {id,j,ms,rnd(run.mouse.x),rnd(run.mouse.y),int(id<2||(k>=30&&k<36)),hits,history,drag};
    }
};
#ifdef SECOND
constexpr Color pine=0x153d35,moss=0x0c704f,gray=0x51675f,yellow=0xf4b14b;
void compose(Surface& screen,Note notes[2],const Color* pixels[2]){
    auto id=notes[0].id; const auto& sh=scenes[id]; int t=notes[0].t;
    {
        Painter g(screen.dc,1);
        g.fill({0,0,W,H},0xf8f6ef);
        wchar_t s[112];
        swprintf(s,112,L"0%d  /  04",id+1);
        g.fill({40,35,102,40},pine,20);
        g.label(s,{40,34,102,40},18,0xffffff,true,1);
        g.label(sh.title,{158,18,810,70},38,pine,true);
        g.label(sh.input,{41,82,925,41},21,gray);
        g.label(L"墨爪   InkPaw",{941,25,300,45},25,pine,true,2);
        g.label(L"1.15.0  动作对比",{915,79,326,42},19,moss,true,2);
        for(int i=0;i<2;++i){
            auto e=notes[i]; float x=40.f+614*i;
            g.fill({x,147,586,461},i?0xe1f2e7:0xffffff,23,i?0xc6e4d3:0xe4e3d8,1.5f);
            g.label(i?L"1.15.0":L"1.14.0",{x+22,156,245,40},23,i?moss:gray,true);
            if(id<2){
                for(int u=0;u<13;++u)for(int v=-1;v<9;++v){
                    float dy=v*38.f+std::fmod(3780.f-e.mouseY*3.8f,38.f);
                    if(dy>0&&dy<291)g.disk(x+65+u*38,214+dy,1.4f,i?0xbdddcf:0xe5e2d9);
                }
                swprintf(s,112,L"同脚连踩   %d 次",e.count);
                g.label(s,{x+334,158,228,38},19,e.count?0xa74d20:pine,true,2);
                for(int k=0;k<8;++k){
                    int code=(e.history>>(k*2))&3;
                    g.disk(x+379-25.f*k,515,k?7:9,code==1?0x009880:code==2?0xe38c31:0xd7ded2);
                }
            }else{
                const wchar_t* result=e.drag<0?L"等待移动":e.drag?L"拖动":L"点击";
                g.label(result,{x+314,158,245,38},20,i?pine:gray,true,2);
            }
            g.label(i?sh.right:sh.left,{x+5,540,576,50},22,i?pine:gray,i,1);
        }
        const wchar_t* op=id<2?L"向下拖动":t<0?L"准备跨屏":t<42?L"在新屏按下":t<50?L"移动 8 px":L"松开左键";
        g.fill({41,628,209,40},notes[0].press?yellow:0xe2e9de,19);
        g.label(op,{41,628,209,40},18,pine,true,1);
        swprintf(s,112,L"%d ms",t);
        g.label(s,{267,626,181,43},19,gray,true);
        g.label(id?L"相同输入   /   原生动画   /   ¼ 倍速":L"相同输入   /   原生动画   /   原速",{600,626,640,43},19,gray,false,2);
        for(int k=0;k<4;++k){
            float x=42.f+k*301;
            g.fill({x,687,293,5},0xdadfd4,2.5f);
            float v=k<id?1.f:k>id?0.f:float(notes[0].n+1)/sh.frames;
            if(v>0)g.fill({x,687,293*v,5},k==id?moss:pine,2.5f);
        }
        g.g.Flush(gd::FlushIntentionSync);
    }
    for(int side=0;side<2;++side)for(int y=0;y<B;++y){
        Color* d=screen.pixels+(205+y)*W+50+614*side;
        for(int x=0;x<A;++x){
            Color p=pixels[side][y*A+x];
            if(p>>24)d[x]=p+attenuate(d[x],255-(p>>24));
        }
    }
}
#endif
int film(){
    std::vector<Color> buf(A*B);
    _setmode(_fileno(stdout),_O_BINARY);
#ifdef SECOND
    _setmode(_fileno(stdin),_O_BINARY);
    std::vector<Color> before(A*B);
    Surface screen;if(!screen.resize(W,H))return 9;
    FILE* log=fopen("movie.csv","w");
    if(!log)return 11;
    fprintf(log,"scene,frame,ms,oldHits,newHits,oldHistory,newHistory,oldDrag,newDrag\n");
#endif
    for(int id=0;id<int(std::size(scenes));++id){
        Scene s(id);
        int left=A,top=B,right=0,bottom=0;
        for(int j=0;j<s.shot.frames;++j){
            auto e=s.tick(j,buf.data());
            for(int y=0;y<B;y++)for(int x=0;x<A;x++)if((buf[y*A+x]>>24)>=5){
                top=std::min(top,y);bottom=std::max(bottom,y);
                left=std::min(left,x);right=std::max(right,x);
            }
#ifndef SECOND
            if(fwrite(&e,sizeof(e),1,stdout)!=1||fwrite(buf.data(),sizeof(Color),A*B,stdout)!=A*B)return 3;
#else
            Note old{};
            if(fread(&old,sizeof(old),1,stdin)!=1||fread(before.data(),sizeof(Color),A*B,stdin)!=A*B)return 4;
            if(old.id!=id||old.n!=e.n||old.t!=e.t||old.mouseX!=e.mouseX||old.mouseY!=e.mouseY||old.press!=e.press)return 5;
            Note notes[2]={old,e};const Color* p[2]={before.data(),buf.data()};
            compose(screen,notes,p);
            fprintf(log,"%d,%d,%d,%d,%d,%d,%d,%d,%d\n",
                    id,j,e.t,old.count,e.count,old.history,e.history,old.drag,e.drag);
            if(j==s.shot.frames-1){
                if(id<2&&(old.count!=3||e.count!=0))return 8;
                if(id>=2&&(old.drag!=int(id==2)||e.drag!=int(id==3)))return 8;
            }
            if(fwrite(screen.pixels,4,W*H,stdout)!=W*H)return 6;
#endif
        }
        fprintf(stderr,"Scene %d: %d..%d x %d..%d, repeated landings %d, slips %d\n",id,left,right,top,bottom,s.hits,s.pins.errors);
        if(left<2||right>=A-2||top<2||bottom>=B-2||s.pins.errors||
           !s.pins.anchorChecks||!s.pins.flatChecks)return 7;
    }
#ifdef SECOND
    fclose(log);
#endif
    return 0;
}
}
int main(){
    ULONG_PTR token=0;gd::GdiplusStartupInput input;
    if(gd::GdiplusStartup(&token,&input,nullptr)!=gd::Ok)return 2;
    int code=film();gd::GdiplusShutdown(token);return code;
}
