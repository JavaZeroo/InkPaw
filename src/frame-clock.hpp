#pragma once
#include <algorithm>

namespace ink {
struct FrameClock {
    // Advance from the prior deadline to avoid cumulative timing drift.
    // A long stall must not produce a burst of catch-up frames.
    static void advance(double& deadline,double t,int hz){
        double period=1./std::max(hz,1);
        if(deadline<=0||deadline<t-period*1.45)deadline=t+period;
        else {deadline+=period;if(deadline<t+.00004)deadline+=period;}
    }
    double wake;
    explicit FrameClock(double t):wake(t+1){}
    void include(bool active,double due){if(active)wake=std::min(wake,due);}
};
} // namespace ink
