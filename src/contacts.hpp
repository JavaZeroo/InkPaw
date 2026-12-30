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
        void solve(float dt,V travel,Pet kind,Pose& p,bool confirmed,float phase,float stance){
            // Integer cursor reports may be several frames apart. Never
            // scale the stride or raise a paw from a single-frame impulse.
            velocity=mix(velocity,travel/dt,ease(dt,.084f));
            float v=velocity.len();
            speed=mix(speed,v/56,ease(dt,.065f));
            V axis=velocity/std::max(.001f,v);
            bool takingOver=weight<=0;
            if(speed>1.51f)careful=false;
            if(speed<1.16f)careful=true;
            float target=careful&&p.drag>.965f?1.f:0.f;
            weight=std::clamp(target,weight-dt/.093f,weight+dt/.055f);
            V facing=forward(p.yaw);
            if(weight<=0){moving=-1;distance=0;quiet=1;toes[0]=toes[1]={};return;}
            float scale=1-.32f*axis.y*axis.y;
            float length=std::min(26.f,8.75f+19.f*(1-std::exp(-1.85f*speed))+4.5f*speed)*scale;
            // Inherit the foot already swinging. The trailing foot may
            // actually be loaded while its partner is still in flight.
            if(takingOver){
                quiet=0;
                next=phase<.5f?1:0;
                distance=.5f*length;
            }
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
                // A diagonal one-pixel report can arrive a little after
                // the estimated pause. Allow the opposite foot to settle
                // first, and give a recently landed foot one more swing's
                // worth of time before asking it to collect again.
                if(collect&&toes[index].off.len()<2.75f&&quiet>collectAfter+.20f)index^=1;
                auto& toe=toes[index];
                bool begin=distance>=.5f*length||toe.off.len()>.58f*length;
                if(collect?toe.off.len()>2.75f:(takingOver||(confirmed&&begin))){
                    distance=collect?0:std::max(0.f,distance-.5f*length);
                    moving=index;next=1-index;progress=0;
                    duration=collect?.141f:std::clamp(.36f*length/std::max(1.f,speed*56),.077f,.215f);
                    height=legScale(kind)*(collect?2.65f:mix(2.82f,5.f,sm(.1f,1.5f,speed)));
                    toe.from=toe.off;
                    if(takingOver){
                        // Finish the open arc. Only the remaining time
                        // contributes to the predicted mid-stance position.
                        progress=sat((fract(phase+.5f*index)-stance)/(1-stance));
                        distance=.5f*length*progress*.8f;
                    }
                    toe.to=collect?V{}:axis*(length*.5f+speed*56*duration*.5f*(1-2*progress));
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
            // Once both rear feet are on this clock, a hip sway must not
            // ask the foot just landing to take another corrective step.
            p.ground.carefulPull=weight>=.999f;
            // A soft shoulder sway accompanies actual push-off only.
            p.pull=mix(p.pull,sm(.009f,.66f,speed)*p.drag,weight);
        }
    } careful;
    float phase=0,pace=0,pounce=0,closing=0;
    float swayLag=0,stance=.55f,stepHeight=3.6f,stepLength=.44f;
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
        // A missing integer report lets the pace filter decay while the
        // paw is motionless. Keep the arc fixed on those frames. When the
        // phase advances, its toe-off boundary must move more slowly so
        // it can never catch a paw that has already started to lift.
        if(advance>.0001f){
            float duty=std::min(.55f,.31f*(1-.42f*vertical)/stride);
            duty=std::max(duty,std::min(.55f,1.06f*advance));
            // Overlap the two supports as long as the leg can reach.
            // 0.235 of a body length is about 19.5 units on either
            // side of the hip in the most foreshortened projection.
            duty=std::max(duty,std::min(.5f,.235f/stride));
            stance=std::clamp(duty,stance-.55f*advance,stance+.55f*advance);
            stepHeight=mix(3.6f,6.8f,sm(0,2.5f,pace));
            stepLength=stride;
        }
        p.pull=p.drag*sm(.018f,.56f,pace);
        p.ground.hauling=true;
        for(int j=0;j<2;++j){
            float u=fract(phase+.5f*j);
            float q=sat((u-stance)/(1-stance));
            float fold=1-2*q;
            float bow=mix(.65f,.08f,vertical);
            float swing=q*(1-q)*fold*mix(bow,1.f,fold*fold*fold*fold);
            float x=u<=stance?.5f*stance-u:stance*(sm(0,1,q)-.5f)-(1-stance)*swing;
            float z=std::sin(pi*q);
            float lift=z*(.54f+.46f*z)*legScale(kind)*stepHeight;
            p.ground.rear[j]={axis*(x*stepLength*56*p.pull),lift*p.pull,u<=stance};
        }
        // Rounding in a stationary grip is not a new cursor report.
        // Retain the exact travel in support IK, but leave the pause
        // estimate alone for subpixel round-off between reports.
        careful.solve(dt,travel,kind,p,distance>.001f,phase,stance);
        // Keep the faster gait in step while CarefulPull owns both feet.
        // Each swing uses the first 80% of a half-cycle, then both feet
        // settle. Approach that phase gradually to keep the hip and tail
        // continuous when the next report takes us through the speed gate.
        if(careful.weight>0&&advance>0){
            float target=.5f*careful.next+(careful.moving<0?.45f:.4f*careful.progress);
            float drift=target-phase;
            drift-=std::round(drift);
            float correction=std::clamp(drift,-.5f*advance,.5f*advance);
            phase=fract(phase+correction);
            advance+=correction;
        }
        // Distribute any excess phase correction over subsequent frames.
        // Keep the visible pelvis and tail inside the same cadence limit.
        swayLag=std::max(0.f,swayLag+advance-dt*RunningGait::maxHz);
        p.pullPhase=fract(phase-swayLag);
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
    static constexpr float touchTolerance=Leg::touchTolerance;
    struct Toe {
        V anchor{},correction{};
        float swing=1,clearance=0,lower=0;
        bool held=false;
    };
    std::array<Toe,4> toes{};
    float scoopTravel=0;
    float sinceLanding=1;
    int lastToe=-1;
    static constexpr float halfCycle=.5f/RunningGait::maxHz;
    static float reachSquared(const Rig& rig,const Leg& leg,V shift){
        float along=shift.y/.337f;
        float f=leg.pad.f-leg.root.f+shift.x*rig.s+along*rig.c;
        float s=leg.pad.s-leg.root.s+shift.x*rig.c-along*rig.s;
        return f*f+s*s;
    }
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
    // The gait can change while a paw is airborne. Reconcile the last
    // visible pad with its next proposal in the screen plane. Existing
    // supports, deliberate taps and an attached grip have priority.
    struct LastPad {V point{};float z=0;};
    std::array<LastPad,4> shown{};
    bool known=false;
    void land(const Rig& rig,V center,float k,float dt,unsigned prior,Pose& p){
        for(const auto& leg:rig.feet){
            int i=(leg.front?0:2)+int(leg.side<0);
            auto& out=p.ground.contact[i];
            LastPad& last=shown[i];
            V pos=center+(rig.screen(leg.pad)+out.shift+rot({0,-.948f*out.rise},p.roll))*k;
            float z=leg.pad.z+out.rise;
            V delta=(last.point-pos)/k;
            float limit=.4f+(leg.front?1640.f:1390.f)*dt;
            // A low-rate update can span the entire arc after a reversal.
            // Keep a swinging heel within roughly one third of the body
            // per sample. Never move a support, change a landing or cap a tap.
            if(!leg.front&&!out.support&&p.gripping&&p.drag>.965f)
                limit=std::min(limit,18.f);
            float d2=delta.dot(delta);
            bool fixed=(out.support&&(prior&(1u<<i)))||
                (leg.front&&((leg.swat&&p.reach>.70f)||(p.gripping&&p.drag>.88f)));
            if(known&&!fixed&&d2>limit*limit){
                float keep=1-limit/std::sqrt(d2);
                float rise=0;
                if(!out.support&&z>3.42f+touchTolerance)
                    rise=std::max(3.42f+touchTolerance-z,(last.z-z)*keep);
                V offset=delta*keep;
                V shift=out.shift+offset-rot({0,-.948f*rise},p.roll);
                V v=rot(shift,-p.roll);
                float f=leg.pad.f-leg.root.f+v.x*rig.s+v.y*rig.c/.337f;
                float s=leg.pad.s-leg.root.s+v.x*rig.c-v.y*rig.s/.337f;
                float fold=Leg::flexion(f,s,reachSquared(rig,leg,out.shift));
                if(fold>0)shift=shift-rot(V{f*rig.s+s*rig.c,.337f*(f*rig.c-s*rig.s)}*fold,p.roll);
                pos=pos+(shift-out.shift+rot({0,-.948f*rise},p.roll))*k;
                out.shift=shift;out.rise+=rise;z+=rise;
                if(out.support){
                    // This is the first frame of a new landing. Commit
                    // once, before the next frame reads this anchor.
                    toes[i].anchor=pos;
                    toes[i].correction=shift;
                }
            }
            last={pos,z};
        }
        known=true;
    }
    void solve(float dt,V center,float k,Pet kind,Pose& p,const HaulSteps& haul){
        V velocity=haul.filtered;
        // Keep the actual landing through any residual lift from the
        // outgoing gait. The reach limit still wins in a sharp turn.
        bool grip=p.gripping&&p.ground.hauling&&p.drag>.965f;
        sinceLanding=grip?sinceLanding+dt:1;
        bool wait=sinceLanding<halfCycle;
        if(wait&&lastToe>=2&&toes[lastToe].held)p.ground.rear[lastToe-2].lift=0;
        float speed=grip?velocity.len():0;
        Rig rig(p,kind);
        scoopTravel=rig.scoopTravel;
        unsigned prior=0;
        bool loaded=false;
        for(const auto& leg:rig.feet){
            int i=(leg.front?0:2)+int(leg.side<0);
            Toe& toe=toes[i];
            if(toe.held)prior|=1u<<i;
            auto& out=p.ground.contact[i];
            V nominal=center+rig.screen(leg.pad)*k;
            if(inUse(rig,leg)){toe={};continue;}
            bool grounded=rig.air<=.001f&&leg.pad.z<=3.42f+touchTolerance;
            // A corrective step can end under the trailing hip one
            // frame before the scheduled swing. Join those two arcs
            // above the floor instead of landing and lifting twice.
            // Between very slow integer reports the filtered speed can
            // fall to zero. Use the planned next leg and last confirmed
            // direction until CarefulPull declares a real stop.
            bool due=p.ground.carefulPull&&!leg.front&&haul.careful.quiet<haul.careful.collectAfter&&
                     (i==haul.careful.next+2||p.ground.rear[i-2].local.dot(haul.axis)<-3.25f);
            bool defer=grip&&!leg.front&&!toe.held&&
                (wait||due||(speed>2.f&&p.ground.rear[i-2].local.dot(velocity)<-.25f*speed));
            if(defer)grounded=false;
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
                // When both hind feet stretch forward on a vertical pull,
                // start a recovery before the next report moves both hips
                // past them. The transfer below retains the last support.
                // Leave a slow settled grip to CarefulPull's alternating
                // clock. During pickup or release the pull weight alone
                // understates how fast the body is still moving.
                bool careful=p.drag>=.965f&&(p.ground.carefulPull||p.pull<=.22f);
                bool pulling=!leg.front&&p.drag>.01f&&p.ground.hauling;
                float reach=pulling?reachSquared(rig,leg,diff):0.f;
                bool collect=pulling&&!careful&&reach>22.f*22.f;
                // Both settled pull gaits already alternate the feet.
                // A swaying hip can displace the nominal pad even when
                // the actual anchor is safely within reach. Hold it until
                // the planned lift or the 30-unit reach limit.
                bool planned=pulling&&grip&&reach<30.f*30.f;
                if(planned||(!collect&&strain<=(brace?6.8f:3.25f))){
                    out.shift=diff;
                    out.support=toe.held=loaded=true;
                    toe.lower=0;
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
                // Finish a corrective hind step before the other leg's
                // planned lift. Overlap would force an airborne paw down
                // for one frame. The ordinary stride keeps its own clock.
                if(!leg.front&&p.gripping&&p.drag>.8f&&p.ground.hauling)step=std::min(step,.06f);
                toe.swing=sat(toe.swing+dt/step);
                if(toe.swing>.998f)toe.swing=1;
                float u=toe.swing;
                float z=std::sin(pi*u);
                out.shift=toe.correction*(1-sm(0,1,u));
                out.rise=z*toe.clearance;
                // A recovery step may overlap the scheduled hind swing.
                // Both lift the same paw. Blend their heights in quadrature
                // so neither arc is lost or doubled before a load transfer.
                if(!leg.front&&p.ground.hauling&&leg.pad.z>3.42f&&out.rise>0){
                    float planned=leg.pad.z-3.42f;
                    out.rise=std::sqrt(planned*planned+out.rise*out.rise)-planned;
                }
                if(u==1){
                    toe.correction={};out.rise=0;
                    if(grounded){toe.anchor=nominal;out.support=toe.held=loaded=true;}
                }
            }else{
                // The planned stride is already picking the paw up.
                // Relax small IK offsets while the paw is off the ground.
                toe.correction=toe.correction*std::exp(-dt/.022f);
                out.shift=toe.correction;
                if(toe.correction.dot(toe.correction)<1e-6f)toe.correction={};
            }
            if(defer)out.rise=std::max(out.rise,3.42f+.24f-leg.pad.z);
            if(toe.lower>0){
                // Release the extra support from the actual previous height.
                float z=std::max(0.f,leg.pad.z+out.rise-3.42f);
                toe.lower=std::min(std::max(0.f,z-touchTolerance),toe.lower*std::exp(-dt/.025f));
                out.rise-=toe.lower;
                if(toe.lower<.0001f)toe.lower=0;
            }
            // During the first few airborne frames a correction from the
            // prior stance and a turning hip can pull in opposite directions.
            // Absorb only that free swing in the knee, never a planted pad.
            if(!out.support&&leg.pad.z+out.rise>3.42f+touchTolerance&&
               out.shift.dot(out.shift)>.00001f){
                V v=rot(out.shift,-p.roll);
                float f=leg.pad.f-leg.root.f+v.x*rig.s+v.y*rig.c/.337f;
                float s=leg.pad.s-leg.root.s+v.x*rig.c-v.y*rig.s/.337f;
                float fold=Leg::flexion(f,s,reachSquared(rig,leg,{}));
                if(fold>0)out.shift=out.shift-rot(V{f*rig.s+s*rig.c,.337f*(f*rig.c-s*rig.s)}*fold,p.roll);
            }
        }
        // The walking planner and the final correction can each release
        // a different pair. Transfer the load before the last toe lifts.
        // Leave a true bound, roll, or tucked resting pose alone.
        if(!loaded&&rig.air<=.001f&&p.sit<.09f&&p.down<.01f&&p.ball<.001f&&
           p.fall<.001f&&p.purr<.001f&&p.spin==0&&(p.ground.flight<.999f||p.run<=.15f))
            transfer(rig,center,k,p,prior);
        land(rig,center,k,dt,prior,p);
        if(grip)for(int i=2;i<4;++i)if(!(prior&(1u<<i))&&toes[i].held){
            sinceLanding=0;lastToe=i;
        }
    }
    void transfer(const Rig& rig,V center,float k,Pose& p,unsigned prior){
        int best=-1;float cost=1e6f;
        V anchor{},correction{};
        float lift=0;
        for(const auto& leg:rig.feet){
            // A held mouse button alone does not occupy a wrist. The paw
            // stays available as long as the animal is still chasing it.
            if(leg.front&&(leg.swat||p.drag>.01f))continue;
            int i=(leg.front?0:2)+int(leg.side<0);
            const Toe& toe=toes[i];
            bool held=(prior&(1u<<i))!=0;
            // Lower the selected pad onto the floor in the rig, then solve
            // the horizontal correction against the previous desktop point.
            Joint flat=leg.pad;flat.z=3.42f;
            V pos=center+rig.screen(flat)*k;
            V shift=held?(toe.anchor-pos)/k:p.ground.contact[i].shift;
            float strain=std::sqrt(shift.x*shift.x+3.1f*shift.y*shift.y);
            float height=std::max(0.f,leg.pad.z-3.42f);
            // A small displacement in screen y is a much longer step
            // into the scene. Prefer the foot under the shoulder/hip,
            // before the receding support would stretch through the torso.
            float reach=std::sqrt(reachSquared(rig,leg,shift));
            // A frame hitch may span a full stance during a fast bound.
            // Allow that stride to take off if no leg can reach the floor.
            if(p.run>.15f&&p.ground.flight>.2f&&reach>32.f)continue;
            float score=strain+1.7f*height+(held?0.f:6.5f)+2.25f*std::max(0.f,reach-14.f);
            // During absorption retain a reachable support. A forced
            // touchdown is still available if the hips move beyond it.
            if(!leg.front&&held&&reach<30.f&&sinceLanding<halfCycle)score=-1;
            if(score>=cost)continue;
            cost=score;best=i;correction=shift;lift=leg.pad.z-3.42f;
            anchor=held?toe.anchor:pos+shift*k;
        }
        if(best<0)return;
        auto& toe=toes[best];
        toe.anchor=anchor;toe.held=true;toe.swing=1;toe.correction=correction;
        toe.lower=std::max(0.f,lift);
        p.ground.contact[best]={correction,-lift,true};
    }
};
} // namespace ink
