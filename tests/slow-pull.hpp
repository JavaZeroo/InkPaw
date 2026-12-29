#pragma once
// Measure *every* sustained drag frame. Perfect locking by itself would
// not catch feet that both become airborne on each 1-pixel report.
static int testSlowPull(){
    int paths=0,samples=0,unsupported=0,repeats=0;
    float maxSlip=0,maxAirMs=0;
    for(int hz:{30,60,120,240,540})for(float size:{40.f,84.f,208.f})
    for(int deg:{90,45,0,180,135})for(float rate:{.05f,.08f,.12f,.18f,.28f,.40f,.70f,1.f}){
        Monitor mon;mon.screen=mon.work={-7000,-3000,7000,3000};
        V a{-100,0};float angle=deg*pi/180;
        Motion m;Follow f;m.start(0,a,angle);m.rest=0;m.response=2;m.allowShake=false;
        m.button(0,1,true,a);
        int start=-1,airFrames=0,first=-1,last=-1,landings[2]{};
        V pin[2]{};bool held[2]{};
        for(int j=0;j<=hz*16;j++){
            double t=double(j)/hz;
            V at=vec(point(a+forward(angle)*(float(t)*size*rate)));
            Pose p=f.sample(m,t,at,1,false,size,quickFollow);
            V c=f.next(t,at,p,mon,size,XiaoHei);
            // The drag threshold can take several seconds to cross at
            // 2 px/s. Exclude any walking before the pickup actually begins.
            if(start<0&&p.gripping)start=j;
            if(start>=0&&j<=start+hz){
                bool supported=p.ground.contact[2].support||p.ground.contact[3].support;
                airFrames=supported?0:airFrames+1;
                maxAirMs=std::max(maxAirMs,1000.f*airFrames/hz);
            }
            if(first<0&&p.gripping&&p.drag>.999f)first=j;
            bool settled=first>=0&&j>=first+hz;
            if(first>=0&&j>first+9*hz)break;
            Rig r(p,XiaoHei);
            int support=0;
            for(auto& l:r.feet)if(!l.front){
                int i=int(l.side<0);
                V q=c+r.screen(l.pad)*(size/56.f);
                bool down=p.ground.contact[i+2].support;
                if(down&&!held[i]){
                    pin[i]=q;
                    if(settled){
                        if(i==last)++repeats;
                        last=i;++landings[i];
                    }
                }
                if(down&&settled){
                    maxSlip=std::max(maxSlip,(q-pin[i]).len());
                    ++support;
                }
                held[i]=down;
            }
            if(settled){
                CHECK(p.gripping&&p.drag>.99f);
                if(!support)++unsupported;
                ++samples;
            }
        }
        CHECK(first>=0&&landings[0]>=2&&landings[1]>=2);
        ++paths;
    }
    std::printf("Slow pull: %d paths, %d samples, %d unsupported frames, %d non-alternating steps, max displacement %.7f physical px, longest pickup flight %.2f ms.\n",
                paths,samples,unsupported,repeats,maxSlip,maxAirMs);
    CHECK(!unsupported&&!repeats&&maxSlip<.001f&&maxAirMs<135.f);
    return 0;
}



