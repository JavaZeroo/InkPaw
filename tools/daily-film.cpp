// Build once with 1.11 headers and -DINKPAW_111, then with 1.12 headers.
// The two renderers receive the same 120 Hz input. No real desktop is read.
#include "application.hpp"
#include <cstdio>
#include <fcntl.h>
#include <io.h>
using namespace ink;
constexpr int W=1600,H=900;
struct Chapter {
    const wchar_t *name,*before,*after,*description;
    int frames,ticks;
    float scale,heading;
    V start,focus;
};
const Chapter scenes[]={
    {L"停在图标旁",L"停稳后仍挡住图标",L"站定时给图标留出位置",
     L"鼠标向上移动 240 像素后停住。观察金色圆点下方的按钮。",186,2,1.02f,pi,{960,730},{370,396.8f}},
    {L"快划后点击",L"停下来对着空处挥爪",L"落点亮一下，继续追赶",
     L"用 0.2 秒向右移动 720 像素，停 0.1 秒后单击。两边的按下时刻完全相同。",192,1,.772f,pi*.5f,{400,480},{105,259}},
    {L"近距离拍爪",L"抬爪时被脸颊挡住",L"沿脸颊外侧起爪，俯身拍下",
     L"鼠标留在原地，连续单击两次。留意前爪的弧线和后脚的落点。",163,1,2.46f,pi*.46f,{800,520},{425,333}},
    {L"慢慢拖动",L"零散的鼠标信号让后腿抖动",L"攒够一步的距离，再交替换脚",
     L"左键持续按住，以每秒约 15 像素向右拖动。背景点阵的一格相当于 10 像素。",249,2,3.f,pi*.5f,{770,510},{285,274}},
    {L"反向长拖",L"目标在左边，身体仍朝右",L"先转向，再追上并抓住",
     L"按住左键，向左快速移过 1,300 像素。上方放大同一帧的姿势，下方保留完整路线。",196,2,.49f,pi*.5f,{1610,420},{685,343}},
    {L"输入框内滚动",L"滚动后又回到文字上",L"认得原来的编辑区，留在外面",
     L"开始编辑后，小黑先让开。1.5 秒时在框内滚动一格，模拟输入区域保持不变。",244,2,1.f,-.68f,{960,650},{370,268}},
    {L"轻滚与连续滚动",L"微动也翻身，连续滚动不停转",L"微动只动耳朵，连续滚动只翻一次",
     L"先给一个很小的滚轮信号，随后连续滚动。翻身也可以在偏好设置中关闭。",231,2,2.5f,-.47f,{900,520},{308,328}},
};
constexpr int countScenes=int(std::size(scenes));
struct Picture {
    struct Header {
        int scene,frame,width,height,mode,down;
        float opacity,pulse;
        V cursor,body;
    } h{};
    Surface surface;
    bool store(FILE* out)const{
        return fwrite(&h,sizeof(h),1,out)==1&&fwrite(surface.pixels,sizeof(Color)*h.width*h.height,1,out)==1;
    }
    bool read(FILE* in,int s,int f){
        if(fread(&h,sizeof(h),1,in)!=1||h.scene!=s||h.frame!=f||h.width<=0||h.width>1000||
           h.height<=0||h.height>1000||!surface.resize(h.width,h.height))return false;
        return fread(surface.pixels,sizeof(Color)*h.width*h.height,1,in)==1;
    }
};
struct Scene {
    App a;
    int id,previous;
    Chapter c;
    V at{},center{};
    Pose p;
    Scene(int index):id(index),previous(index==3?-150:-84),c(scenes[index]){
        a.test=true;a.config.pet=XiaoHei;a.config.size=84;a.config.response=2;
        a.config.shake=a.config.sound=false;a.config.mode=1;a.config.maxSpeed=quickFollow;
        a.monitor.work=a.monitor.screen={0,0,1920,1080};a.monitor.hz=120;
        at=c.start;
        if(id==3)at.x-=rnd(15.12f*1.25f);
        a.motion.start(0,at,c.heading);a.motion.allowShake=false;
        a.motion.response=2;a.follow.steps.seed=111;
    }
    void button(double t,bool down){
#ifdef INKPAW_111
        a.writing.mouseAction(t,!down&&!a.motion.isDrag);
        a.motion.button(t,1,down,at);
#else
        a.mouseButton(t,1,down,at);
#endif
    }
    void wheel(double t,int delta){
#ifdef INKPAW_111
        a.writing.mouseAction(t,false);a.motion.scroll(t,float(delta));
#else
        a.wheel(t,float(delta),at);
#endif
    }
    void step(int f){
        double t=(f+(id==3?150:84))/120.;
        if(id==0)at.y=c.start.y-rnd(240*sm(0,63,float(f)));
        if(id==1){
            at.x=c.start.x+rnd(720*sm(0,24,float(f)));
            if(f==36||f==45)button(t,f==36);
        }
        if(id==2){
            if(f==30||f==94)button(t,true);
            if(f==39||f==103)button(t,false);
        }
        if(id==3){
            at.x=c.start.x+rnd(15.12f*f/120);
            if(f==-150)button(t,true);
        }
        if(id==4){
            if(f==40)button(t,true);
            if(f>54)at.x=310;
        }
        if(id==5){
            if(f==0){
                FieldInfo field;field.edit=true;field.field={620,590,1300,710};
                a.writing.s.box=protectedText(field,point(at),a.monitor.work,1,84);
            }
            if(f==180)wheel(t,120);
        }
        if(id==6){
            if(f==30)wheel(t,1);
            if(f>=145&&f<=351&&(f-145)%9==0)wheel(t,120);
        }
#ifdef INKPAW_111
        p=a.follow.sample(a.motion,t,at,1,false,84,quickFollow);
        a.space.prepareAction(t,p,a.motion);
        center=a.follow.next(t,at,p,a.monitor,84,XiaoHei,false);
        bool resume=a.motion.buttons||t-a.motion.clicked<.095||t-a.motion.lastScroll<.12;
        center=a.space.place(t,at,center,84,1,a.monitor.work,a.writing.s.box,resume,p,a.motion);
        center=a.follow.finish(t,center,at,p,a.monitor,84*a.space.renderScale,XiaoHei,a.space.stage==TextSpace::Following);
#else
        float zoom=1;
        center=a.advancePet(t,at,84,zoom,false,a.writing.s.box,p);
#endif
    }
    void frame(Picture& pic,int frame){
        int until=frame*c.ticks;
        while(previous<=until)step(previous++);
        float scale=id==4?1.83f:c.scale;
        V cursor=c.focus+(at-c.start)*c.scale;
        V body=c.focus+(center-c.start)*c.scale;
        float size=84*a.space.renderScale*scale;
        int w=2*rnd(1.12f*size)+12,h=2*rnd(1.37f*size)+12;
        pic.h={id,frame,w,h,id==5?0:1,int(a.motion.buttons!=0),1,0,cursor,body};
        if(!pic.surface.resize(w,h))std::abort();
        V local=V{w*.5f,h*.5f}+(body-vec(point(body)));
        a.artist.paint(pic.surface.pixels,w,h,size,local,p,a.config.style());
#ifndef INKPAW_111
        pic.h.opacity=a.cue.alpha;pic.h.pulse=a.cue.pulse;
        PointerCue cue=a.cue;cue.hot=local+(at-center)*scale;
        cue.clearTarget(pic.surface.pixels,w,h,{},scale);
#endif
    }
};

