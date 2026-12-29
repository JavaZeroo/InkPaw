// Headless replay of a native render path. Measure both axes after applying
// camera projection, follow lag and DPI; the unprojected gait phase alone
// cannot tell whether a foot has actually slipped on screen.
#include "application.hpp"
#include <cstdio>
using namespace ink;
int wmain(int argc,wchar_t** argv){
    FILE* out=argc>1?_wfopen(argv[1],L"wt"):nullptr;
    if(out)std::fprintf(out,"speed,deg,frame,center_x,center_y,phase,step,paw,x,y,z\n");
    const int hz=120;
    for(int speed:{6,12,24,45,90,150,210})for(int deg:{0,45,90}){
        Motion engine;Follow chase;Monitor mon;mon.screen={-8000,-8000,8000,8000};
        V from{280,320},dir=forward(pi/180*deg);
        engine.start(0,from);engine.angle=pi/180*deg;engine.resetAim(from);
        engine.allowShake=false;
        V prev[4]{},old{};
        float drift=0,travel=0,cycles=0,lastPhase=0,maxLift=0;int seen=0;
        bool contact[4]{};
        for(int i=0;i<=hz*10;i++){
            double t=double(i)/hz;
            V at=from+dir*(float(t)*speed);
            at={std::round(at.x),std::round(at.y)};
            Pose p=engine.update(t,at,1,false,84);
            V center=chase.next(t,at,p,mon,84,Ink);
            Rig rig(p,Ink);
            if(i>hz*3)cycles+=std::remainder(p.phase-lastPhase,1.f);
            lastPhase=p.phase;
            for(auto& paw:rig.feet){
                int j=(paw.front?0:2)+(paw.side>0?0:1);
                V pos=center+rig.screen(paw.pad)*1.5f;
                bool floor=std::abs(paw.pad.z-3.42f)<.0005f;
                if(i>hz*3){
                    if(contact[j]&&floor){
                        drift+=(pos-prev[j]).len();travel+=(center-old).len();seen++;
                    }
                    maxLift=std::max(maxLift,paw.pad.z-3.42f);
                }
                if(out)std::fprintf(out,"%d,%d,%d,%.5f,%.5f,%.6f,%.5f,%d,%.5f,%.5f,%.5f\n",
                    speed,deg,i,center.x,center.y,p.phase,p.step,j,pos.x,pos.y,paw.pad.z);
                prev[j]=pos;contact[j]=floor;
            }
            old=center;
        }
        std::printf("%3d px/s %2d deg: planted %d slip=%6.2f%% lift=%4.2f cycles/s=%.2f\n",
            speed,deg,seen,100*drift/std::max(.01f,travel),maxLift,cycles/7.f);
    }
    if(out)std::fclose(out);
    return 0;
}
