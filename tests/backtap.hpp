#pragma once
// Verify the visible upswing, the physical wrist on landing, its natural
// occlusion, and the ground ripple on the same full desktop path.
static int testRearTaps(){
    int taps=0,edges=0,shapes=0,retaps=0,ripples=0;
    float error=0,turn=0,shift=0,settling=0,maximumSpan=0;
    TractionMeter feet;
    std::vector<Color> pixels(256*288);
    for(Pet kind:{Ink,Tabby,XiaoHei})for(int hz:{30,60,120,165,240,540})
    for(int dir=-2;dir<=2;++dir)for(float logical:{40.f,84.f,208.f})
    for(int stop=0;stop<5;++stop){
        float dpi=1.f+.5f*((stop+dir+2)%3);
        float heading=pi+dir*.35f;
        V at{-600,-200};
        if(stop==3)at.y=-2695;
        if(stop==4)at={-4596,-2699};
        DesktopTrace d(at,heading,logical,dpi,kind,(dir+stop+2)%4);
        double wait=stop==1?1.8:stop==2?5.5:.8;
        // Walk to the target in the first scenario. In the others, get the
        // same click while seated, asleep, against a top edge or in a corner.
        if(!stop)d.app.motion.start(0,at-forward(heading)*d.size,heading);
        for(int i=0;i<rnd(wait*60);++i){
            d.at=stop?at:vec(point(at-forward(heading)*(d.size*(1-sm(0,16,float(i))))));
            d.frame(i/60.);
        }
        d.at=at;
        V base=d.center;float yaw=d.pose.yaw;
        bool lifted=false,landed=false,ring=false,seen=false,painted=false;
        feet.start();
        for(int i=0;i<=hz*.65;++i){
            double t=wait+double(i)/hz;
            if(!i){d.press(t,true);d.press(t+.0001,false);}
            d.frame(t,{},false,&feet);
            const Pose& p=d.pose;
            if(!i)CHECK(p.lift>0&&d.app.motion.clickResponse==Motion::Strike);
            if(d.app.cue.pulse>0)ring=true;
            turn=std::max(turn,std::abs(angleDiff(p.yaw,yaw)));
            // In the walking case the tracking spring is still settling
            // at button-down. Measure that separately from a parked body.
            float travel=(d.center-base).len();
            if(stop)shift=std::max(shift,travel);
            else settling=std::max(settling,travel);
            if(p.paw<.01f)continue;
            Rig r(p,kind);
            for(const auto& l:r.feet)if(l.swat){
                V wrist=r.screen(l.pad);
                CHECK(l.front&&l.side>0&&p.left==1&&p.right==0);
                V shoulder=r.screen(l.root);
                maximumSpan=std::max(maximumSpan,(wrist-shoulder).len());
                if(p.lift>.91f){
                    lifted=true;
                    if(!seen&&hz==120){
                        // Verify a visible silhouette, not an internal joint:
                        // render again with the tapping wrist relaxed and
                        // count newly exposed fur on the correct flank.
                        Style s=d.app.config.style();s.shadow=s.outline=false;
                        Pose other=p;other.left=0;
                        std::vector<Color> idle(pixels.size());
                        d.app.artist.paint(idle.data(),256,288,112,{128,132},other,s,false);
                        d.app.artist.paint(pixels.data(),256,288,112,{128,132},p,s,false);
                        int fur=0;
                        V pt=V{128,132}+wrist*2;
                        for(int y=rnd(pt.y)-11;y<=rnd(pt.y)+11;y++)
                            for(int x=rnd(pt.x)-11;x<=rnd(pt.x)+11;x++){
                                int j=y*256+x;
                                if((pixels[j]>>24)>190&&(idle[j]>>24)<90)++fur;
                            }
                        if(!dir)CHECK(wrist.x<-19);
                        CHECK(wrist.x<0&&fur>=65);
                        seen=true;++shapes;
                    }
                }
                if(p.reach==1&&p.hit>.60f){
                    CHECK(wrist.y<19.f&&wrist.y>9.f);
                    CHECK((wrist-shoulder).len()<25.f);
                    CHECK(!p.edgeTap);
                    error=std::max(error,(d.center+wrist*(d.px/56)-at).len());
                    if(hz==120&&!dir){
                        Style s=d.app.config.style();s.shadow=s.outline=false;
                        d.app.artist.paint(pixels.data(),256,288,112,{128,132},p,s,false);
                        V pt=V{128,132}+wrist*2;
                        CHECK((pixels[rnd(pt.y)*256+rnd(pt.x)]>>24)>190);
                    }
                    landed=true;
                }
                if(hz==120&&!painted&&p.wave>.5f&&p.wave<.65f){
                    Style s=d.app.config.style();s.shadow=s.outline=false;
                    std::vector<Color> quiet(pixels.size());
                    Pose other=p;other.wave=0;
                    d.app.artist.paint(quiet.data(),256,288,112,{128,132},other,s);
                    d.app.artist.paint(pixels.data(),256,288,112,{128,132},p,s);
                    int visible=0;
                    V pt=V{128,132}+(at-d.center)*(112/d.px);
                    for(int y=rnd(pt.y)-17;y<=rnd(pt.y)+17;y++)
                        for(int x=rnd(pt.x)-55;x<=rnd(pt.x)+55;x++){
                            int j=y*256+x;
                            if(pixels[j]!=quiet[j]&&(pixels[j]>>24)>8)++visible;
                        }
                    CHECK(visible>16);
                    ++ripples;painted=true;
                }
            }
        }
        CHECK(lifted&&landed&&!ring);
        CHECK(!d.pose.left&&!d.pose.right&&!d.pose.hit&&!d.pose.wave);
        if(stop>=3)++edges;
        ++taps;
        // Repeated pulses use the same shoulder. A subsequent drag must
        // take control without resurrecting the last strike on release.
        if(stop!=0)continue;
        float first=0;
        for(int i=0;i<hz;++i){
            double t=wait+.75+double(i)/hz;
            if(!i||i==rnd(.20f*hz)||i==rnd(.40f*hz)){
                d.press(t,true);
                if(i<.30f*hz)d.press(t+.0001,false);
            }
            if(i>hz*.45f)d.at=at+V{float(i)*.84f*d.size/hz,0};
            if(i==rnd(.70f*hz))d.press(t,false);
            d.frame(t,{},false,&feet);
            if(!i)first=d.pose.left-d.pose.right;
            if(i==rnd(.25f*hz))CHECK((d.pose.left-d.pose.right)*first>.95f);
            if(i==rnd(.57f*hz))CHECK(d.app.motion.isDrag&&!d.pose.hit);
        }
        CHECK(!d.app.motion.buttons&&!d.pose.paw);
        ++retaps;
    }
    printf("Rear tap: %d taps (%d edge), %d visible paw checks, %d repeats into drag. Max pad error %.6f px, turn %.6f deg, parked %.6f px, settling %.6f px.\n",
           taps,edges,shapes,retaps,error,turn*180/pi,shift,settling);
    printf("Rear view: %d hotspot ripples, longest projected reach %.2f units.\n",ripples,maximumSpan);
    CHECK(ripples==225&&maximumSpan<35.f);
    CHECK(error<.001f&&turn<.0001f&&shift<.001f&&settling<.05f&&shapes==taps/6);
    return feet.report("Rear taps");
}

