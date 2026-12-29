// Stream the real InkPaw animation over a synthetic mouse path. No desktop capture.
#include "application.hpp"
#include <cstdio>
#include <fcntl.h>
#include <io.h>
using namespace ink;

int wmain(){
    _setmode(_fileno(stdout),_O_BINARY);
    constexpr int w=420,h=456,rate=120;
    constexpr float size=84,zoom=2.4f;
    std::vector<Color> pixels(w*h);
    Settings cfg;cfg.pet=XiaoHei;cfg.size=int(size);
    Motion motion;Follow follow;Artist art;ShortcutPlayer keys;
    Monitor mon;mon.screen=mon.work={-8000,-8000,8000,8000};
    // The opening lineup uses the exact same rig and palette. The three
    // bodies are seated with the gaze at rest, before a head turn.
    for(int f=0;f<144;++f)for(int j=0;j<3;++j){
        Pose q=sample(Sit,0,-pi*.5f*j);
        q.time=f/60.f;
        if(j==1)q.time*=1.29f;
        naturalBlink(q);
        art.paint(pixels.data(),w,h,274.4f,{210,241},q,{XiaoHei,false,false});
        if(fwrite(pixels.data(),4,pixels.size(),stdout)!=pixels.size())return 1;
    }
    motion.start(0,{146,190},.42f);motion.response=2;
    motion.rest=2;
    // Feed 120 Hz samples. Export every other frame with subpixel placement.
    for(int i=-48;i<14*rate;++i){
        double t=double(i+48)/rate;
        float v=float(i)/rate;
        auto ramp=[&](float a,float b){return sm(a,b,v);};
        V at{146+119*ramp(.48f,2.26f)+184*ramp(3.25f,3.49f)
                -367*ramp(4.01f,4.36f)+216*ramp(5.73f,7.42f)-29*ramp(12.39f,12.81f)+4*ramp(12.96f,13.28f),
             190-9*ramp(1.05f,1.92f)+9*ramp(3.25f,3.49f)-10*ramp(4.12f,4.44f)
                +12*ramp(6.41f,7.42f)+22*ramp(12.53f,13.27f)};
        at=vec(point(at));
        if(i==309||i==651||i==1440)motion.button(t,1,true,at);
        if(i==320||i==899||i==1450)motion.button(t,1,false,at);
        if(i==946||i==1049)
            keys.play(i==946?Shortcut::Copy:Shortcut::Paste,t,std::sin(motion.facingNow()));
        auto p=follow.sample(motion,t,at,1,false,size,cfg.maxSpeed);
        V center=follow.next(t,at,p,mon,size,XiaoHei,false);
        if(keys.active(t))p.keys=keys.frame(t);
        center=follow.finish(t,center,at,p,mon,size,XiaoHei,true);
        if(i<0||i%2)continue;
        V world=center*zoom;
        V origin{std::floor(world.x)-w/2,std::floor(world.y)-260};
        art.paint(pixels.data(),w,h,size*zoom,world-origin,p,cfg.style());
        float header[]={origin.x,origin.y,at.x*zoom,at.y*zoom,float(motion.buttons),
                        p.step,p.run,p.drag,p.sit,p.sleep,p.gaze.amount,p.paw,p.keys.current.weight};
        if(fwrite(header,sizeof(float),std::size(header),stdout)!=std::size(header)
            ||fwrite(pixels.data(),sizeof(Color),pixels.size(),stdout)!=pixels.size())return 1;
    }
    return fflush(stdout)!=0;
}
