// Fixed synthetic cursor path for the 1.7 / 1.8 comparison.
// No live desktop capture, input, settings or keyboard access.
#include "application.hpp"
#include <cstdio>
using namespace ink;
int wmain(int argc,wchar_t** argv){
    if(argc!=3)return 1;
    auto csv=_wfopen(argv[1],L"wt");
    auto frames=_wfopen(argv[2],L"wb");
    if(!csv||!frames)return 2;
    Monitor mon;mon.screen=mon.work={0,0,3200,2000};
    constexpr int hz=120,dim=270;
    constexpr float size=84,scale=1.5f;
    V start{950,817};
    auto approach=[&](double u){return start+V{float(std::min(u+.31,0.)*350.),0};};
    auto move=[&](float u){
        return start+V{std::round(13.f*std::sin(u*tau*1.3f)),std::round(1.2f*std::sin(u*tau*3.42f))};
    };
    Motion m;Follow follow;Artist artist;
    m.start(0,approach(-1),pi/2);
    std::vector<Color> image(dim*dim);
    float lo=1e6f,hi=-1e6f,yaw0=0,peak=0;
    int turns=0,side=1;
    std::fputs("i,time,x,y,centerX,centerY,headingDeg,turns,spanPx,maxTurnDeg\n",csv);
    for(int i=-hz;i<6*hz;i++){
        double u=i/double(hz),t=1.+u;
        V q=u<0?approach(u):move(float(std::min(u,4.)));
        if(u>4.22)q.x-=std::round(sm(4.22f,5.53f,float(u))*142.f);
#ifdef INKPAW_LEGACY_REPLAY
        auto p=m.update(t,q,1,false,size);
#else
        auto p=follow.sample(m,t,q,1,false,size,Settings{}.maxSpeed);
#endif
        V c=follow.next(t,q,p,mon,size,Ink);
        if(i<0)continue;
        Rig rig(p,Ink);
        if(!i)yaw0=rig.yaw;
        float dx=std::sin(rig.yaw);
        if(i<4*hz){
            int next=dx>.71f?1:dx<-.71f?-1:side;
            if(next!=side)turns++;
            side=next;
            lo=std::min(lo,c.x);hi=std::max(hi,c.x);
            peak=std::max(peak,std::abs(angleDiff(yaw0,rig.yaw))*180/pi);
        }
        fprintf(csv,"%d,%.6f,%.2f,%.2f,%.5f,%.5f,%.4f,%d,%.4f,%.4f\n",i,u,q.x-start.x,q.y-start.y,
             c.x-start.x,c.y-start.y,rig.yaw*180/pi,turns,hi-lo,peak);
        if(i%2==0){
            artist.paint(image.data(),dim,dim,size*scale,{dim*.5f,dim*.56f},p);
            if(std::fwrite(image.data(),4,image.size(),frames)!=image.size())return 3;
        }
    }
    printf("Replayed %d frames. First four seconds: %d changes of side, %.2f px wide, %.3f deg peak turn.\n",
           6*hz,turns,hi-lo,peak);
    return std::fclose(csv)||std::fclose(frames)?4:0;
}