// The OS can coalesce a small final move with the button event. At high
// refresh rates the first flat-looking frame can precede full extension.
static int testTapLastReport(){
    int taps=0;
    float worst=0;
    TractionMeter feet;
    for(int hz:{30,60,120,165,240,540})for(int n=0;n<48;++n)
    for(int dir=0;dir<8;++dir)for(float size:{40.f,84.f,208.f}){
        float yaw=pi*n/24;
        Pet pet=petOrder[(n+dir)%3];
        float dpi=1+((n+dir)%3)*.5f;
        V start{-162,218};
        DesktopTrace d(start,yaw,size,dpi,pet);
        d.frame(0);d.frame(.2);d.frame(.4);
        d.at=vec(point(start+forward(dir*pi/4)*(.109f*size*dpi)));
        d.press(.6,true);d.press(.60001,false);
        feet.start();bool landed=false;
        for(int j=0;j<=hz*.50f;++j){
            d.frame(.6+double(j)/hz,{},false,&feet);
            const Pose& p=d.pose;
            CHECK(d.app.motion.clickResponse==Motion::Strike);
            if(p.hit>.6f&&p.reach==1){
                V pad=pawOnScreen(Rig(p,pet),d.center,d.px/56,0);
                worst=std::max(worst,(pad-d.at).len());
                CHECK(std::abs(angleDiff(p.yaw,yaw))<.0001f);
                landed=true;
            }
        }
        CHECK(landed);++taps;
    }
    printf("Click on last motion report: %d taps, max pad error %.7f px.\n",taps,worst);
    CHECK(worst<.001f);
    return feet.report("Coalesced clicks");
}
