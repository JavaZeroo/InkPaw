// Compile once against each version's src folder. Input is the same timestamped
// stream as the browser. The full desktop, settings and user input are never read.
// Outputs a CSV and premultiplied BGRA patches in viewport coordinates.
#include "application.hpp"
#include <cstdio>
#include <vector>
using namespace ink;
int wmain(int argc,wchar_t** argv) {
    if(argc!=4&&argc!=5)return 1;
    // Optional duration is local to this offline replay. Never change
    // the running pet's settings when shortening a rest comparison.
    int rest=argc==5?_wtoi(argv[4]):12;
    if(rest<0||rest>3600)return 1;
    FILE *in=_wfopen(argv[1],L"rt"), *csv=_wfopen(argv[2],L"wt");
    FILE *out=wcscmp(argv[3],L"-")?_wfopen(argv[3],L"wb"):nullptr;
    if(!in||!csv||(!out&&wcscmp(argv[3],L"-")))return 2;
    constexpr float dpi=1.5f,logical=84,px=logical*dpi;
    Monitor monitor;monitor.screen=monitor.work={0,0,2040,1260};
    Motion motion;Follow follow;Artist painter;Settings config;
    config.size=int(logical);monitor.dpi=dpi;
#ifdef INKPAW_REPLAY_SPEED
    config.maxSpeed=INKPAW_REPLAY_SPEED;
#endif
    int half=int(std::ceil(px))+5,top=int(std::ceil(70*px/56))+4;
    int w=2*half,h=top+int(std::ceil(50*px/56))+4;
    std::vector<Color> image(w*h);
    char line[512];
    if(!fgets(line,sizeof line,in))return 3;
    fprintf(csv,"id,ms,scene,x,y,centerX,centerY,yaw,step,run,sit,trail,bank,headX,headY,grip,roll,phase,hit,"
                "bodyYaw,frontLX,frontLY,frontLZ,frontRX,frontRY,frontRZ,hindLX,hindLY,hindLZ,hindRX,hindRY,hindRZ,faceYaw,down,sleep,neck\n");
    int k=0,b0=0,previous=0;
    while(fgets(line,sizeof line,in)){
        int n,ms,s,x,y,b,delta,ox,oy;
        if(sscanf(line,"%d,%d,%d,%d,%d,%d,%d,%d,%d",&n,&ms,&s,&x,&y,&b,&delta,&ox,&oy)!=9)return 4;
        V at{x*dpi,y*dpi};double t=100.+ms*.001;
        // Browser input is sent at the start of the frame interval.
        // Both renderers then sample the result at its end.
        double inputTime=100.+previous*.001;
        previous=ms;
        if(n==0){motion.start(inputTime,at);motion.rest=float(rest);}
        for(int bit:{1,2,4})if((b^b0)&bit)motion.button(inputTime,bit,(b&bit)!=0,at);
        if(delta)motion.scroll(inputTime,float(delta));
        b0=b;
#ifdef INKPAW_LEGACY_REPLAY
        Pose p=motion.update(t,at,dpi,false,logical);
#else
        Pose p=follow.sample(motion,t,at,dpi,false,logical,config.maxSpeed);
#endif
        V center=follow.next(t,at,p,monitor,px,Ink);
        if(s<0)continue;
        Rig rig(p,Ink);
        V head=center/dpi+rig.head*(logical/56.f);
        fprintf(csv,"%d,%d,%d,%d,%d,%.4f,%.4f,%.6f,%.5f,%.5f,%.4f,%.3f,%.4f,%.4f,%.4f,%.5f,%.4f,%.4f,%.4f,%.7f",
                n,ms,s,x,y,center.x/dpi,center.y/dpi,p.yaw,p.step,p.run,p.sit,p.trail.len()*logical/56,
                p.bank,head.x,head.y,p.drag,p.ball,p.phase,p.hit,rig.yaw);
        // Anatomical order is independent of back-to-front drawing order.
        for(int i=0;i<4;i++)for(const auto& leg:rig.feet)
            if((leg.front?0:2)+(leg.side>0?0:1)==i){
                V foot=center/dpi+rig.screen(leg.pad)*(logical/56.f);
                fprintf(csv,",%.5f,%.5f,%.5f",foot.x,foot.y,leg.pad.z);
            }
        fprintf(csv,",%.7f,%.6f,%.6f,%.7f\n",rig.face,p.down,p.sleep,angleDiff(rig.yaw,rig.face));
        if(out){
            V origin={float(rnd(center.x)-half),float(rnd(center.y)-top)};
            painter.paint(image.data(),w,h,px,center-origin,p,config.style());
            int header[5]={n,rnd(origin.x-ox*dpi),rnd(origin.y-oy*dpi),w,h};
            if(fwrite(header,4,5,out)!=5||fwrite(image.data(),4,w*h,out)!=size_t(w*h))return 5;
        }
        ++k;
    }
    if(out&&fclose(out))return 6;
    fclose(in);fclose(csv);
    printf("Replayed %d visible frames.\n",k);return 0;
}
