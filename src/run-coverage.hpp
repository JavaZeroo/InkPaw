#pragma once
#include "motion.hpp"

namespace ink {
// Constant-velocity out-and-back target in pet lengths. Motion and braking
// remain under the real follower's control.
inline float chaseDistance(float seconds){
    return 8.6f*(std::min(seconds,1.5f)-std::clamp(seconds-2.1f,0.f,1.5f));
}

// One continuous run must include full turns of the real gait clock AND
// repeated landings of every paw. Disjoint short sprints never add up.
struct RunCoverage {
    int frames=0,best=0;
    int landed[4]{};
    bool down[4]{},active=false;
    float last=0,turns=0;
    void interrupt(){
        active=false;turns=0;
        for(int& n:landed)n=0;
    }
    void observe(const Pose& p){
        if(p.run<=.5f){interrupt();return;}
        ++frames;
        float delta=std::remainder(p.phase-last,1.f);
        if(active&&(delta<-.0001f||delta>.45f))interrupt();
        if(active)turns+=std::max(0.f,delta);
        last=p.phase;
        int complete=int(turns);
        for(int i=0;i<4;i++){
            bool contact=p.ground.contact[i].support;
            if(active&&contact&&!down[i])++landed[i];
            down[i]=contact;
            complete=std::min(complete,landed[i]);
        }
        active=true;
        best=std::max(best,complete);
    }
    bool covered()const{return best>=2;}
};
} // namespace ink