#ifndef INKPAW_111
struct Film {
    Surface bg,frame,marker;
    Canvas canvas;
    static constexpr Color inkColor=0x1f3029,green=0x246743,muted=0x68736b;
    static constexpr int x0=50,step=763,top=245,region=737,depth=430;
    static constexpr int sideX(int side){return x0+side*step;}
    bool setup(const Scene& scene){
        if(!bg.resize(W,H)||!frame.resize(W,H))return false;
        const auto& c=scene.c;
        Painter g(bg.dc,1);g.g.Clear(Painter::rgb(0xfafbf7));
        g.disk(68,62,16,green);
        for(auto v:{V{49,44},V{64,36},V{81,41},V{91,55}})g.disk(v.x,v.y,6.7f,green);
        g.label(L"墨爪  InkPaw",{111,23,340,64},31,inkColor,true);
        g.fill({349,32,105,43},0xddeedb,22);
        g.label(L"1.12",{349,31,105,43},25,green,true,1);
        g.label(L"罗小黑   /   相同鼠标轨迹对比",{790,22,760,64},27,muted,false,2);
        wchar_t n[16];swprintf(n,16,L"%02d",scene.id+1);
        g.label(n,{51,103,81,71},49,0x82a77b,true);
        g.label(c.name,{145,101,1000,72},48,inkColor,true);
        g.label(c.ticks==1?L"0.5×  慢放":L"1×  原速",{1280,111,265,59},25,muted,true,2);
        for(int side=0;side<2;side++){
            float x=float(sideX(side));
            g.fill({x,199,region,542},side?0xe7f3e7:0xf0f1ed,30);
            for(int xx=0;xx<region-36;xx+=30)
                for(int yy=0;yy<depth-20;yy+=30)
                    g.disk(x+20+xx,top+30+yy,1.45f,side?0xcbdcca:0xd8dcd6);
            g.fill({x+24,216,123,43},side?green:0x606960,21.5f);
            g.label(side?L"1.12":L"1.11",{x+24,215,123,43},26,0xffffff,true,1);
            g.label(side?c.after:c.before,{x+13,669,region-26,59},27,side?green:0x485348,true,1);
            if(scene.id==0){
                float row=top+c.focus.y-240*c.scale;
                g.fill({x+280,row-20,180,40},0xffffff,12,0xc3cec4);
                for(int i=-1;i<=1;i++){
                    V at{x+370+60*i,row};
                    g.fill({at.x-15,at.y-15,30,30},i?0xf2f5f1:0xcbe4cf,7);
                    if(i==0){
                        g.line(at.x,at.y-9,at.x,at.y+9,green,2.6f);
                        g.line(at.x-9,at.y,at.x+9,at.y,green,2.6f);
                    }else if(i<0)g.ring(at.x,at.y,7.7f,muted,2);
                    else g.fill({at.x-7,at.y-7,14,14},0x8d9b8c,3);
                }
            }
            if(scene.id==1||scene.id==4){
                float a=scene.id==1?105:48,b=scene.id==1?661:685,y=top+c.focus.y;
                for(float j=a;j<b-4;j+=14)g.line(x+j,y,x+j+5,y,0xaab8aa,2.1f);
                for(float j:{a,b})g.ring(x+j,y,12,0x93ab98,2);
            }
            if(scene.id==5){
                g.fill({x+30,top+208,680,120},0xffffff,16,0x95b6a0,2);
                g.label(L"今天的散步计划",{x+55,top+211,560,42},19,0x869189,true);
                g.label(L"沿着小河走到桥边，再穿过公园回家。",{x+55,top+250,629,44},27,inkColor);
                g.line(x+514,top+257,x+514,top+287,green,2);
                g.label(L"模拟输入区",{x+56,top+327,260,47},19,muted);
            }
        }
        g.label(c.description,{53,751,1500,68},29,inkColor,true);
        g.label(L"同一输入序列  ·  120 Hz 仿真  ·  大小 84  ·  灵敏  ·  紧跟",{53,807,1280,51},22,muted);
        return true;
    }
    void composite(const Scene& scene,const Picture& pic,int side){
        const auto& h=pic.h;
        int x=sideX(side),state=SaveDC(frame.dc);
        IntersectClipRect(frame.dc,x,top,x+region,top+depth);
        BLENDFUNCTION blend{AC_SRC_OVER,0,255,AC_SRC_ALPHA};
        auto put=[&](V p,float ratio){
            int w=rnd(h.width*ratio),height=rnd(h.height*ratio);
            GdiAlphaBlend(frame.dc,x+rnd(p.x)-w/2,top+rnd(p.y)-height/2,w,height,
                          pic.surface.dc,0,0,h.width,h.height,blend);
        };
        if(scene.id==4){
            put({368.5f,167},1.f);
            put(h.body,scene.c.scale/1.83f);
        }else put(h.body,1);
        float factor=std::max(1.13f,scene.c.scale);
        int n=2*rnd(13*factor)+1;
        auto q=h.cursor;
        if(h.mode&&marker.resize(n,n)){
            Marker::raster(canvas,marker.pixels,n,factor,h.mode,h.down,rnd(255*h.opacity),h.pulse);
            GdiAlphaBlend(frame.dc,x+rnd(q.x)-n/2,top+rnd(q.y)-n/2,n,n,marker.dc,0,0,n,n,blend);
        }else if(scene.id==5){
            Painter g(frame.dc,1);
            float cx=x+q.x,cy=top+q.y;
            g.line(cx,cy-10,cx,cy+10,0x384139,2);
            for(int i:{-1,1})g.line(cx-3,cy+i*10,cx+3,cy+i*10,0x384139,2);
        }
        RestoreDC(frame.dc,state);
    }
    bool render(const Scene& scene,const Picture& before,const Picture& after){
        const auto& c=scene.c;
        int j=scene.id,f=after.h.frame;
        float t=f*c.ticks/120.f;
        if(!BitBlt(frame.dc,0,0,W,H,bg.dc,0,0,SRCCOPY))return false;
        composite(scene,before,0);
        composite(scene,after,1);
        {
            Painter g(frame.dc,1);
            const wchar_t* detail=j==0?(t<.525f?L"上移":L"停止"):
                j==1?(t<.20f?L"快划":t<.30f?L"停下":t<.53f?L"左键按下":L"等待追上"):
                j==2?((t>=.25f&&t<.44f)||(t>=.78f&&t<.97f)?L"左键按下":L"原地点击"):
                j==3?L"持续慢拖":j==4?(t<.333f?L"准备":t<=.45f?L"按住":L"向左长拖"):
                j==5?(t<1.5f?L"开始编辑":t<1.92f?L"滚轮一格":L"继续编辑"):
                (t<1.20f?L"轻微滚动":t<3.f?L"连续滚动":L"停下");
            for(int side=0;side<2;side++){
                float x=float(sideX(side));
                g.label(detail,{x+478,210,230,51},22,muted,false,2);
            }
            wchar_t clock[48];swprintf(clock,48,L"%02d / %02d     %.2f s",j+1,countScenes,t);
            g.label(clock,{1160,807,390,51},22,muted,true,2);
            for(int i=0;i<countScenes;++i){
                float w=(1500.f-(countScenes-1)*10.f)/countScenes;
                float x=x0+i*(w+10);
                g.fill({x,864,w,7},0xdfe6dc,4);
                float filled=i<j?1:i==j?float(f+1)/c.frames:0;
                if(filled>0)g.fill({x,864,w*filled,7},green,4);
            }
        }
        GdiFlush();
        return fwrite(frame.pixels,4,W*H,stdout)==W*H;
    }
};
#endif
int makeFilm(const char* baseline){
    Picture pic;
#ifdef INKPAW_111
    FILE* data=fopen(baseline,"wb");
#else
    FILE* data=fopen(baseline,"rb");
    _setmode(_fileno(stdout),_O_BINARY);
    Film film;Picture old;
#endif
    if(!data)return 2;
    for(int i=0;i<countScenes;i++){
        Scene scene(i);
#ifndef INKPAW_111
        if(!film.setup(scene))return 3;
#endif
        for(int f=0;f<scene.c.frames;f++){
            scene.frame(pic,f);
#ifdef INKPAW_111
            if(!pic.store(data))return 4;
#else
            if(!old.read(data,i,f)||(old.h.cursor-pic.h.cursor).len()>.001f)return 5;
            if(!film.render(scene,old,pic))return 6;
#endif
        }
    }
    return fclose(data)?7:0;
}
int main(int argc,char** argv){
    if(argc!=2)return 1;
    ULONG_PTR token=0;gd::GdiplusStartupInput input;
    if(gd::GdiplusStartup(&token,&input,nullptr)!=gd::Ok)return 8;
    int rc=makeFilm(argv[1]);gd::GdiplusShutdown(token);return rc;
}

