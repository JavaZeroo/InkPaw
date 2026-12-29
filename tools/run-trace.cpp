// Measure visible stance in monitor coordinates using the complete follower.
#include "application.hpp"
#include <cstdio>
using namespace ink;
int wmain(int argc,wchar_t** argv){
    int preference=argc==3?_wtoi(argv[2]):Settings{}.maxSpeed;
    FILE *out=argc>=2?_wfopen(argv[1],L"wt"):nullptr;
    if(out)fprintf(out,"speed,deg,elapsed,centerSpeed,cyclesHz,distance,cycleDistance,totalStancePx,slipPx,slipPercent,plantPairs,flightPct,run,peakLift,reach\n");
    constexpr int hz=120;
    for(int angle:{90,45,0,135})for(int speed:{90,160,190,225,260,300,360,420,480,550,700,1200,2400,5700}){
        V base{-600,215},dir=forward(angle*pi/180);
        Monitor mon;mon.screen=mon.work={-45000,-45000,45000,45000};
        Motion m; Follow f; m.start(0,base,angle*pi/180); m.allowShake=false;
        V last{},toe[4]{};
        bool contact[4]{};
        float phase=0,cycles=0,slip=0,total=0,travel=0,lift=0,reach=0,run=0;
        int counts=0,air=0;
        for(int j=0;j<=hz*6;++j){
            double t=double(j)/hz;
            V pt=base+dir*float(speed*t);pt=vec(point(pt));
            Pose p=f.sample(m,t,pt,1,false,84,preference);
            V c=f.next(t,pt,p,mon,84,Ink);
            Rig rig(p,Ink);
            float d=(c-last).len();bool record=j>2*hz;
            if(record){cycles+=std::remainder(p.phase-phase,1.f);travel+=d;run+=p.run;}
            phase=p.phase;
            bool any=false;
            for(auto& l:rig.feet){
                int i=(l.front?0:2)+(l.side>0?0:1);
                V pos=c+rig.screen(l.pad)*1.5f;
                bool planted=std::abs(l.pad.z-3.42f)<.0005f&&rig.air<.0005f;
                if(record&&contact[i]&&planted){slip+=(pos-toe[i]).len();total+=d;counts++;}
                contact[i]=planted;toe[i]=pos;any|=planted;
                if(record){lift=std::max(lift,l.pad.z-3.42f);reach=std::max(reach,std::abs(l.pad.f-l.root.f));}
            }
            if(record&&!any)air++;
            last=c;
        }
        if(out)fprintf(out,"%d,%d,4,%.3f,%.5f,%.3f,%.3f,%.4f,%.4f,%.4f,%d,%.2f,%.4f,%.2f,%.2f\n",
             speed,angle,travel/4,cycles/4,travel,travel/std::max(.01f,cycles),total,slip,100*slip/std::max(.01f,total),counts,100.f*air/(hz*4),run/(hz*4),lift,reach);
        if(angle<=90&&(angle==90||speed==300||speed==1200))
        printf("%d deg %d input => %5.1f px/s, %.2f Hz %6.1f px/stride, slip %5.2f%% (%d) air%4.0f%% run%.2f lift%.1f reach%.1f\n",angle,speed,travel/4,cycles/4,travel/std::max(.01f,cycles),100*slip/std::max(.01f,total),counts,100.f*air/(hz*4),run/(hz*4),lift,reach);
    }
    if(out)fclose(out);
    return 0;
}
