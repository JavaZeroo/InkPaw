// Replay identical pointer samples through two desktop builds or presets.
// Only synthetic coordinates and local, offscreen drawing are used.
#include "application.hpp"
#include <cstdio>
using namespace ink;
int wmain(int argc,wchar_t** argv){
    if(argc<3||argc>4)return 1;
    auto out=_wfopen(argv[1],L"wt");
    auto tape=wcscmp(argv[2],L"-")?_wfopen(argv[2],L"wb"):nullptr;
    if(!out||(!tape&&wcscmp(argv[2],L"-")))return 2;
    constexpr int fps=120,w=336,h=368;
    constexpr float size=84,drawScale=2;
    std::vector<Color> pixels(w*h);Artist artist;
    Settings config;config.size=int(size);
    if(argc==4)config.maxSpeed=_wtoi(argv[3]);
    Monitor mon;mon.screen=mon.work={-9000,-8500,9100,9500};
    fprintf(out,"scene,frame,time,mouseX,mouseY,x,y,yaw,phase,run,step,flight,lag,vx,vy,weight,turn,bodyX,bodyY");
    for(int j=0;j<4;++j)fprintf(out,",foot%dX,foot%dY,foot%dZ",j,j,j);
    fputc('\n',out);
    int n=0;
    // Preserve the nine-scene format for the original 1.9 film tool.
    int scenes=argc==4?11:9;
    for(int scene=0;scene<scenes;scene++){
        const int counts[]={300,426,510,170,170,170,170,264,390,420,420};
        V base{210,540};
        float angle=scene==3?0:scene==4?pi:scene==5?pi/4:scene==6?-pi*.75f:pi*.5f;
        V dir=forward(angle);
        Motion m;Follow f;
        m.start(0,base,angle);
        V prev{};float prevYaw=0;
        for(int j=-36;j<counts[scene];++j){
            double t=double(j+36)/fps;
            float u=float(j)/fps-.25f;
            float x=0;
            if(scene==0)x=std::clamp(u*1200,0.f,720.f);
            if(scene==1)x=std::clamp(u*960,0.f,700.f)-std::clamp((u-.895f)*1210,0.f,672.f);
            if(scene==2){
                // Gentle start, sustained gallop and slow finish.
                float a=sat((u-.52f)/.77f),b=sat((u-2.14f)/.85f);
                x=74*std::max(0.f,std::min(3.31f,u))+338*(.385f*a*a+std::max(0.f,u-1.29f)-
                   (.425f*b*b+std::max(0.f,u-2.99f)));
            }
            if(scene>=3&&scene<=6)x=std::max(0.f,u)*1100.f;
            if(scene==7)x=u<=0?0:788;
            V at=vec(point(base+dir*x));
            if(scene==8){
                float w=tau*sat(u/2.125f);
                at=vec(point(base+V{215*std::sin(w),123*(1-std::cos(w))}));
            }
            if(scene==9){
                // A reach, a fast pull, a pause to catch the object, a
                // moderate return under load, then release.
                float a=std::clamp(u*2060,0.f,713.f)-std::clamp((u-1.55f)*380,0.f,366.f);
                at=vec(point(base+V{a,0}));
                if(j==0)m.button(t,1,true,at);
                if(j==350)m.button(t,1,false,at);
            }
            if(scene==10){
                float a=std::clamp(u*1700,0.f,739.f);
                at=vec(point(base+V{a,72*std::sin(a*.0085f)}));
                if(j==74){m.button(t,1,true,at);m.button(t+.0001,1,false,at);}
            }
            auto p=f.sample(m,t,at,1,false,size,config.maxSpeed);
            V c=f.next(t,at,p,mon,size,Ink);
            if(j<0){prev=c;prevYaw=p.yaw;continue;}
            Rig rig(p,Ink);
            V body=c+rig.body*(size/56);
            fprintf(out,"%d,%d,%.7f,%.3f,%.3f,%.5f,%.5f,%.6f,%.7f,%.6f,%.6f,%.6f,%.5f,%.5f,%.5f,%.6f,%.4f,%.5f,%.5f",
               scene,j,float(j)/fps,at.x,at.y,c.x,c.y,p.yaw,p.phase,p.run,p.step,rig.air,(at-c).len(),
               (c.x-prev.x)*fps,(c.y-prev.y)*fps,p.ground.weight,angleDiff(prevYaw,p.yaw)*fps,body.x,body.y);
            for(int i=0;i<4;i++)for(auto& l:rig.feet)if(i==(l.front?0:2)+(l.side<0?1:0)){
                V pt=c+rig.screen(l.pad)*(size/56);
                fprintf(out,",%.5f,%.5f,%.5f",pt.x,pt.y,l.pad.z);
            }
            fputc('\n',out);
            prev=c;prevYaw=p.yaw;
            if(tape){
                artist.paint(pixels.data(),w,h,size*drawScale,{168,204},p,config.style());
                if(fwrite(pixels.data(),4,w*h,tape)!=w*h)return 3;
            }
            ++n;
        }
    }
    if(tape&&fclose(tape))return 4;
    printf("Wrote %d motion samples at 120 Hz.\n",n);return fclose(out)?5:0;
}
