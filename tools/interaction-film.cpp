// Windows-only native 1.13 / 1.14 comparison using identical synthetic inputs.
#include "application.hpp"
#include <vector>
#include <array>
#include <cstdio>
#include <string>
#include <cstdlib>
#include <cmath>
using namespace ink;

// Only App::advancePet with synthetic data. No real window or input handling.
struct Track {
    App a;
    V mouse{},center{};
    Pose p{};
    float px=0,actual=0;
    Track(float angle,int hz=120,int size=84,float dpi=1.f,V point={960,540},Pet pet=XiaoHei,int mode=1){
        mouse=point;
        a.test=true; a.config.size=size; a.config.pet=pet;
        a.config.mode=mode; a.config.sound=a.config.shake=a.config.volume=false;
        a.config.rest=12; a.config.response=2; a.config.maxSpeed=quickFollow;
        a.monitor.screen=a.monitor.work={0,0,1920,1080};
        a.monitor.hz=hz; a.monitor.dpi=dpi;
        a.motion.start(0,mouse,angle); a.follow.steps.seed=111;
        actual=px=std::min(432.f,size*dpi);
    }
    void frame(double t,RECT zone={}){
        float zoom=1;
        center=a.advancePet(t,mouse,actual,zoom,false,zone,p);
        px=actual*zoom*a.space.renderScale;
    }
    void press(double t,bool down,int bit=1){a.mouseButton(t,bit,down,mouse);}
    void key(double t,Shortcut cmd){a.react(cmd,t,false);}
    void focus(RECT box){a.writing.s.box=box;a.writing.s.owner=(HWND)1;}
    void settle(double until,RECT box={}){
        for(double t=0;t<until-.00001;t+=1./std::max(a.activeHz,1))frame(t,box);
    }
    float miss(V target)const{
        Rig r(p,Pet(a.config.pet));float gap=9999;
        for(auto& leg:r.feet)if(leg.swat)
            gap=std::min(gap,(center+r.screen(leg.pad)*(px/56.f)-target).len());
        return gap;
    }
};
struct Pins{
    struct Pad{V fixed{},prev{};bool pin=false,flat=false;};
    Pad last[4]{};
    float peak=0,flatMax=0;int n=0,m=0,errors=0;
    void add(const Track& d){
        Rig r(d.p,Pet(d.a.config.pet));
        for(auto& l:r.feet){
            auto& f=last[(l.front?0:2)+int(l.side<0)];
            V at=d.center+r.screen(l.pad)*(d.px/56.f);
            bool pin=d.p.ground.contact[&f-last].support;
            bool level=r.air<.0005f&&std::abs(l.pad.z-3.42f)<.0005f;
            if(pin&&!f.pin)f.fixed=at;
            if(pin&&f.pin){
                float v=(at-f.fixed).len();peak=std::max(peak,v);++n;
                if(v>.0025f)++errors;
            }
            if(level&&f.flat){
                float v=(at-f.prev).len();flatMax=std::max(flatMax,v);++m;
                if(v>.0025f)++errors;
            }
            f.prev=at;f.flat=level;f.pin=pin;
        }
    }
};
#include <io.h>
#include <fcntl.h>

