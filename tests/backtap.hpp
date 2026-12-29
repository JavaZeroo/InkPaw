#pragma once
// Use the final desktop path including the cursor exclusion zone. A correct
// mathematical endpoint alone cannot tell if the arm is hidden by the hips.
static int testRearTaps(){
    int taps=0,edges=0,shapes=0,retaps=0;
    float error=0,turn=0,shift=0,settling=0;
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
        bool lifted=false,landed=false,ring=false,seen=false;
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
                V tip=d.center+wrist*(d.px/56);
                if(p.lift>.91f){
                    lifted=true;
                    if(!seen&&hz==120){
                        // Count the visible warm toe pads in the final fur
                        // pass, without the mouse marker or the effect rays.
                        Style s=d.app.config.style();s.shadow=s.outline=false;
                        d.app.artist.paint(pixels.data(),256,288,112,{128,132},p,s,false);
                        V pt=V{128,132}+wrist*2;
                        int pads=0;
                        for(int y=rnd(pt.y)-10;y<=rnd(pt.y)+10;y++)
                            for(int x=rnd(pt.x)-10;x<=rnd(pt.x)+10;x++){
                                Color color=pixels[y*256+x];
                                int red=(color>>16)&255,green=(color>>8)&255,blue=color&255;
                                if((color>>24)>220&&red>172&&green>75&&blue>50&&red-green>44)++pads;
                            }
                        CHECK(pads>=10);
                        seen=true;++shapes;
                    }
                }
                if(p.reach==1&&p.hit>.60f){
                    if(stop>=3){
                        CHECK(p.edgeTap&&(tip-d.at).len()<(d.center-d.at).len());
                    }else{
                        error=std::max(error,(tip-d.at).len());
                        CHECK(!p.edgeTap);
                        float side=(d.at.x-d.center.x)>0?1.f:-1.f;
                        if(dir)CHECK(l.side*side<0);
                        // The elbow must remain outside the hind-leg pair.
                        V arm=r.screen(l.knee);
                        CHECK(arm.x*(-l.side)>12.f);
                    }
                    landed=true;
                }
            }
        }
        CHECK(lifted&&landed&&ring==(stop>=3));
        CHECK(!d.pose.left&&!d.pose.right&&!d.pose.hit&&d.app.cue.clearance>.99f);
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
    printf("Rear tap: %d taps (%d edge), %d visible paw checks, %d repeats into drag. Max miss %.6f px, turn %.6f deg, parked %.6f px, settling %.6f px.\n",
           taps,edges,shapes,retaps,error,turn*180/pi,shift,settling);
    CHECK(error<.001f&&turn<.0001f&&shift<.001f&&settling<.05f&&shapes==taps/6);
    return feet.report("Rear taps");
}
