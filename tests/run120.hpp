#pragma once
#include "../src/run-coverage.hpp"

// Same bounded path as the Windows submission benchmark. Keep it as a
// regression case even where display width prevents a sustained gallop.
static int testUnevenFrames120(){
    TractionMeter meter;
    int routes=0,runs=0,shortRoutes=0;
    for(int width:{1366,1920,2560,3840,5120})for(int hz:{60,120,144,240})
    for(int px:{84,168,416})for(int pet=0;pet<PetCount;++pet){
        int dpi=px==84?1:2;
        float radius=std::min(1.54f*px,.156f*width);
        V origin{std::min(1.55f*px+radius+35,.5f*width),std::max(px*1.2f,width*9/16-px*1.37f-30)};
        DesktopTrace d(origin,pi/2,float(px/dpi),float(dpi),Pet(pet),2);
        d.app.monitor.screen=d.app.monitor.work={0,0,width,width*9/16};
        d.app.monitor.hz=d.app.config.rate=hz;d.app.config.response=1;
        RunCoverage coverage;
        meter.start();
        for(int j=0;j<16*hz;){
            const double t=double(j)/hz;
            float angle=tau*(.213f*std::min(float(t),8.f)+1.42f*std::max(0.f,float(t)-8.f));
            d.at=vec(point(origin+V{std::sin(angle)*radius,std::cos(angle)*radius*.27f}));
            d.app.config.maxSpeed=t<8?autoFollow:quickFollow;
            d.frame(t,{},false,&meter);
            coverage.observe(d.pose);
            j+=j&&j%71==0?4:j&&j%7==0?2:1;
        }
        runs+=coverage.frames;++routes;
        if(!coverage.covered())++shortRoutes;
    }
    CHECK(shortRoutes&&runs&&routes==480);
    std::printf("Uneven cadence: %d routes, %d running frames, %d short or incomplete runs on a bounded path.\n",
                routes,runs,shortRoutes);
    return meter.report("Uneven cadence");
}

// Force long, continuous strides in body lengths rather than screen widths.
// Virtual coordinates deliberately allow a small desktop to test a large pet.
static int testRunCycles120(){
    RunCoverage fragments;
    Pose pose;pose.run=1;
    for(int sprint=0;sprint<10;++sprint){
        for(int i=0;i<10;++i){
            pose.phase=i*.1f;
            for(auto& c:pose.ground.contact)c.support=(i%3==0);
            fragments.observe(pose);
        }
        fragments.interrupt();
    }
    CHECK(!fragments.covered());
    for(int j=0;j<52;++j){
        pose.phase=fract(.1f*j);
        pose.ground.contact[3].support=false;
        fragments.observe(pose);
    }
    CHECK(!fragments.covered()); // phase alone cannot cover a missing rear foot
    TractionMeter meter;
    int shortest=1000,routes=0;
    for(int pet=0;pet<PetCount;++pet)for(int hz:{30,60,120,144,240,540})
    for(int angle:{90,0,-45,135})for(int scale=0;scale<5;++scale){
        float logical=scale==0?40.f:scale<=2?84.f:208.f;
        float dpi=scale<2?1.f:scale==4?3.f:2.f;
        float px=std::min(logical*dpi,432.f),heading=angle*pi/180;
        V axis=forward(heading);
        V first=vec(point(axis*(-6.45f*px)));
        DesktopTrace d(first,heading,logical,dpi,Pet(pet),2);
        d.size=px;d.app.monitor.hz=d.app.config.rate=hz;
        RunCoverage out,back;
        meter.start();
        for(int j=0;j<=4*hz;j++){
            double t=double(j)/hz;
            // A real stop and an immediate tap between two sustained runs.
            d.at=vec(point(first+axis*(chaseDistance(float(t))*px)));
            if(j==int(hz*1.85))d.press(t,true);
            if(j==int(hz*1.85)+1)d.press(t,false);
            d.frame(t,{},false,&meter);
            if(t<1.5)out.observe(d.pose);
            if(t>=2.1&&t<3.6)back.observe(d.pose);
        }
        if(!out.covered()||!back.covered()){
            std::printf("Incomplete run: pet %d, %d Hz, %d deg, %.0f px, %d + %d cycles.\n",
                        pet,hz,angle,px,out.best,back.best);
            return 1;
        }
        shortest=std::min({shortest,out.best,back.best});++routes;
    }
    std::printf("Sustained chase: %d out-and-back routes, minimum %d full cycles with all four landings per direction.\n",
                routes,shortest);
    return meter.report("Sustained chase");
}
