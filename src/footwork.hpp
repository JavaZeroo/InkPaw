#pragma once
#include "contacts.hpp"

namespace ink {
// The simulation clock decides when to ask for a walk. This second pass runs
// after following, including its spring, turn and screen-edge constraints.
// Contacts live in physical screen pixels; gait parameters use 56 rig units.
struct Footwork {
    struct Foot {
        V point{},start{};
        float progress=1,height=0,stepHeight=0,reach=1;
        bool collecting=false;
    };
    std::array<Foot,4> feet{};
    Gallop gallop;
    GroundContacts pins;
    HaulSteps haul;
    V previous{},velocity{};
    double last=-100,lastTravel=-100;
    float previousSize=0,phase=0,span=1,lastYaw=0,turn=0,stagger=.21f;
    float bounce=1,lean=0,tail=0,targetBounce=1,targetLean=0,targetTail=0;
    uint32_t seed=0x7da25e63u;
    bool live=false;
    Pet animal=Ink;
    void reset(){
        uint32_t keep=seed;
        *this=Footwork{};seed=keep;
    }
    // One draw per step, never per render. Replaying a seed yields the
    // same stride variation on a 60 Hz and a high-refresh display.
    float variation(){
        seed=1664525u*seed+1013904223u;
        return float(seed>>8)*(2.f/16777216.f)-1.f;
    }
    void nextStep(float speed){
        span=1+.064f*variation();
        stagger=mix(.21f,.065f,speed);
        targetBounce=1+.115f*variation();
        targetLean=.37f*variation();
        targetTail=2.7f*variation();
    }
    void place(double t,V center,float size,Pose& p,Pet kind){
        float dt=float(t-last),k=size/56.f;
        V travel=(center-previous)/k;
        bool first=last<0||kind!=animal;
        if(first){pins={};haul={};travel={};}
        plan(t,center,size,p,kind);
        dt=std::clamp(dt,.00001f,.050f);
        if(p.drag>.001f)haul.advance(dt,travel,kind,p);
        else haul={};
        bool before[]={pins.toes[2].held,pins.toes[3].held};
        pins.solve(dt,center,k,kind,p,haul);
        // The contact pass can land a free heel early to support the
        // body. Align the fast gait to that touchdown and carry the
        // correction in swayLag so the pelvis and tail do not jump.
        if(p.drag>.965f&&p.gripping&&haul.careful.weight==0){
            for(int i=0;i<2;++i)if(!before[i]&&pins.toes[2+i].held){
                float diff=.5f*i-haul.phase;
                diff-=std::round(diff);
                if(diff>.06f&&diff<.45f){
                    haul.phase=fract(haul.phase+diff);
                    haul.swayLag=fract(haul.swayLag+diff);
                }
            }
        }
    }
    void plan(double t,V center,float size,Pose& p,Pet kind){
        float dt=float(t-last),k=size/56.f;
        V travel=(center-previous)/k;
        float rotate=std::abs(angleDiff(lastYaw,p.yaw));
        // A real gallop can cover more than 24 rig units in a frame
        // at 30 or 60 Hz. Keep the same stride clock through that run.
        bool sprint=p.bounding||(p.run>.18f&&p.step>.30f);
        // The two gaits overlap as the wrists release or grasp a moving
        // object. Keep the running phase continuous until the handoff ends.
        bool folded=p.drag>.985f||(p.drag<=.001f&&p.stretch>.075f);
        bool resetFrame=dt<=0||dt>.125f||kind!=animal||std::abs(previousSize-size)>.35f*size||
                        travel.len()>(sprint?144.f:24.f)||p.down>.01f||p.sit>.09f||folded||
                        p.paw>.999f||p.ball>.001f||p.fall>.001f||p.spin!=0||p.purr>.001f;
        previous=center;previousSize=size;last=t;lastYaw=p.yaw;animal=kind;
        p.ground={};
        if(resetFrame||!live)gallop={};
        if(resetFrame||(!live&&p.step<.006f)){
            live=false;velocity={};turn=0;return;
        }
        float distance=travel.len();
        // Once gathering, a final subpixel adjustment must not restart
        // the other diagonal as a new walking stride.
        bool settling=live&&t-lastTravel>dt+.035&&t-lastTravel<.405;
        bool moving=distance>dt*(settling?2.20f:.75f)&&p.step>.003f;
        if(moving)lastTravel=t;
        float quiet=float(t-lastTravel);
        if(quiet>.405f){live=false;velocity={};return;}
        V facing=forward(p.yaw);
        std::array<V,4> home;
        for(int i=0;i<4;i++)home[i]=center+projectedFoot(kind,i,facing)*k;
        if(!live){
            for(int i=0;i<4;i++){feet[i]={};feet[i].point=home[i]-travel*k;}
            // Start a long chase from collected legs. Hip extension
            // then coincides with the first reach towards the new target.
            // Never restart an existing stride just because the goal moved.
            phase=p.bounding?.455f:sprint?fract(p.phase-.37f):0;
            live=true;nextStep(0);
        }
        velocity=mix(velocity,travel/dt,ease(dt,.072f));
        turn=mix(turn,rotate/dt,ease(dt,.05f));
        float speed=velocity.len(),pace=speed/56.f;
        float pivot=sm(2.2f,9.0f,std::max(turn,rotate/dt));
        V dir=velocity/std::max(.5f,speed);
        // Short strides on a tiptoe walk, longer ones when accelerating.
        // Adjust for the camera's foreshortening along the vertical axis.
        float length=(6.2f+19.f*(1-std::exp(-2.3f*pace))+7.f*std::min(3.f,pace))*
                     (1-.29f*dir.y*dir.y)*span;
        // Travel controls the clock. Turning shoulders orient the swing
        // even when consecutive subpixel samples disagree about direction.
        float cycle=gallop.advance(dt,distance,facing,length,turn,p);
        float advance=moving?cycle:0;
        float old=phase;
        phase=fract(phase+advance);
        float fast=sm(.48f,1.9f,pace);
        if(phase<old||(old<.5f&&phase>=.5f))nextStep(fast);
        float liveWeight=(1-p.paw)*(1-sm(.289f,.405f,quiet))*(1-sm(.015f,.975f,p.drag));
        p.ground.flight=gallop.weight;
        p.ground.suspension=gallop.suspension(fract(phase+.37f));
        // Distance can stop advancing halfway through a bound. Settle the
        // spine with actual speed even as the running legs finish blending.
        p.ground.airWeight=sm(.95f,2.42f,gallop.pace);
        p.ground.weight=liveWeight;
        float easeBody=ease(dt,.108f);
        bounce=mix(bounce,targetBounce,easeBody);
        lean=mix(lean,targetLean,easeBody);tail=mix(tail,targetTail,easeBody);
        p.ground.bounce=mix(1.f,bounce*mix(.46f,1.f,sm(.04f,1.05f,pace)),liveWeight);
        p.ground.lean=lean*liveWeight;p.ground.tail=tail*liveWeight;
        // A four-beat walk tightens into alternating diagonal pairs.
        // The lift-off events are driven by distance. A time bound lets a
        // paw already in the air finish the step when the mouse stops.
        float swingFraction=mix(.29f,.388f,fast);
        // Reposition the feet close to the hips during a sharp turn.
        // Release a planted toe by lifting it before the leg stretches.
        float swingTime=mix(mix(.245f,.18f,fast),.088f,pivot);
        float flight=std::min(swingFraction,speed*swingTime/length);
        // During a short walk the other diagonal may still be finishing
        // its last swing. Count real load-bearing pads, not gait phases.
        int supports=0;
        for(int i=0;i<4;i++)if(feet[i].progress>=1&&pins.toes[i].held)++supports;
        for(int i=0;i<4;i++){
            Foot& foot=feet[i];
            float start=.035f+(i<2?stagger:0.f)+(i%2?.5f:0.f);
            bool takeOff=fract(start-old)<advance;
            float error=(home[i]-foot.point).len()/k;
            // Collect diagonal pairs one at a time, leaving room for
            // the first 124 ms swing to land before the next pair lifts.
            float settle=(i==0||i==3)?.035f:.168f;
            bool collect=quiet>settle&&error>.08f;
            bool stretched=error>mix(std::max(5.6f,length*.56f),5.4f,pivot);
            // A curve can move the foot sideways faster than the body
            // travels. Lift at the reach limit before clamping the swing.
            V offset=(foot.point-home[i])/k;
            bool limit=offset.x*offset.x+1.68f*offset.y*offset.y>14.24f*14.24f;
            bool loaded=pins.toes[i].held;
            // Reserve two supports at walking speed. One may need an
            // independent corrective step as the grip or walk blends out.
            bool transfer=loaded&&supports<=2&&p.run<.1f&&p.ground.flight<.01f;
            // A real overextension or gallop still takes priority.
            if(foot.progress>=1&&(limit||(!transfer&&(collect||(moving&&(takeOff||stretched)))))){
                if(loaded)--supports;
                foot.start=foot.point;foot.progress=0;foot.collecting=collect;
                foot.reach=1+.052f*variation();
                float height=collect?std::clamp(error*.47f,.32f,2.85f):mix(2.12f,5.31f,sm(.03f,1.19f,pace));
                foot.stepHeight=height*(1+.125f*variation())*legScale(kind);
            }
            if(foot.progress<1){
                float step=foot.collecting?dt/.124f:std::max(dt/swingTime,advance/swingFraction);
                foot.progress=sat(foot.progress+step);
                float q=foot.progress;
                // Close the swing on the frame the pad first touches the
                // floor. A near-complete swing must not replan a second
                // touchdown from the next frame's hip position.
                float lift=std::sin(pi*q);
                if(q>.9f&&foot.stepHeight*lift*lift<=GroundContacts::touchTolerance)
                    q=foot.progress=1;
                // Aim for mid-stance under the hip. At constant velocity
                // this future landing point is fixed even during the swing.
                float reach=foot.collecting?0:(.5f+(.5f-q)*flight)*length*foot.reach*(1-.79f*pivot);
                V landing=home[i]+dir*(reach*k*(1-sm(.01f,.102f,quiet)));
                foot.point=mix(foot.start,landing,sm(0,1,q));
                foot.height=q>=1?0:foot.stepHeight*lift*lift;
            }
            V delta=(foot.point-home[i])/k;
            // In a sudden turn the hips can outrun the planted foot. Release
            // the constraint before the leg stretches through the torso.
            float radius=std::sqrt(delta.x*delta.x+delta.y*delta.y*1.68f);
            if(radius>14.3f)foot.point=home[i]+delta*(14.3f*k/radius);
            p.ground.feet[i]={(foot.point-center)/k,foot.height,foot.progress>=1};
            gallop.solve(i,fract(phase+.37f),center,home[i],facing,k,kind,p.ground.feet[i]);
        }
        // Share the clock with the gallop. Crossfading two unrelated cyclic
        // phases at a half-turn would make the legs jump on acceleration.
        p.phase=fract(phase+.37f);
    }
};
} // namespace ink
