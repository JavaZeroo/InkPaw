#pragma once
// Test the two awkward ends of a pull separately. At low speed the
// integer x and y reports can be half a second apart. At button-up a
// fully stopped cat has to move back without jumping into a sprint.
static int testPixelReports(){
    constexpr int rates[]={30,60,90,120,144,240,540};
    constexpr int reports[]={60,125,500,1000};
    unsigned state=1514;
    auto random=[&](){state=1664525u*state+1013904223u;return (state>>8)*(1.f/16777216.f);};
    int samples=0,steps=0,unsupported=0,repeats=0;
    TractionMeter pins;
    for(int route=0;route<2500;++route){
        int hz=rates[route%7],poll=reports[route/175%4];
        float angle=(random()-.5f)*tau,rate=.045f+random()*.07f;
        Pet kind=route%2?XiaoHei:Pet((route/2)%PetCount);
        Monitor mon;mon.screen=mon.work={-7000,-3000,7000,3000};
        V a{-100,0};
        Motion m;Follow f;m.start(0,a,angle);m.rest=0;m.response=route%3;
        m.allowShake=false;f.steps.seed=route+1;m.button(0,1,true,a);
        bool held[2]{};int last=-1;
        double t=0,first=-1;
        pins.start();
        while(t<15){
            float dt=(.82f+.36f*random())/hz;
            float sample=float(std::floor(t*poll)/poll);
            V at=vec(point(a+forward(angle)*(sample*40*rate)));
            Pose p=f.sample(m,t,at,1,false,40,quickFollow);
            V c=f.next(t,at,p,mon,40,kind);
            if(first<0&&p.gripping&&p.drag>.999f)first=t;
            if(first>=0&&t>first+7)break;
            pins.observe(p,kind,c,40,route,t);
            bool steady=first>=0&&t>=first+1;
            for(int i=0;i<2;++i){
                bool down=p.ground.contact[2+i].support;
                if(steady&&down&&!held[i]){
                    ++steps;
                    if(i==last&&++repeats<=3)
                        printf("Repeat on path %d, t=%.4f, heading %.3f, %.4f sizes/s\n",route,t,angle,rate);
                    last=i;
                }
                held[i]=down;
            }
            if(steady){
                CHECK(p.gripping&&p.drag>.99f);
                ++samples;
                if(!held[0]&&!held[1])++unsupported;
            }
            t+=dt;
        }
        CHECK(first>=0&&last>=0);
    }
    printf("Staggered reports: 2500 paths, %d sustained frames, %d steps, %d unsupported frames, %d repeats.\n",
           samples,steps,unsupported,repeats);
    CHECK(!unsupported&&!repeats&&pins.peak<.001f);
    return pins.report("Irregular frames and oblique pulls");
}

static int testGripRelease(){
    TractionMeter pins;
    int routes=0,waiting=0,released=0,unsupported=0;
    for(int hz:{30,60,120,165,240,540})for(float size:{40.f,84.f,208.f})
    for(int deg=-165;deg<=180;deg+=15)for(float rate:{.08f,.35f,1.f}){
        Monitor mon;mon.screen=mon.work={-7000,-3000,7000,3000};
        V a{-100,0},at=a;float angle=deg*pi/180;
        Motion m;Follow f;m.start(0,a,angle);m.rest=0;m.response=2;m.allowShake=false;
        m.button(0,1,true,a);pins.start();
        int first=-1,stop=-1,release=-1;
        for(int j=0;j<=hz*21;++j){
            double t=double(j)/hz;
            if(first<0||j<stop)at=vec(point(a+forward(angle)*(float(t)*size*rate)));
            if(j==release)m.button(t,1,false,at);
            Pose p=f.sample(m,t,at,1,false,size,quickFollow);
            V c=f.next(t,at,p,mon,size,XiaoHei);
            if(first<0&&p.gripping&&p.drag>.999f){
                first=j;stop=j+3*hz;release=stop+2*hz;
            }
            if(first<0)continue;
            if(j>release+hz)break;
            pins.observe(p,XiaoHei,c,size,routes,t);
            if(j<first+hz)continue;
            auto& foot=p.ground.contact;
            bool down=foot[2].support||foot[3].support;
            if(j>=release){
                down|=foot[0].support||foot[1].support;
                ++released;
            }else if(j>=stop)++waiting;
            if(!down&&++unsupported<=4)
                printf("Unweighted return at %d Hz, %.0f px, %d degrees, rate %.3f, t=%.5f\n",
                    hz,size,deg,rate,t-double(release)/hz);
        }
        CHECK(first>=0&&!m.buttons&&!f.pursuit.behind&&(at-f.pursuit.tip).len()<.10f);
        ++routes;
    }
    printf("Release: %d routes, %d paused frames, %d post-release frames, %d unsupported frames.\n",
           routes,waiting,released,unsupported);
    CHECK(!unsupported&&pins.peak<.001f);
    return pins.report("Set-down and return");
}

