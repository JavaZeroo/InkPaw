#pragma once
#include "rig.hpp"

namespace ink {
inline V projectedFoot(Pet kind,int i,V facing){
    Joint j=homeFoot(kind,i<2,i%2==0?1.f:-1.f,facing.x,facing.y);
    V point=projectJoint(j,facing.x,facing.y);
    point.y-=4.f*(1-legScale(kind));
    return point;
}

// Each pair of legs supports a run briefly between two airborne phases.
// All saved contacts are in desktop pixels. Keep the last contact through
// toe-off, then carry its small correction into the first part of the swing.
struct Gallop {
    struct Contact {
        V point{},correction{};
        bool down=false;
        float release=1;
    };
    std::array<Contact,4> paws{};
    bool running=false;
    float pace=0,blend=0,weight=0,stride=0,duty=0,extension=0;
    V direction{};

    // One clock is shared by body, shoulders, tail and both pairs of paws.
    // A little hysteresis keeps the walk/run boundary stable when Windows
    // reports a mix of one- and two-pixel steps on a high-refresh screen.
    float advance(float dt,float distance,V dir,float walking,float turn,Pose& p){
        float flat=RunningGait::projection(dir);
        float instant=distance/(dt*56.f*flat);
        pace=mix(pace,instant,ease(dt,instant<pace?.021f:.030f));
        if(instant>.25f)direction=dir;
        // A fast arc still needs long running strides. Sprint through it
        // while the turn radius allows it. Pivot on short steps instead
        // when the body is reversing over its own hindquarters.
        if(pace>2.66f&&turn<std::max(4.f,1.25f*pace))running=true;
        if(pace<2.07f||turn>std::max(6.2f,1.72f*pace))running=false;
        blend=sat(blend+dt*(running?1/.086f:-1/.089f));
        weight=sm(0,1,blend);
        // For the given speed, lengthen a bound before raising cadence.
        // The instantaneous lower bound accounts for acceleration within
        // a stride. It is limited by the same reach used by Pursuit.
        float length=RunningGait::length(pace);
        float minimum=std::min(RunningGait::maxStride,instant/RunningGait::maxHz);
        stride=56.f*flat*std::max(length,minimum);
        duty=std::min(.276f,.35f/std::max(.1f,length))*
             (1-.25f*direction.y*direction.y)*(1-.20f*sm(1.8f,8.f,turn));
        // A larger stride adds flight distance, never a longer contact
        // under the hip. At low refresh rates retain a sampled landing.
        float rate=distance/(dt*std::max(.01f,stride));
        float visible=std::min(.236f*(1-.258f*direction.y*direction.y),1.60f*rate*dt);
        duty=std::max(duty,visible);
        p.step=std::max(p.step,sm(.4f,1.85f,pace)*(1-p.paw));
        extension=sm(1.94f,6.08f,pace);
        p.run=p.step*weight*mix(.52f,1.f,extension)*(1-sm(6,18,turn));
        float span=mix(walking,stride,weight);
        return std::min(distance/std::max(.1f,span),RunningGait::maxHz*dt);
    }

    // Elevate the spine only while no paw is on the floor. The two
    // suspension windows follow stance duration at the current speed.
    float suspension(float phase)const{
        auto arc=[](float x,float a,float b){
            float z=std::sin(pi*sat((x-a)/(b-a)));
            // A shorter time between foot contacts permits less lift.
            return z*z*sm(.008f,.125f,b-a);
        };
        float stretched=arc(phase,RunningGait::touch(3)+duty,RunningGait::touch(0));
        float gathered=arc(phase<.45f?phase+1:phase,RunningGait::touch(1)+duty,1+RunningGait::touch(2));
        float bound=sm(6.3f,RunningGait::topPace,pace);
        return (2.48f+1.95f*bound)*stretched+(1.85f+.82f*bound)*gathered;
    }
    void solve(int i,float phase,V center,V home,V facing,float k,Pet kind,FootPlan::Sole& foot){
        Contact& pad=paws[i];
        if(weight<=0){pad={};return;}
        float u=fract(phase-RunningGait::touch(i));
        // The screen ground plane is foreshortened. Shorten support and
        // fold the leg earlier on vertical runs to keep the knee in range.
        float q=sat((u-duty)/(1-duty));
        float fold=1-2*q;
        float returnArc=q*(1-q)*fold;
        float flex=direction.y*direction.y;
        float bow=mix(.72f,.12f,flex)*mix(1.f,.63f,sm(6.3f,RunningGait::topPace,pace));
        float ahead=u<=duty?.5f*duty-u:
            duty*(sm(0,1,q)-.5f)-(1-duty)*returnArc*mix(bow,1.f,fold*fold*fold*fold);
        bool cat=isCat(kind);
        float reach=(i<2?1.f:-1.f)*(cat?6.25f:1.3f)*mix(.58f,1.f,extension);
        V base=home+V{facing.x,.337f*facing.y}*(k*reach);
        V goal=base+direction*(k*stride*ahead);
        // Once a paw begins its swing, a changing duty factor must not
        // put it down again in the same stride. A tight curve can lift the
        // inside paw earlier without changing the other three contacts.
        if(u>.5f)pad.release=1;
        if(pad.down&&pad.release==1){
            V diff=(pad.point-goal)/k;
            if(u>duty)pad.release=duty;
            else if(diff.x*diff.x+2.89f*diff.y*diff.y>4.5f*4.5f)pad.release=u;
        }
        float end=std::min(pad.release,duty);
        bool stance=u<=end;
        if(stance){
            if(!pad.down)pad.point=goal;
            pad.correction=pad.point-goal;
        }else{
            q=sat((u-end)/(1-end));
            pad.point=goal+pad.correction*(1-sm(0,.48f,q));
        }
        pad.down=stance;
        float lift=std::sin(pi*q);
        // Keep a visible gap through the returning stroke and set
        // the pad down briskly at the end, particularly on a long bound.
        float height=lift*(.56f+.44f*lift)*(i<2?6.18f:5.65f)*legScale(kind)*mix(.73f,1.f,extension);
        // When the trot and gallop would plant this paw at different
        // positions, pick it up and step across instead of sliding it.
        V run=(pad.point-center)/k;
        float handoff=4*weight*(1-weight);
        float change=sm(.12f,12.f,(foot.local-run).len());
        foot.local=mix(foot.local,run,weight);
        foot.lift=std::max(mix(foot.lift,height,weight),3.65f*legScale(kind)*handoff*change);
        foot.planted=weight==1?stance:foot.planted&&stance;
    }

    // The frame scrubber can jump backwards. Evaluate the same steady
    // running stride without keeping a contact from a previous frame.
    static void preview(Pose& p,Pet kind,float pace=RunningGait::topPace){
        Gallop g;
        V dir=forward(p.yaw);
        g.running=true;g.blend=1;g.pace=std::max(3.f,pace);
        float dt=1.f/120;
        g.advance(dt,56*g.pace*RunningGait::projection(dir)*dt,dir,56,0,p);
        float phase=fract(p.phase);
        p.ground.weight=p.ground.flight=1;
        p.ground.suspension=g.suspension(phase);
        for(int i=0;i<4;i++)
            g.solve(i,phase,{},projectedFoot(kind,i,dir),dir,1,kind,p.ground.feet[i]);
    }
};
} // namespace ink
