// Offline animation preview using the same motion, placement and drawing
// code as the desktop app. Outputs a 1280 x 720 x 60 Hz stream of BGRX pixels.
#include "../src/application.hpp"
#include <io.h>
#include <fcntl.h>
using namespace ink;
constexpr float zoom=4.f/3.f;
struct Film {
    Surface frame,animal,yarn;
    Artist artist;
    Playground ball;
    Canvas wool;
    Monitor screen;
    Motion engine;
    TextSpace space;
    Follow follow;
    Film(){
        frame.resize(1280,720);animal.resize(558,606);yarn.resize(164,138);
        screen.screen={0,0,960,540};screen.work={30,66,930,484};
    }
    void blit(Surface& a,V at){
        BLENDFUNCTION blend{AC_SRC_OVER,0,255,AC_SRC_ALPHA};
        GdiAlphaBlend(frame.dc,rnd(at.x),rnd(at.y),a.width,a.height,a.dc,0,0,a.width,a.height,blend);
    }
    void cat(const Pose& p,V at,float px){
        V base{279,331};
        artist.paint(animal.pixels,animal.width,animal.height,px*zoom,base,p);
        blit(animal,at*zoom-base);
    }
    void header(bool edit,float progress,const wchar_t* mode){
        Painter a(frame.dc,zoom);
        a.g.Clear(Painter::rgb(0xfffdf8));
        a.fill({40,28,49,38},0xffdf9e,12);
        a.label(edit?L"01":L"02",{40,27,49,38},18,0x654728,true,1);
        a.label(edit?L"打字时，小猫会给文字让位":L"拖动时，后腿交替迈步",{101,20,632,53},25,graphite,true);
        a.spark(799,46,11,0xf3a925);
        a.label(L"墨爪  1.11",{817,25,98,42},17,graphite,true,2);
        a.fill({40,91,880,365},0xf4f2ed,23);
        for(int i=0;i<30;i++)for(int j=0;j<12;++j)
            a.disk(73+i*28.f,119+j*28.f,1.02f,0xe2ded7);
        a.fill({69,482,159,32},0xffedc9,16);
        a.disk(87,498,4.3f,0xd6901c);
        a.label(mode,{99,480,129,36},14,0x775328,true);
        a.fill({256,496,629,4},0xeae6df,2);
        float value=629*sat(progress);
        if(value>3)a.fill({256,496,value,4},0xe7a62b,2);
        a.disk(256+value,498,6,graphite);
    }
    void editor(int i){
        float t=i/60.f;
        float walk=sm(3.2f,4.19f,t);
        V at{267+461*walk,385-171*sm(3.2f,3.57f,t)+16*sm(3.62f,4.19f,t)};
        if(i==0)engine.start(0,at);
        double time=25.0+t;
        auto pose=engine.update(time,at,1,false,119);
        auto normal=follow.next(time,at,pose,screen,119,Ink);
        FieldInfo f;f.field={83,291,877,422};
        auto box=protectedText(f,point(at),screen.work,1,119);
        auto center=space.place(time,at,normal,119,1,screen.work,t>=.66f&&t<3.22f?box:RECT{},false,pose,engine);
        header(true,t/4.85f,t<.66f?L"鼠标停在框里":t<3.23f?L"自动走到旁边":L"重新跟随鼠标");
        {
            Painter a(frame.dc,zoom);
            a.fill({83,295,794,131},0xeae4d7,18);
            a.fill({83,291,794,131},0xffffff,18,0xe6ab42,1.65f);
            std::wstring line=L"今天写完这段，就陪小猫玩一会儿毛线球。";
            size_t n=std::min(line.size(),size_t(3+std::max(0.f,t-.665f)*8.75f));
            for(size_t k=0;k<n;k++)
                a.label(line.substr(k,1).c_str(),{110.f+25.f*k,312,33,48},24,graphite,false,1);
            if(fract(1.56f*t)<.56f||(t>.59f&&t<2.65f))a.fill({115.f+25.f*n,322,2,28},0xd89114);
            a.spark(833,382,7,0xffbd45);a.spark(844,373,3.65f,0xf2a93e);
        }
        cat(pose,center,119*space.renderScale);
        {
            Painter a(frame.dc,zoom);
            if(at.y>291){
                a.line(at.x,at.y-10,at.x,at.y+10,graphite,1.6f);
                a.line(at.x-3,at.y-10,at.x+3,at.y-10,graphite,1.6f);
                a.line(at.x-3,at.y+10,at.x+3,at.y+10,graphite,1.6f);
            }else{
                a.disk(at.x,at.y,6.5f,0xffffff);a.disk(at.x,at.y,5,graphite);a.disk(at.x,at.y,3,amber);
            }
        }
    }
    void dragging(int i){
        float t=i/60.f;
        const float px=171;
        float out=sm(.16f,2.85f,t),back=sm(3.55f,5.9f,t);
        V at{247+462*out-394*back,353};
        double time=50.0+t;
        if(i==0){
            engine.start(time-.6,at-V{11,0});
            engine.angle=pi*.5f;
            engine.button(time-.59,1,true,at-V{11,0});
            follow.reset();
            for(int n=29;n>0;--n)engine.update(time-n/60.,at,1,false,px);
        }
        auto pose=engine.update(time,at,1,false,px);
        auto center=follow.next(time,Playground::yarnGrip(at,pose.yaw,1.12f),pose,screen,px,Ink);
        header(false,t/6.3f,t<2.82f?L"按住左键拖动":t<3.56f?L"停下，双脚着地":t<5.92f?L"反向拖动":L"停下，双脚着地");
        {
            Painter a(frame.dc,zoom);
            a.line(94,377,866,377,0xe2ded5,2);
            for(int j=0;j<25;j++)a.line(96+j*32.f,377,96+j*32.f,j%4?381:385,0xd4d0c9,1.5f);
        }
        cat(pose,center,px);
        V offset{66,68};
        ball.yarnTurn=(at.x-247)/22;
        wool.begin(yarn.pixels,yarn.width,yarn.height,1.12f*zoom,offset);
        ball.yarnArt(wool);
        blit(yarn,at*zoom-offset);
        Painter a(frame.dc,zoom);
        a.disk(at.x,at.y,5.4f,0xffffff);a.disk(at.x,at.y,4.1f,graphite);a.disk(at.x,at.y,2.4f,0xff802d);
    }
    int render(){
        for(int i=0;i<672;i++){
            if(i<294)editor(i);
            else dragging(i-294);
            GdiFlush();
            if(fwrite(frame.pixels,4,1280*720,stdout)!=1280*720)return 1;
        }
        return 0;
    }
};
int wmain(){
    _setmode(_fileno(stdout),_O_BINARY);
    ULONG_PTR token=0;gd::GdiplusStartupInput p;gd::GdiplusStartup(&token,&p,nullptr);
    int ok=Film{}.render();
    gd::GdiplusShutdown(token);
    return ok;
}
