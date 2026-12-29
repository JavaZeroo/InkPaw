#pragma once

// Probe the whole excursion, not just a wave that starts at the center.
// Include a quick lateral correction immediately after walking in, plus
// alternating endpoints of an abrupt input (a low-rate mouse).
int testSmallTurns(){
    int paths=0,dragFrames=0;
    float worst=0,corner=0;
    V origin{715,640};
    for(int shape:{0,1,2})for(int amplitude:{5,8,10,12,13,15,16})
    for(int hz:{60,144})for(float hzMove:{.45f,.8f,1.3f,2.f,4.f})
    for(int dir=-4;dir<4;++dir)for(int phase=0;phase<8;++phase)for(int mode=0;mode<3;++mode){
        Motion m;
        float yaw=pi*dir/4;
        m.start(0,origin,yaw);m.response=mode;
        auto point=[&](float t){
            float x=std::sin(tau*(t*hzMove+phase/8.f));
            if(shape==2)x=x<0?-1.f:1.f;
            return V{std::round(amplitude*x),std::round(std::sin(t*tau*3.42f)*1.25f)};
        };
        for(int i=1;i<=hz*5;i++){
            double t=double(i)/hz,u=t-1;
            V at=u<0?origin+forward(yaw)*float(std::min(u+(shape==1?.017:.32),0.)*430.):
                   origin+(point(float(u))-point(0));
            auto p=m.update(t,at,1,false,84);
            if(u<0)continue;
            float angle=std::abs(angleDiff(yaw,p.yaw));
            REQUIRE(m.shaken<0);
            REQUIRE(angle<(shape==1?.64f:.065f));
            if(shape==1)corner=std::max(corner,angle);
            else worst=std::max(worst,angle);
        }
        ++paths;
    }

    // A short back-and-forth while gripping must not swing the cat
    // around the paw. A true reversal afterwards still turns it.
    for(int hz:{30,60,90,120,144,165,240,360,540})for(float dpi:{1.f,1.25f,1.5f,2.f})
    for(float size:{40.f,84.f,208.f})for(int mode=0;mode<3;++mode){
        Motion m;m.start(0,origin,pi/2);m.response=mode;m.button(0,1,true,origin);
        Pose p;
        for(int i=1;i<=hz*3;++i){
            float t=float(i)/hz;
            V q{std::round(13*dpi*std::sin(1.42f*tau*t)),std::round(dpi*std::sin(9*t))};
            p=m.update(double(i)/hz,origin+q,dpi,false,size);
            REQUIRE(std::abs(angleDiff(pi/2,p.yaw))<.01f&&m.shaken<0);
            ++dragFrames;
        }
        for(int i=1;i<=hz;++i)
            p=m.update(3+double(i)/hz,origin-V{185*dpi*i/hz,0},dpi,false,size);
        REQUIRE(std::abs(angleDiff(-pi/2,p.yaw))<.085f&&p.drag>.99f);
    }
    std::printf("PASS: %d small oscillations, %.2f deg after stopping, %.2f deg on the move. %d drag samples, intentional reversal.\n",
                paths,worst*180/pi,corner*180/pi,dragFrames);
    return 0;
}
