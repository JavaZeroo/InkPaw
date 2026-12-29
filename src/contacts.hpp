#pragma once
#include "gallop.hpp"

namespace ink {
// A wrist holding the pointer follows the object. The hind paws still
// push off the ground. Time their alternating strokes from actual body
// travel, including the sideways part of a pull and the final brake.
struct HaulSteps {
    struct CarefulPull {
        struct Toe {
            V home{},off{},from{},to{};
        } toes[2];
        V velocity{};
        int next=0,moving=-1;
        bool careful=true;
        float speed=0,weight=0,distance=0,progress=0,duration=.16f,height=0,quiet=1;
        float collectAfter=.37f;
        void solve(float dt,V travel,Pet kind,Pose& p,bool confirmed){
            // Integer cursor reports may be several frames apart. Never
            // scale the stride or raise a paw from a single-frame impulse.
            velocity=mix(velocity,travel/dt,ease(dt,.084f));
            float v=velocity.len();
            speed=mix(speed,v/56,ease(dt,.065f));
            V axis=velocity/std::max(.001f,v);
            if(speed>1.51f)careful=false;
            if(speed<1.16f)careful=true;
            float target=careful&&p.drag>.965f?1.f:0.f;
            weight=std::clamp(target,weight-dt/.093f,weight+dt/.116f);
            V facing=forward(p.yaw);
            if(weight<=0){moving=-1;distance=0;quiet=1;toes[0]=toes[1]={};return;}
            float scale=1-.32f*axis.y*axis.y;
            float length=std::min(26.f,8.75f+19.f*(1-std::exp(-1.85f*speed))+4.5f*speed)*scale;
            if(confirmed){
                // At very low speed a single pixel can take half a second.
                // Keep the rear stance until the next report is overdue.
                // Diagonal motion often delivers x and y at different
                // times. Decay the longest recent gap gradually. A short
                // burst from one axis cannot signal a stop on its own.
                if(quiet>.085f){
                    float deadline=(quiet+dt)*1.39f+.08f;
                    collectAfter=std::clamp(std::max(.93f*collectAfter,deadline),.37f,1.83f);
                }else if(speed>.32f)collectAfter=.37f;
                distance=std::min(distance+std::max(0.f,axis.dot(travel)),length);
                quiet=0;
            }else quiet+=dt;
            for(int i=0;i<2;i++){
                auto& toe=toes[i];
                // The same body ground projection as Rig::solveLeg.
                V home=projectedFoot(kind,2+i,facing)-V{facing.x,.337f*facing.y}*
                       (2.28f*p.stretch+(isCat(kind)?4.75f*p.drag:0));
                if(toe.home.dot(toe.home)>.001f){
                    V delta=travel+home-toe.home;
                    toe.off=toe.off-delta;toe.from=toe.from-delta;toe.to=toe.to-delta;
                }else toe.off=p.ground.rear[i].local; // Start on the last running stride.
                toe.home=home;
            }
            if(moving<0){
                bool collect=quiet>collectAfter;
                int index=next;
                if(collect&&toes[index].off.len()<2.75f)index^=1;
                auto& toe=toes[index];
                bool begin=distance>=.5f*length||toe.off.len()>.58f*length;
                if(collect?toe.off.len()>2.75f:(confirmed&&begin)){
                    distance=collect?0:std::max(0.f,distance-.5f*length);
                    moving=index;next=1-index;progress=0;
                    duration=collect?.141f:std::clamp(.36f*length/std::max(1.f,speed*56),.077f,.215f);
                    height=legScale(kind)*(collect?2.65f:mix(2.82f,5.f,sm(.1f,1.5f,speed)));
                    toe.from=toe.off;
                    toe.to=collect?V{}:axis*(length*.5f+speed*56*duration*.5f);
                }
            }
            for(int i=0;i<2;i++){
                auto& toe=toes[i];
                float rise=0;
                if(i==moving){
                    progress=sat(progress+dt/duration);
                    float q=sm(.09f,.91f,progress);
                    toe.off=mix(toe.from,toe.to,q);
                    rise=height*std::sin(pi*progress);
                    if(progress>=1){moving=-1;rise=0;}
                }
                // Bound the projected reach on an abrupt reversal.
                float d=std::sqrt(toe.off.x*toe.off.x+2.15f*toe.off.y*toe.off.y);
                if(d>12)toe.off=toe.off*(12/d);
                auto& sole=p.ground.rear[i];
                float blend=4*weight*(1-weight);
                float shift=sm(.32f,9.f,(sole.local-toe.off).len());
                sole.local=mix(sole.local,toe.off,weight);
                float airborne=sm(.18f,.88f,std::max(sole.lift,rise));
                sole.lift=std::max(mix(sole.lift,rise,weight),blend*shift*2.2f*legScale(kind)*airborne);
                if(weight==1)sole.planted=rise==0;
            }
            // A soft shoulder sway accompanies actual push-off only.
            p.pull=mix(p.pull,sm(.009f,.66f,speed)*p.drag,weight);
        }
    } careful;
    float phase=0,pace=0,pounce=0,closing=0;
    V axis{},filtered{};float pending=0;
    void advance(float dt,V travel,Pet kind,Pose& p){
        float distance=travel.len();
        // Keep the previous leg phase through a one-pixel sensor ripple
        // on a stationary grip. The wrist can still follow that ripple.
        if(distance<3.1f&&p.pull<.04f)distance=0;
        V sample=distance>0?travel/dt:V{};
        // The last mouse report can move only on one axis of a diagonal.
        // Measure the net route instead of the staircase length.
        filtered=mix(filtered,sample,ease(dt,.030f));
        float speed=filtered.len()/56;
        if(speed>.06f)axis=filtered/(speed*56);
        float forward=std::max(0.f,axis.dot(sample)*dt);
        pace=mix(pace,speed,ease(dt,.024f));
        float flat=RunningGait::projection(axis);
        float stride=std::max(mix(.44f,.81f,sm(.30f,3.6f,pace))*flat,
                              pace/RunningGait::maxHz);
        stride=std::min(stride,RunningGait::maxStride);
        pending=std::min(.22f,pending+forward/(56*stride));
        float advance=std::min(dt*RunningGait::maxHz,pending);
        pending-=advance;
        phase=fract(phase+advance);
        float vertical=axis.y*axis.y;
        float duty=std::min(.55f,.31f*(1-.42f*vertical)/stride);
        duty=std::max(duty,std::min(.55f,1.06f*advance));
        p.pullPhase=phase;
        p.pull=p.drag*sm(.018f,.56f,pace);
        p.ground.hauling=true;
        for(int j=0;j<2;++j){
            float u=fract(phase+.5f*j);
            float q=sat((u-duty)/(1-duty));
            float fold=1-2*q;
            float bow=mix(.65f,.08f,vertical);
            float swing=q*(1-q)*fold*mix(bow,1.f,fold*fold*fold*fold);
            float x=u<=duty?.5f*duty-u:duty*(sm(0,1,q)-.5f)-(1-duty)*swing;
            float z=std::sin(pi*q);
            float lift=z*(.54f+.46f*z)*legScale(kind)*mix(3.6f,6.8f,sm(0,2.5f,pace));
            p.ground.rear[j]={axis*(x*stride*56*p.pull),lift*p.pull,u<=duty};
        }
        // Rounding in a stationary grip is not a new cursor report.
        // Retain the exact travel in support IK, but leave the pause
        // estimate alone for subpixel round-off between reports.
        careful.solve(dt,travel,kind,p,distance>.001f);
        // A brief push through the shoulders and a soft landing. The
        // forward reach remains independent of the planted paws.
        float launch=gate(.02f,.42f,.54f,.9f,p.drag);
        float settle=gate(.86f,.931f,.955f,.998f,p.drag);
        float impulse=p.gripping&&p.drag>closing?launch-.28f*settle:0;
        pounce=mix(pounce,impulse,ease(dt,p.gripping?.019f:.040f));
        p.ground.pounce=pounce;
        // One push per approach, even on a fluctuating edge constraint.
        closing=p.gripping?std::max(closing,p.drag):0;
    }
};

// The planner chooses the gait. This pass observes the articulated paw
// after that choice, including animation blends and size changes. During
// support the pad stays at one desktop point. A displaced leg must take
// a real recovery step before another point can be assigned.
struct GroundContacts {
    static constexpr float touchTolerance=.041f;
    struct Toe {
        V anchor{},correction{};
        float swing=1,clearance=0;
        bool held=false;
    };
    std::array<Toe,4> toes{};
    static bool inUse(const Rig& r,const Leg& leg){
        // The stroke identifier lasts through the shoulder's rebound.
        // The pad can bear weight again as soon as the wrist returns.
        // A returning pad may already be at ground height for a few
        // displayed samples while a tiny reach/roll weight remains.
        if(r.air<=.001f&&std::abs(leg.pad.z-3.42f)<=touchTolerance)return false;
        bool stroke=leg.swat&&(r.p.lift>0||r.p.reach>0);
        bool holding=leg.front&&r.p.drag>.01f;
        return stroke||holding||r.tuck>.001f||r.fall>.001f;
    }
    void solve(float dt,V center,float k,Pet kind,Pose& p){
        Rig rig(p,kind);
        for(const auto& leg:rig.feet){
            int i=(leg.front?0:2)+int(leg.side<0);
            Toe& toe=toes[i];
            auto& out=p.ground.contact[i];
            V nominal=center+rig.screen(leg.pad)*k;
            if(inUse(rig,leg)){toe={};continue;}
            bool grounded=rig.air<=.001f&&leg.pad.z<=3.42f+touchTolerance;
            if(grounded&&toe.swing>=1){
                if(!toe.held)toe.anchor=nominal;
                V diff=(toe.anchor-nominal)/k;
                // Vertical screen motion represents a larger movement
                // in depth. Start collecting before the knee overextends.
                float strain=std::sqrt(diff.x*diff.x+diff.y*diff.y*3.1f);
                // Let the landing leg flex while the other is still in
                // the air. The held anchor itself must never move.
                bool brace=!leg.front&&p.gripping&&p.ground.hauling&&
                           p.drag>.8f&&p.drag<.999f&&p.ground.rear[3-i].lift>.35f;
                // Support the chest until a wrist or the other rear
                // paw can take the load during release.
                if(!leg.front&&p.ground.hauling&&!p.gripping&&!toes[i^1].held&&p.drag>.06f)brace=true;
                if(strain<=(brace?6.8f:3.25f)){
                    out.shift=diff;
                    out.support=toe.held=true;
                    toe.correction=diff;
                    continue;
                }
                toe.clearance=std::clamp(strain*.66f,2.35f,5.4f)*legScale(kind);
                toe.swing=0;
            }
            toe.held=false;
            if(toe.swing<1){
                // Carry the last offset into the beginning of this lift
                // so toe-off cannot snap when the body changes direction.
                float step=std::clamp(.12f-.007f*p.maxPace*p.run,.055f,.12f);
                toe.swing=sat(toe.swing+dt/step);
                if(toe.swing>.998f)toe.swing=1;
                float u=toe.swing;
                float z=std::sin(pi*u);
                out.shift=toe.correction*(1-sm(0,1,u));
                out.rise=z*toe.clearance;
                if(u==1){
                    toe.correction={};out.rise=0;
                    if(grounded){toe.anchor=nominal;out.support=toe.held=true;}
                }
            }else{
                // The planned stride is already picking the paw up.
                // Relax small IK offsets while the paw is off the ground.
                toe.correction=toe.correction*std::exp(-dt/.022f);
                out.shift=toe.correction;
                if(toe.correction.dot(toe.correction)<1e-6f)toe.correction={};
            }
        }
    }
};
} // namespace ink
