#pragma once
// Include after daily.hpp. Measure the final desktop body and wrists
// independently of the input filter, direction state and contact flags.
static int testHeldRoutes(){
    TractionMeter feet;
    int routes=0,runs=0,quantized=0,still=0,edges=0;
    float backward=0,offset=0,minGrip=1,tremor=0;
    auto wristError=[](const DesktopTrace& d){
        Rig rig(d.pose,XiaoHei);
        V grip{};
        for(const auto& leg:rig.feet)if(leg.front)grip=grip+rig.screen(leg.pad)*.5f;
        return (d.center+(grip+forward(d.pose.yaw)*4.f)*(d.px/56)-d.at).len();
    };
    for(int hz:{30,60,120,165,240,540})for(float dpi:{1.f,1.5f,2.f})
    for(int mode:{1,3})for(int route:{0,1}){
        // A jump behind the pet needs a real turn. A pointer reversing
        // far ahead does not, even while the mouse button is held.
        V a=route?V{200,500}:V{1610,420};
        DesktopTrace d(a*dpi,pi/2,84,dpi,XiaoHei,mode);
        d.app.monitor.screen=d.app.monitor.work={0,0,rnd(1920*dpi),rnd(1080*dpi)};
        feet.start();
        for(int j=0;j<=5*hz;++j){
            double t=double(j)/hz;
            V at=a,prev=d.center;
            if(route){
                at.x+=1550.f*sat(float((t-.45)/.22));
                at.x-=380.f*sat(float((t-.72)/.13));
            }else if(t>.45)at.x=310;
            d.at=vec(point(at*dpi));
            if(j==hz/3)d.press(t,true);
            if(j==4*hz)d.press(t,false);
            d.frame(t,{},false,&feet);
            V dc=d.center-prev;
            if(j&&d.pose.gripping&&d.pose.drag<.05f&&dc.len()*hz>d.px){
                if(dc.dot(forward(d.pose.yaw))<-.35f*dc.len())
                    backward=std::max(backward,dc.len()/dpi);
            }
            if(t>=.94&&t<=1.16){
                float sign=route?1.f:-1.f;
                CHECK(d.pose.gripping&&d.pose.drag<.01f);
                CHECK(dc.x*sign>0&&std::sin(d.pose.yaw)*sign>.97f);
                ++runs;
            }
            if(t>=2.8&&t<3.9)CHECK(d.pose.drag>.99f&&wristError(d)<.02f*dpi);
        }
        CHECK(!d.app.motion.buttons&&!d.app.follow.pursuit.behind&&d.pose.drag<.001f);
        ++routes;
    }
    CHECK(backward==0);
    // At 540 Hz, 320 DIP/s gives repeated integer coordinates at full speed.
    // Do not brake to a stop between neighboring pixels.
    for(int hz:{360,540})for(int mode:{1,3}){
        DesktopTrace d({-100,0},0,40,1,XiaoHei,mode);
        feet.start();d.press(0,true);
        for(int i=0;i<=hz*4;++i){
            double t=double(i)/hz;
            d.at.y=std::round(float(std::min(t,3.5)*320));
            d.frame(t,{},false,&feet);
            if(t>=2&&t<=3.5){
                minGrip=std::min(minGrip,d.pose.drag);
                offset=std::max(offset,wristError(d));++quantized;
            }
        }
        CHECK(!d.app.follow.pursuit.behind&&wristError(d)<.01f);
    }
    CHECK(minGrip>.99f&&offset<.001f);
    // A desktop grip keeps the pointer at the wrists even if part of
    // the body is beyond the upper edge of the visible screen.
    for(int hz:{60,120,240})for(int mode:{1,3}){
        DesktopTrace d({500,20},pi/2,84,1,XiaoHei,mode);
        d.app.monitor.screen=d.app.monitor.work={0,0,1920,1080};
        feet.start();d.press(0,true);
        for(int j=0;j<=hz*3;++j){
            double t=double(j)/hz;
            d.at.x=500+std::round(510.f*sat(float(t/.43)));
            d.frame(t,{},false,&feet);
            if(t>=2){
                CHECK(d.pose.gripping&&d.pose.drag>.99f&&wristError(d)<.001f);
                ++edges;
            }
        }
    }
    // A few pixels of vertical noise near the monitor limit must not
    // steer the pet to one side or drag its supporting feet.
    for(int hz:{60,120,240,540})for(int mode:{1,3})for(float size:{40.f,84.f,208.f})
    for(int dir:{0,2,4,-2}){
        V start{700,size==40?85.f:size==84?155.f:397.f};
        DesktopTrace d(start,dir*pi/4,size,1,XiaoHei,mode);
        d.app.monitor.screen=d.app.monitor.work={0,0,1920,1080};
        feet.start();d.frame(0);
        V c=d.center;
        float heading=d.pose.yaw;
        for(int i=1;i<=hz*2;++i){
            double t=double(i)/hz;
            float u=7*pi*float(t);
            d.at=start+V{std::round(2.7f*std::cos(u)),std::round(2.9f*std::sin(u))};
            d.frame(t,{},false,&feet);
            CHECK(std::abs(angleDiff(d.pose.yaw,heading))<.001f);
            tremor=std::max(tremor,(d.center-c).len());++still;
        }
    }
    printf("Held route: %d paths, %d heading checks, %.6f DIP backward, %d edge samples. "
           "%d quantized frames, minimum grip %.6f, peak error %.6f px. %d tremor frames, %.6f px.\n",
           routes,runs,backward,edges,quantized,minGrip,offset,still,tremor);
    CHECK(tremor<.001f);
    return feet.report("Held routing and grip");
}
