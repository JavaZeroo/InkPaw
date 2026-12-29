// Offline two-version comparison. Only synthetic input is used. No window
// or device is opened and the machine's audio volume is never changed.
#include "application.hpp"
#include <cstdio>
#include <vector>
using namespace ink;
int wmain(int argc,wchar_t** argv){
    if(argc!=3)return 1;
    FILE *csv=_wfopen(argv[1],L"wt"),*out=_wfopen(argv[2],L"wb");
    if(!csv||!out)return 2;
    std::fprintf(csv,"id,scene,frame,x,y,button,yaw,spin,turn\n");
    Monitor screen;screen.screen=screen.work={0,0,2040,1260};
    const int counts[]={99,102,134,186};
    constexpr int w=280,h=284,cx=w/2,cy=162;
    constexpr float dpi=1.5f,logical=84,size=logical*dpi;
    std::vector<Color> image(w*h);
    int n=0;
    for(int scene=0;scene<4;++scene){
        V initial={1000,630};
        if(scene==3)initial.x-=165;
        Motion m;Follow f;Artist artist;
        m.start(100.,initial);m.angle=pi*.5f;m.resetAim(initial);
        for(int i=0;i<counts[scene];++i){
            V at=initial;
            double previous=100.+double(i)/60;
            if(scene==0&&i==13)m.voice(previous);
            if(scene==1&&(i==13||i==35))m.scroll(previous,120);
            bool wait=scene==2&&i>=13&&i<90;
            if(scene==3){
                at.x+=210.f*sm(9,63,float(i));
                if(i==7||i==64)m.button(previous,1,i==7,at);
            }
            double t=100.+double(i+1)/60;
            Pose p=m.update(t,at,dpi,wait,logical);
            auto c=f.next(t,at,p,screen,size,Ink);
            Rig rig(p,Ink);
            float turn=angleDiff(pi*.5f+p.spin,rig.yaw)*180/pi;
            std::fprintf(csv,"%d,%d,%d,%.2f,%.2f,%d,%.6f,%.6f,%.5f\n",n,scene,i,at.x-510,at.y-270,m.buttons,rig.yaw,p.spin,turn);
            V corner{float(rnd(c.x)-cx),float(rnd(c.y)-cy)};
            artist.paint(image.data(),w,h,size,c-corner,p,Style{Ink});
            int header[]={n,rnd(corner.x)-510,rnd(corner.y)-270,w,h};
            if(std::fwrite(header,4,5,out)!=5||std::fwrite(image.data(),4,w*h,out)!=image.size())return 3;
            ++n;
        }
    }
    if(std::fclose(csv)||std::fclose(out))return 4;
    std::printf("Replayed %d frames.\n",n);
    return 0;
}