namespace {
struct Area {
    V pointer{960,524};
    RECT box{},band{};
    Area(){
        FieldInfo field;
        field.edit=true;field.caret={960,513,962,535};
        field.field={725,504,1195,544};
        box=protectedText(field,point(pointer),RECT{0,0,1920,1080},1,84);
#ifdef SECOND
        band=readingLine(field,point(pointer),1);
#endif
    }
};
float shut(const Pose& p,Pet kind){
    Rig rig(p,kind);
#ifdef SECOND
    float sleep=p.eyeSleep();
#else
    float sleep=p.sleep;
#endif
    return std::max({sleep,p.blink,rig.key.shut,sm(.50f,.79f,p.meow),p.yawn,p.purr});
}

constexpr int W=1280,H=720,A=566,B=331;
struct Shot{
    const wchar_t *title,*input,*left,*right;
    int fps,frames,pre;
    double t;
    float yaw,z;
    V dot;
};
const Shot scenes[]={
    {L"点了两下，爪子拍了几下？",L"在同一处双击，间隔 120 毫秒。留意金色圆点旁的两次落爪。",
     L"第二次按下打断第一拍",L"第一拍落下，轻轻回弹再拍一次",240,240,48,.8,0,2.09f,{274,245}},
    {L"松手后，还会拍向原处吗？",L"向右拖 36 像素，85 毫秒松手。首帧后模拟 150 毫秒卡顿。虚线圈标出起点。",
     L"恢复绘制后，仍向起点拍下",L"松手时复核位移，取消旧的拍爪",240,240,48,2.25,0,1.93f,{237,234}},
    {L"打字时，先让文字露出来",L"输入区刚被识别。两边走完全程的时间和落脚位置都相同。",
     L"等身体走开，文字才逐渐露出",L"走开时短暂变淡，到旁边恢复",120,204,42,3.,pi,1.14f,{283,239}},
    {L"小猫打盹时，按下 Ctrl + F",L"让它稍稍抬头，看一眼放大镜。身体保持趴着，动作结束再合上眼睛。",
     L"眼睛闭着，放大镜照常出现",L"抬头看一眼，接着睡",120,228,42,17.,0,2.43f,{280,236}}
};
struct Note{int id,n,t,mouseX,mouseY,press,count;float mask,high,eye;};
struct Scene {
    const Shot& shot;
    int id;
    Area area;
    Track run;
    Canvas mark;
    std::vector<Color> data;
    bool prior=false;
    int hits=0,events=0;
    Pins pins;
    Scene(int i):shot(scenes[i]),id(i),run(shot.yaw,shot.fps,84,1,area.pointer){
        run.settle(shot.t-double(shot.pre)/shot.fps);
    }
    Note tick(int j,Color* dst){
        int current=j-shot.pre;
        double age=double(current)/shot.fps;
        double time=shot.t+age;
        bool skip=false,press=false;
        if(id==0){
            const double keys[]={0,.04,.12,.16};
            while(events<4&&age+1.e-8>=keys[events]){
                run.press(shot.t+keys[events],events%2==0);++events;
            }
            press=events%2;
        }else if(id==1){
            if(current==0)run.press(time,true);
            if(current>0&&current<=36)skip=true;
            if(current>0)run.mouse=area.pointer+V{float(rnd(36*sm(0,.085f,float(age)))),0};
            if(current==21)run.press(shot.t+.085,false);
            press=current>=0&&current<21;
        }else if(id==2){
            if(!current)run.focus(area.box);
        }else if(id==3&&!current)run.key(time,Shortcut::Find);
        float alpha=1;
        if(!skip){
            run.frame(time,id==2&&current>=0?area.box:RECT{});
#ifdef SECOND
            if(id==2){
                // Measure at the unzoomed desktop resolution. The film
                // only magnifies the scene after the app chooses opacity.
                if(current>=0)run.a.writing.s.line=area.band;
                auto& frame=run.a.pet.frame;
                if(!frame.resize(240,256))std::abort();
                V corner=vec(point(run.center))-V{120,128};
                run.a.artist.paint(frame.pixels,240,256,run.px,run.center-corner,run.p,run.a.config.style());
                alpha=run.a.petAlpha(time,point(corner),run.p)/255.f;
            }
#endif
            run.a.artist.paint(dst,A,B,run.px*shot.z,shot.dot+(run.center-area.pointer)*shot.z,run.p,run.a.config.style());
            if(id<2){
                int side=2*rnd(shot.z*14)+1;
                auto cue=run.a.cue;
                data.resize(side*side);
                Marker::raster(mark,data.data(),side,shot.z,1,cue.down,255,cue.pulse);
                V pos=shot.dot+(run.mouse-area.pointer)*shot.z;
                for(int y=0;y<side;++y)for(int x=0;x<side;++x){
                    int at=(rnd(pos.y)+y-side/2)*A+rnd(pos.x)+x-side/2;
                    Color fg=data[y*side+x];dst[at]=fg+attenuate(dst[at],255-(fg>>24));
                }
            }
            bool hit=run.p.reach>.99f&&run.miss(area.pointer)<.5f;
            if(hit&&!prior)++hits;
            prior=hit;
            pins.add(run);
            if(alpha<1)for(int i=0;i<A*B;++i)dst[i]=attenuate(dst[i],rnd(alpha*255));
        }
        return {id,j,rnd(age*1000),rnd(run.mouse.x),rnd(run.mouse.y),int(press),hits,alpha,run.p.reach,shut(run.p,XiaoHei)};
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
        g.label(L"1.14.0  动作对比",{915,79,326,42},19,moss,true,2);
        for(int i=0;i<2;++i){
            auto e=notes[i]; float x=40.f+614*i;
            g.fill({x,147,586,461},i?0xe1f2e7:0xffffff,23,i?0xc6e4d3:0xe4e3d8,1.5f);
            g.label(i?L"1.14.0":L"1.13.0",{x+22,156,245,40},23,i?moss:gray,true);
            if(id<2)swprintf(s,112,L"%ls   %d %ls",id?L"起点落爪":L"落爪",e.count,L"次");
            if(id==2)swprintf(s,112,L"不透明度   %d%%",rnd(e.mask*100));
            if(id==3)swprintf(s,112,L"%ls",e.eye<.55f?L"睁眼":e.eye>.94f?L"闭眼":L"眯眼");
            g.label(s,{x+335,158,228,38},19,i?moss:gray,true,2);
            if(id==1&&t>=0){
                float dx=x+10+sh.dot.x, dy=205+sh.dot.y;
                for(int k=0;k<12;++k){
                    V d=forward(k*pi/6);
                    g.disk(dx+d.x*17,dy+d.y*17,1.8f,0xda924b);
                }
            }
            if(id==2){
                float dx=x+10+sh.dot.x,dy=205+sh.dot.y;
                g.fill({dx-267.9f,dy-22.8f,535.8f,45.6f},0xffffff,9,t<0?0xc6cdc6:0x319d77,2);
                if(t>=0){
                    g.label(L"下午三点见",{dx-157,dy-21,154,42},23,pine,false,2);
                    g.line(dx,dy-13,dx,dy+13,moss,2);
                }
            }
            g.label(i?sh.right:sh.left,{x+5,540,576,50},22,i?pine:gray,i,1);
        }
        const wchar_t* op=L"准备";
        if(t>=0){
            if(id==0)op=t<120?L"第一次按下":L"第二次按下";
            if(id==1)op=t<85?L"按下并拖动":t<=150?L"已松手，仍在卡顿":L"已恢复绘制";
            if(id==2)op=L"已识别编辑区";
            if(id==3)op=L"Ctrl + F";
        }
        g.fill({41,628,209,40},(notes[0].press||((id>=2)&&t>=0&&t<320))?yellow:0xe2e9de,19);
        g.label(op,{41,628,209,40},18,pine,true,1);
        swprintf(s,112,L"%d ms",t);
        g.label(s,{267,626,181,43},19,gray,true);
        g.label(sh.fps==240?L"相同输入   /   原生动画   /   ¼ 倍速":L"相同输入   /   原生动画   /   ½ 倍速",{600,626,640,43},19,gray,false,2);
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
    fprintf(log,"scene,frame,ms,oldHits,newHits,opacity,oldClosed,newClosed\n");
#endif
    for(int id=0;id<4;++id){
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
            fprintf(log,"%d,%d,%d,%d,%d,%.3f,%.3f,%.3f\n",id,j,e.t,old.count,e.count,e.mask,old.eye,e.eye);
            if(fwrite(screen.pixels,4,W*H,stdout)!=W*H)return 6;
#endif
        }
        fprintf(stderr,"Scene %d: %d..%d x %d..%d, %d contacts, slips: %d\n",id,left,right,top,bottom,s.hits,s.pins.errors);
        if(left<2||right>=A-2||top<2||bottom>=B-2||s.pins.errors)return 7;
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
