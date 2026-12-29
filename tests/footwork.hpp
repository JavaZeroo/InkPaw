#pragma once
// These tests observe the final articulated pose at the actual on-screen
// position, including the camera, arrow offset, spring and monitor constraints.
static V pawOnScreen(const Rig& rig,V center,float scale,int index){
    for(auto& leg:rig.feet)if((leg.front?0:2)+(leg.side>0?0:1)==index)
        return center+rig.screen(leg.pad)*scale;
    return {};
}
static int testTapHeading(){
    Monitor mon;mon.screen={-3500,-2100,3520,2140};
    float worst=0,maxTurn=0,minMotion=1000;
    int trials=0;
    for(int hz:{30,60,90,120,144,165,240,360,540})for(int dir=-8;dir<8;dir++)
    for(int bit:{1,2,3,4})for(float dpi:{1.f,1.5f,2.f}){
        V at{-253,389};
        Motion m;Follow f;m.start(0,at);
        m.angle=dir*pi/8;m.resetAim(at);
        mon.dpi=dpi;
        float size=84*dpi,scale=size/56.f;
        auto before=m.update(.2,at,dpi,false,84);
        V anchor=f.next(.2,at,before,mon,size,Ink);
        Rig idle(before,Ink);
        m.steer.desired=m.angle+.94f;m.steer.angularSpeed=2;
        for(int b:{1,2,4})if(bit&b)m.button(.2,b,true,at);
        // Even a one millisecond press must survive a complete down/up
        // between two refreshes. Include simultaneous left + right.
        for(int b:{1,2,4})if(bit&b)m.button(.201,b,false,at);
        bool impact=false;
        for(int i=1;i<=hz*.7;i++){
            double t=.2+double(i)/hz;
            Pose p=m.update(t,at,dpi,false,84);
            V center=f.next(t,at,p,mon,size,Ink);
            Rig rig(p,Ink);
            CHECK((center-anchor).len()<.001f);
            maxTurn=std::max(maxTurn,std::abs(angleDiff(rig.yaw,idle.yaw)));
            if(i==1){
                int index=bit==2?1:0;
                float motion=(pawOnScreen(rig,center,scale,index)-pawOnScreen(idle,anchor,scale,index)).len()/dpi;
                minMotion=std::min(minMotion,motion);
                CHECK(motion>.1f&&p.lift>0);
            }
            // Only the contact plateau is planted. The withdrawal starts
            // before the last of the impact accents disappears.
            if(p.hit>.60f&&p.reach==1.f){
                V touch{};float n=0;
                for(auto& l:rig.feet)if(l.swat){touch=touch+rig.screen(l.pad);n++;}
                CHECK(n==(bit>2?2.f:1.f));
                V hit=center+touch*(scale/n);
                CHECK((touch/n-p.pawPoint(forward(p.yaw))).len()<.001f);
                worst=std::max(worst,(hit-at).len()/dpi);
                impact=true;
            }
            if(i>.56*hz)CHECK(!p.left&&!p.right&&!p.hit);
        }
        CHECK(impact);
        trials++;
    }
    if(worst>=.001f||maxTurn>=.0001f)printf("tap error %.7f turn %.8f\n",worst,maxTurn);
    CHECK(worst<.001f&&maxTurn<.0001f);
    // A second press must start at the current wrist, including switches
    // of paw. The drag threshold should not snap a raised paw to neutral.
    for(float yaw:{pi*.5f,pi*.75f,pi,-pi*.75f})
    for(int b:{1,2,4})for(double u:{.045,.084,.145,.177,.226,.26}){
        Motion m;V at{200,200};m.start(0,at);
        m.angle=yaw;m.resetAim(at);
        m.button(.01,1,true,at);m.button(.015,1,false,at);
        Pose a=m.update(u,at);m.button(u,b,true,at);
        Pose p=m.update(u,at);
        CHECK((Rig(a,Ink).head-Rig(p,Ink).head).len()<.001f);
        for(int j:{0,1}){
            auto gap=pawOnScreen(Rig(a,Ink),{},1,j)-pawOnScreen(Rig(p,Ink),{},1,j);
            CHECK(gap.len()<.001f);
        }
        Pose drag=m.update(u+.001,at+V{5,0});
        CHECK(m.isDrag&&std::abs(drag.lift-p.lift)<.05f);
        m.button(u+.008,b,false,at+V{5,0});
        Pose end=m.update(u+.29,at+V{5,0});
        CHECK(!end.left&&!end.right&&!end.hit);
    }
    std::printf("PASS: %d taps, max turn %.5f deg, minimum first-frame travel %.3f px, pad error %.5f px. Repeat and drag transitions.\n",
                trials,maxTurn*180/pi,minMotion,worst);
    return 0;
}
static int testWalkVariety(){
    Monitor mon;mon.screen={-3000,-2000,5200,2000};
    int variants=0,repeat=0,held=0;
    float largestStop=0;
    for(int hz:{30,60,120,165,240,540}){
        Motion m;V origin{103,319};
        m.start(0,origin);m.angle=pi/2;m.resetAim(origin);
        Follow a,b,c;a.steps.seed=c.steps.seed=89;b.steps.seed=721;
        V last[4]{};
        for(int i=0;i<=hz*7;i++){
            double t=double(i)/hz;
            V mouse=origin+V{float(std::round(std::min(6.,t)*38)),0};
            Pose p=m.update(t,mouse,1,false,84),q=p,r=p;
            V x=a.next(t,mouse,p,mon,84,Ink),y=b.next(t,mouse,q,mon,84,Ink),z=c.next(t,mouse,r,mon,84,Ink);
            CHECK((x-y).len()<.001f&&(x-z).len()<.001f);
            Rig ra(p,Ink),rb(q,Ink),rc(r,Ink);
            for(int j=0;j<4;j++){
                V pa=pawOnScreen(ra,x,1.5f,j),pb=pawOnScreen(rb,y,1.5f,j),pc=pawOnScreen(rc,z,1.5f,j);
                CHECK((pa-pc).len()<.001f);repeat++;
                if(t>1&&t<6&&(pa-pb).len()>.4f)variants++;
                if(t>6.85)largestStop=std::max(largestStop,(pa-last[j]).len());
                last[j]=pa;
            }
        }
        V point{331,319};
        m.button(7.,1,true,point);
        V torso{};
        for(int i=1;i<=hz;i++){
            double t=7.+double(i)/hz;
            V mouse=point+V{float(i%5-2),float(i%3-1)};
            Pose p=m.update(t,mouse,1,false,84);
            V center=a.next(t,mouse,p,mon,84,Ink);
            if(i==1)torso=center;
            CHECK(!m.isDrag&&(center-torso).len()<.01f&&p.step<.001f);held++;
        }
    }
    CHECK(variants>repeat*.1f&&largestStop<.01f);
    printf("PASS: %d seeded foot samples, %d visibly different across walks, settled motion %.5f px. %d held-button tremor frames.\n",
                repeat,variants,largestStop,held);
    return 0;
}
static int testPlantedWalk(){
    Monitor mon;mon.screen={-7000,-7000,7200,7200};
    int samples=0,paths=0,failures=0;
    double drift=0,distance=0;float worst=0,maxSlide=0;
    for(int hz:{30,60,120,165,240,540})for(int angle:{0,45,90,135,180,-45,-90,-135})
    for(float dpi:{1.f,1.5f})for(float size:{40.f,84.f,208.f})
    for(float rate:{.145f,.31f,.7f,1.8f}){
        mon.dpi=dpi;Motion m;Follow f;V origin{-750,524};
        m.start(0,origin);m.angle=angle*pi/180;m.resetAim(origin);
        V dir=forward(m.angle),center0{};
        float scale=size*dpi/56.f;
        bool down[4]{},lifted[4]{};V point[4]{};
        float slip=0,travel=0;
        for(int i=0;i<=hz*6;i++){
            double t=double(i)/hz;
            V raw=origin+dir*(float(t)*rate*size*dpi);
            V at{std::round(raw.x),std::round(raw.y)};
            Pose p=f.sample(m,t,at,dpi,false,size,autoFollow);
            V center=f.next(t,at,p,mon,size*dpi,Ink);
            Rig rig(p,Ink);
            for(auto& leg:rig.feet){
                int index=(leg.front?0:2)+(leg.side>0?0:1);
                V pos=center+rig.screen(leg.pad)*scale;
                bool flat=std::abs(leg.pad.z-3.42f)<.0005f;
                if(t>2){
                    if(down[index]&&flat){
                        float d=(pos-point[index]).len()/dpi;
                        maxSlide=std::max(maxSlide,d);slip+=d;
                        travel+=(center-center0).len()/dpi;
                        samples++;
                    }
                    if(leg.pad.z>4.4f)lifted[index]=true;
                }
                down[index]=flat;point[index]=pos;
            }
            center0=center;
        }
        for(bool moved:lifted)CHECK(moved);
        CHECK(travel>5*rate*size);
        float error=slip/travel;worst=std::max(worst,error);paths++;
        if(error>.0005f&&failures++<5)
            printf("Slip %.2f%% at %d Hz, %d deg, %.1f DPI, %.0f px, %.3f sizes/s\n",100*error,hz,angle,dpi,size,rate);
        drift+=slip;distance+=travel;
    }
    printf("Ground: %d paths, %d successive contacts, travel-weighted slip %.3f%%, worst %.3f%%. %d outliers.\n",
        paths,samples,100.*drift/distance,100*worst,failures);
    printf("Maximum per-contact displacement on slow walks %.7f DIP.\n",maxSlide);
    CHECK(drift<distance*.00005&&failures==0&&maxSlide<.0025f);
    return 0;
}
