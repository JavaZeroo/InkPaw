#pragma once
#include "canvas.hpp"
#include "keypose.hpp"

namespace ink {
// Forward, animal's left, height. Body rotation and the camera determine occlusion.
struct Joint {
    float f=0,s=0,z=0;
    Joint operator+(Joint b)const{return {f+b.f,s+b.s,z+b.z};}
    Joint operator-(Joint b)const{return {f-b.f,s-b.s,z-b.z};}
    Joint operator*(float a)const{return {f*a,s*a,z*a};}
};
inline Joint mix(Joint a,Joint b,float t){return a+(b-a)*t;}
inline float legScale(Pet pet){
    return pet==Hamster?.58f:pet==Rabbit?.75f:pet==Doxie?.68f:pet==Pug?.87f:1.f;
}
inline float spineLength(Pet pet){
    return pet==Hamster?.66f:pet==Rabbit?.82f:pet==Doxie?1.55f:pet==Pug?.86f:
           isCat(pet)?1.132f:1.f;
}
inline float stanceWidth(Pet pet){return pet==Hamster?4.8f:isCat(pet)?6.57f:5.f;}
// A three-quarter view shows less of the cat's back. Apply the same
// projection to the rest pose and to future foot targets. Planted feet
// stay at their original screen positions while the shoulders turn.
inline Joint homeFoot(Pet pet,bool front,float side,float s,float c){
    float depth=spineLength(pet);
    if(isCat(pet))depth*=1-.334f*quarterView(s,c);
    return {(front?10.8f:-10.35f)*depth,side*(stanceWidth(pet)+.57f),3.42f};
}
inline V projectJoint(Joint j,float s,float c){
    return {j.f*s+j.s*c,.337f*(j.f*c-j.s*s)-.948f*j.z+24.f};
}
struct Leg {
    static constexpr float touchTolerance=.041f;
    // Soft limit on free leg extension, in the ground plane. The
    // transition is tangent at 21 units and approaches 30 asymptotically.
    static float flexion(float forward,float side,float originalSquared=0){
        float r2=forward*forward+side*side;
        if(r2<=21.f*21.f||r2<=originalSquared)return 0;
        float base=originalSquared>21.f*21.f?std::sqrt(originalSquared):21.f;
        float length=std::sqrt(r2),extra=length-base;
        return extra*extra/((std::max(1.f,30.f-base)+extra)*length);
    }
    Joint root,knee,pad;
    float depth=0,side=1;
    bool front=false,swat=false;
};
struct Rig {
    Pose p;
    KeyPose key;
    Pet type;
    bool cat,dog,ham,rab;
    float t,s,c,yaw,face,fc,fs,tilt,dip;
    float glance=0,eyeLead=0,rearTap=0,counterLean=0;
    float bob,breathe,dash,idle,stretch,up,smack,walk,kneel,tuck,fold,fall,air,pull;
    float scoopTravel=0;
    float headRad,headTall,earFlex,torsoWidth,bodyLong,legTall;
    V head,body,centre,hip,breast;
    Joint pelvis,chest,skull;
    std::array<Leg,4> feet;
    static constexpr int NT=17;
    std::array<V,NT> tail;
    std::array<float,NT> tailR;

    Rig(Pose pose,Pet pet):p(pose),type(pet){
        cat=isCat(type);dog=type>=Brown&&type<=Golden;
        ham=type==Hamster;rab=type==Rabbit;
        t=p.time;
        fall=p.fall;tuck=p.ball;
        // In the middle of a somersault the chin and ears tuck behind
        // the shoulder. Shorten the silhouette without changing azimuth.
        fold=cat?tuck*(1-sm(-.67f,.45f,std::cos(std::abs(p.roll)-.42f))):0.f;
        // Spin is an intentional turn about the ground normal. A wheel
        // roll rotates the tucked skeleton in the screen plane only.
        yaw=p.yaw+p.spin;
        s=std::sin(yaw);c=std::cos(yaw);
        if(p.left||p.right){
            rearTap=rearStrike(c);
            counterLean=(p.left-p.right)*rearTap*(p.lift+.16f*p.reach);
        }
        float orient=std::clamp(2.52f*s,-1.f,1.f);
        breathe=mix(std::sin(tau*t/4.f),std::sin(tau*t/3.6f),p.sleep);
        kneel=p.down*(1-fall)*(1-tuck);
        idle=p.sit*(1-kneel)*(1-tuck)*(1-fall);
        stretch=p.stretch*(1-tuck)*(1-fall);
        up=p.lift*mix(.73f,1.f,p.pair());
        smack=p.reach*mix(.76f,1.f,p.pair());
        walk=p.step*(1-kneel)*(1-stretch)*(1-fall)*(1-tuck);
        dash=p.run*(1-kneel)*(1-stretch)*(1-fall)*(1-tuck);
        pull=p.pull*(1-kneel)*(1-fall)*(1-tuck);
        float cycle=p.phase*tau;
        // A gallop has two intervals of flight. Only lift the entire
        // rig in the gaps between the fore and rear contact windows.
        float race=fract(p.phase);
        float floatOut=gate(.411f,.458f,.474f,.515f,race);
        float gather=gate(.856f,.937f,1.002f,1.065f,fract(race+.2f)+.8f);
        float extend=-std::cos(cycle+.18f);
        bob=walk*mix(-1.13f*std::cos(2*cycle),1.66f*std::sin(cycle+.13f),dash);
        float suspension=mix(2.26f*floatOut+1.73f*gather,p.ground.suspension,p.ground.flight);
        // A hint of the incoming gallop must not release all four feet
        // while the body is still in the walking part of the transition.
        float bound=dash*suspension*p.ground.airWeight*sm(.15f,.35f,dash);
        air=(bound+2.4f*p.pair()*up+
             1.02f*std::abs(std::sin(p.roll))*tuck)*(1-fall);
        // The outgoing run cannot keep the first planted heel airborne.
        if(p.ground.hauling)air*=1-sm(.70f,.94f,p.drag);
        legTall=legScale(type);
        bodyLong=spineLength(type);
        torsoWidth=cat?11.88f:ham?11.1f:rab?10.0f:(type==Pug?11.f:9.7f);
        float longness=bodyLong*(1+dash*(.115f+.255f*extend))*(1-.31f*idle-.55f*tuck);
        // A running cat opens its spine and reaches further with the neck.
        // The walk still uses the same on-screen foot anchors.
        float angled=cat?quarterView(s,c)*(1-idle)*(1-stretch)*(1-dash):0;
        if(cat){
            longness=longness*(1-.307f*angled)+dash*(.398f+.057f*extend);
            torsoWidth-=.69f*angled+.37f*c*c*(1-kneel);
        }
        float height=16.5f*legTall + (ham?2.4f:0) + (cat?4.78f:0);
        float wave=std::sin(tau*t/4.f);
        float sway=std::sin(cycle)*walk;
        bob*=p.ground.bounce;
        float side=p.rumble*.62f + (p.bank+p.ground.lean)*walk;
        pelvis={-8.15f*longness-1.6f*idle-2.8f*stretch,side-sway*.82f,
                height+bob*.69f+wave*.32f-1.65f*dash+stretch*3.65f-1.4f*up};
        float haul=p.pullPhase*tau;
        pelvis.f+=.67f*pull*std::sin(haul*2+.35f);
        pelvis.s+=1.48f*pull*std::sin(haul-.14f);
        pelvis.z-=1.45f*pull*std::cos(haul*2-.34f);
        chest={7.6f*longness+2.3f*stretch-1.75f*up+2.6f*smack,side+sway*.64f,
               height+1.35f+bob+breathe*.44f-1.8f*dash+3.65f*up-7.55f*smack+1.1f*p.rebound};
        if(cat)pelvis.f-=3.05f*idle;
        pelvis.z=mix(pelvis.z,9.55f+.17f*breathe,idle);
        chest.z=mix(chest.z,(cat?27.19f:21.6f)-(1-legTall)*8+.51f*breathe,idle);
        chest.z=mix(chest.z,7.9f+std::sin(t*3)*.51f+(cat?3.9f*p.drag:0),stretch);
        chest=mix(chest,{8.15f,0,7.05f+.28f*breathe+1.89f*p.peek},kneel);
        float profile=cat?sm(.8f,.998f,std::abs(s)):0;
        pelvis=mix(pelvis,{-7.3f*bodyLong-3.64f*profile,0,8.35f+.66f*breathe-.48f*p.settle},kneel);
        chest=mix(chest,{8.4f,0,8.68f},fall);
        pelvis=mix(pelvis,{-9.25f,0,9.2f},fall);
        pelvis=mix(pelvis,{-4.6f,0,17.1f},tuck);
        chest=mix(chest,{2,0,13.95f},tuck);
        float neck=cat?16.94f:(rab?12:ham?9.35f:13.5f);
        float headf=cat?7.8f:ham?5.5f:7;
        skull=chest+Joint{headf+dash*1.35f-up*1.15f+1.3f*smack,side*.24f,
                       neck+.44f*breathe-.62f*bob-1.75f*dash+2.1f*p.meow+.66f*p.yawn
                       +.62f*p.rebound+1.3f*p.purr};
        skull.f-=idle*(cat?.3f:1.92f)+1.28f*p.meow;
        if(cat){
            float quarter=sm(.2f,.74f,c)*(1-sm(.76f,1.f,c));
            skull.f+=1.86f*dash-5.68f*quarter*(1-idle)*(1-dash);
            skull.z-=1.91f*angled*sm(.18f,.74f,c);
            // Viewed head on the chin settles closer to the shoulders.
            skull.z-=2.11f*sm(.71f,1.f,c)*(1-idle)*(1-dash);
            skull.f+=.68f*profile*(1-idle)*(1-dash);
            // Settle the shoulders over the haunches in profile without
            // steering sideways or changing the position of a planted paw.
            skull.f-=3.11f*idle*profile;
            chest.f-=1.79f*idle*profile;
        }
        // During a pickup the front wrists stay on their original path.
        // Lean over the shoulders, then settle onto the first rear pad.
        float spring=p.ground.pounce*legTall;
        pelvis.z+=3.17f*spring;
        chest.z+=1.92f*spring;
        skull.z+=1.26f*spring;
        // On a drag keep the chin above the wrists and the forepaws visible.
        float gripHead=cat?p.drag:0;
        // Extend the arms from the shoulders rather than pushing the
        // target around. Rear feet and hip share the same translation.
        pelvis.f-=4.75f*gripHead;
        chest.f-=4.75f*gripHead;
        // Let the shoulder follow the wrist as the paw touches down.
        float followThrough=sm(0,.92f,p.reach);
        float dipToTarget=std::min(11.6f,2.5f+std::max(0.f,p.aimOffset.y)*.53f*(1-rearTap))*followThrough;
        float lean=followThrough*(2.8f+2.2f*s*s);
        chest.z-=dipToTarget;
        chest.f+=lean;
        skull.f+=lean*.75f;
        skull.z-=dipToTarget*.88f;
        pelvis.z-=dipToTarget*.19f;
        // Shift weight onto the opposite side during pickup. The feet and
        // heading have their own constraints and never pivot with the neck.
        pelvis.s-=2.34f*counterLean;
        chest.s-=2.82f*counterLean;
        skull.s-=3.58f*counterLean;
        if(cat&&rearTap>0){
            // The head settles a little later than the pad. Absorb the
            // landing through the neck and chest, never the foot anchors.
            float compression=rearTap*p.compression*(1-kneel);
            chest.z-=1.78f*compression;
            skull.z-=5.1f*compression;
        }
        skull.f+=p.attention*1.05f;
        skull.z+=p.attention*1.10f;
        skull=mix(skull,{16.7f-10.1f*gripHead,side,14.84f+std::sin(3.3f*t)*.57f+
                         1.25f*p.drag+9.67f*gripHead},stretch);
        const float chin=p.chinLift();
        skull=mix(skull,{(cat?15.2f:12.83f)-chin+1.17f*profile,1.1f,
                         (cat?12.7f:10.92f)-1.92f*profile+.34f*breathe+5.23f*chin-.94f*p.settle},kneel);
        skull=mix(skull,{16.6f,0,12.6f+.4f*std::sin(11*t)},fall);
        skull=mix(skull,{cat?8.2f:5.1f,-1,cat?21.12f:18.8f},tuck);
        skull=mix(skull,{3.92f,0,17.5f},fold);

        if(wideFace(type)){
            // Orthographic proportions of the seated model sheet. Keep the
            // crown at the same height when the body turns its back.
            torsoWidth=10.08f;
            skull.z+=1.65f*kneel+1.7f*stretch+.95f*fall;
            float lift=.46f*breathe+2.1f*p.meow+1.3f*p.purr;
            skull=mix(skull,{7.8f,side*.62f,(38.65f+2.6286f*c)/.948f+lift},idle);
            chest=mix(chest,{6.5f,0,(19.4f+2.1905f*c)/.948f+.29f*breathe},idle);
            pelvis=mix(pelvis,{-3.7f,0,(5.9f-1.2469f*c)/.948f},idle);
        }

        // Neutral tracking and the optional head turn share the same
        // shoulder frame. Neither can move the torso or a planted paw.
        face=yaw+p.look+p.bank*.43f;
        if(wideFace(type))face-=.098f*std::sin(2*face)*sm(0,.65f,c);
        else if(cat)face-=.334f*std::sin(2*face)*sm(.01f,.65f,c);
        else face-=.10f*std::sin(face);
        float nod=0;
        if(cat&&p.gaze.amount>0){
            float weight=p.gaze.amount;
            float from=p.gaze.heading;
            // Leave a hint of profile, and a comfortable neck limit when
            // facing away. The chin settles a little further as we curl up.
            float profileBias=.20f+.302f*sm(.41f,1.46f,std::abs(from));
            float bias=mix(profileBias,.115f,kneel);
            float delta=std::clamp(bias*std::sin(from)-from,-2.19f,2.19f);
            float quiet=mix(.16f,.018f,kneel)*p.look;
            glance=weight*delta;
            face=mix(face,yaw+delta+quiet,weight);
            float arc=4.f*weight*(1-weight);
            float pivot=mix(1.18f,3.65f,sm(1.60f,pi,std::abs(from)));
            // Slightly extend the chin beyond the shoulder in profile.
            skull.f+=pivot*(std::cos(glance)-1)+1.08f*weight*s*s;
            skull.s+=pivot*std::sin(glance);
            nod=arc*std::min(1.f,std::abs(delta));
            skull.z+=.64f*nod+weight*(1.14f*(1-kneel)+.46f*s*s);
            eyeLead=.072f*arc*delta;
        }
        if(p.keys.current.weight>0||p.keys.previous.weight>0){
            key.apply(p);
            skull.z+=key.rise;
            face+=p.notice*key.focus*.105f*p.keys.current.side;
        }
        fc=std::cos(face);fs=std::sin(face);
        tilt=.036f*std::sin(t*pi)+.041f*sway+.119f*p.bank;
        tilt+=s*(.10f*smack-.194f*up-.39f*p.meow+.163f*stretch-.113f*p.rebound);
        tilt+=orient*((.062f+.217f*std::abs(c))*kneel*(1-chin)+2.28f*fall+.54f*tuck);
        tilt+=(p.left-p.right)*.069f*p.lift+.119f*counterLean;
        if(cat)tilt+=.072f*s*idle+.072f*std::sin(glance)*nod+
                     .096f*s*kneel*p.gaze.amount*(1-chin);
        dip=1.12f*smack+.45f*stretch+.84f*kneel-2.04f*p.meow-1.72f*p.yawn-.75f*up-1.32f*chin;
        if(cat)dip-=p.gaze.amount*mix(1.47f+1.37f*s*s,.57f,kneel);
        tilt+=key.cant+.056f*p.ear-.035f*p.attention*s;
        earFlex=key.ears+.47f*nod+.36f*std::sin(pi*t)+.86f*std::sin(cycle-.63f)*walk+1.85f*smack+
                2.41f*dash+1.5f*stretch+1.3f*kneel+2.1f*p.meow+1.2f*p.bank*s;
        earFlex+=p.ear*3.1f-p.attention*2.85f;
        headRad=(cat?16.13f:ham?13.2f:rab?11.6f:type==Pug?13.6f:type==Doxie?11.3f:12.5f);
        headTall=(cat?13.75f:ham?11.3f:rab?12.15f:type==Doxie?10.f:11.95f);
        if(cat)headRad*=1-.139f*fs*fs+.008f*kneel;
        if(wideFace(type)){
            tilt-=.072f*s*idle+.018f*std::sin(t*pi);
            headRad=19.57f-1.61f*fs*fs;headTall=16.51f;
        }
        headTall*=1-.057f*smack-.114f*kneel+.045f*up-.10f*tuck;
        centre=V{0,(1-legTall)*-4.f};
        hip=screen(pelvis);breast=screen(chest);body=mix(hip,breast,.51f);head=screen(skull);
        for(int i=0;i<4;++i)solveLeg(i);
        std::sort(feet.begin(),feet.end(),[](const Leg& a,const Leg& b){return a.depth<b.depth;});
        solveTail();
    }
    float depth(Joint j)const{return j.f*c-j.s*s+.08f*j.z;}
    V screen(Joint j)const{
        V v=projectJoint(j,s,c);v.y-=air;
        V centreRoll{0,8.8f-air};
        return centre+centreRoll+rot(v-centreRoll,p.roll);
    }
    V facePoint(float x,float y)const{return head+rot({x,y},tilt+p.roll);}
    // Head-local forward and left offsets are projected in the independently turned face frame.
    V headJoint(float f,float side,float z)const{
        return facePoint(f*fs+side*fc,.29f*(f*fc-side*fs)-z);
    }
    void solveLeg(int i){
        Leg& l=feet[i];l.front=(i<2);l.side=(i%2==0?1.f:-1.f);
        bool front=l.front;
        float side=l.side;
        StepPath stroll(p.phase+(front?0:.552f)+(side>0?0:.5f),walkStride,walkContact);
        StepPath gallop(p.phase-(front?.53f:.085f)+side*.014f,runStride,runContact);
        float advance=mix(stroll.advance,gallop.advance,dash)*walk;
        float lift=mix(stroll.lift*4.96f,gallop.lift*(front?5.66f:5.28f),dash)*walk*legTall;
        // Contact and flight are separated so the stance foot stays on the ground.
        float wide=stanceWidth(type);
        l.root=(front?chest:pelvis)+Joint{front?.89f:-.35f,wide*side,-1.6f};
        l.pad=homeFoot(type,front,side,s,c)+Joint{advance+(front?1.f:-1.f)*dash*(cat?6.25f:1.3f),p.rumble*.36f,lift};
        if(p.ground.weight>0){
            // Invert the ground-plane projection. The anchor is fixed in
            // both screen axes, including when walking away from the camera.
            const auto& sole=p.ground.feet[i];
            V v=sole.local-centre;
            float along=(v.y+.948f*3.42f-24.f+air*(1-p.ground.flight))/.337f;
            Joint target{v.x*s+along*c,v.x*c-along*s,3.42f+sole.lift};
            l.pad=mix(l.pad,target,p.ground.weight);
            lift=mix(lift,sole.lift,p.ground.weight);
        }
        l.pad.f+=1.21f*p.rebound*(front?1.f:0.f);
        if(wideFace(type)&&idle>0){
            // Fold the paws underneath the chest on sitting. An actual
            // lift during the fold releases the preceding floor contact.
            float close=-s*side;
            float f=front?11.3f-1.26f*close:-.27f;
            float across=side*(front?3.73f:8.73f);
            float y=front?23.51f+.93f*c+.18f*close:23.50f+.23f*close;
            float z=(24.f-y+.337f*(f*c-across*s))/.948f;
            l.pad=mix(l.pad,{f,across,z},idle);
            l.pad.z+=20.f*idle*(1-idle);
            float x=front?9.76f-.97f*close:-2.55f;
            float lateral=side*(front?5.03f:7.95f);
            float height=(24.f-(front?12.07f:13.1f)+.337f*(x*c-lateral*s))/.948f;
            l.root=mix(l.root,{x,lateral,height},idle);
        }else l.pad.f=mix(l.pad.f,front?8.2f:-5.65f,idle);
        if(cat&&front&&!wideFace(type)){
            // Set both wrists next to the haunches when sitting. The
            // foreshortened far paw remains a little higher than the other.
            l.pad.z+=idle*(1.16f-1.78f*s*side);
        }
        float swing=0;
        if(!front){
            // Hand off the rear swing once. Carrying the residual run
            // into the pull would lift both feet through the landing.
            if(p.ground.hauling){
                float close=sm(.58f,.93f,p.drag);
                l.pad=mix(l.pad,homeFoot(type,false,side,s,c),close);
                lift*=1-close;
            }
            l.pad.f-=2.28f*stretch+(cat?4.75f*p.drag:0);
            // For 54% of each cycle this foot stays planted while the body
            // moves forward. The other foot advances on a raised arc.
            float u=fract(p.pullPhase+(side>0?0.f:.5f));
            float portion=sat((u-pullContact)/(1-pullContact));
            float x=u<pullContact?1-2*u/pullContact:2*sm(0,1,portion)-1;
            swing=std::sin(pi*portion);swing*=swing;
            float halfTravel=28.f*pullStride*pullContact;
            if(p.ground.hauling){
                const auto& sole=p.ground.rear[i-2];
                V offset=sole.local;
                l.pad=l.pad+Joint{offset.x*s+offset.y*c/.337f,offset.x*c-offset.y*s/.337f,sole.lift};
                swing=sole.lift/(6.8f*legTall);
                // Ease the heel onto a real flat interval before contact IK.
                float z=std::max(0.f,l.pad.z-3.42f);
                l.pad.z=3.42f+z*sm(.28f*legTall,1.23f*legTall,z);
            }else{
                l.pad.f+=x*halfTravel*pull;
                l.pad.z+=swing*6.8f*legTall*pull;
                l.pad.s+=side*(.6f+.8f*swing)*pull;
            }
        }else{
            float grip=mix(25.6f+std::sin(t*4+side)*.48f,24.5f,p.drag);
            // Retract the wrists before they touch down, slightly apart
            // in time. Keep the approach and normal stretch independent.
            bool release=!p.gripping&&p.ground.hauling;
            float recover=release?sm(.116f,.54f,p.drag):1.f;
            float lowering=release?sm(side>0?.347f:.27f,.798f,p.drag):1.f;
            l.pad.f=mix(l.pad.f,grip,stretch*recover);
            l.pad.z+=gripLift*p.drag*lowering;
            if(p.gripping){
                V v=p.gripOffset;
                l.pad=l.pad+Joint{v.x*s,v.x*c,-v.y/.948f};
            }
        }
        l.pad=mix(l.pad,{front?16.2f:-3.5f,side*5.1f,3.46f},kneel);
        // Compress the *planned* reach before solving ground contacts.
        // A step deep into the screen, especially where run and drag
        // overlap, can otherwise put the next landing beyond the hip.
        if((p.ground.weight>0||p.ground.hauling)&&!(front&&p.gripping&&p.drag>.94f)){
            float f=l.pad.f-l.root.f,d=l.pad.s-l.root.s;
            float fold=Leg::flexion(f,d);
            l.pad.f-=f*fold;l.pad.s-=d*fold;
        }
        l.knee=mix(l.root,l.pad,.54f)+Joint{(front?-1.f:2.5f)*(1-stretch),.35f*side,.23f};
        l.knee=l.knee+Joint{(front?-1.45f:1.61f)*lift,.17f*side*lift,.53f*lift}*.51f;
        if(!front)l.knee=l.knee+Joint{1.3f+3.4f*swing,.45f*side,.78f*swing}*pull;
        else if(cat)l.knee.z+=1.55f*p.drag;
        float weight=front?(side>0?p.left:p.right):0;
        l.swat=weight>.001f;
        if(l.swat){
            // Trace one continuous arc in the existing shoulder frame.
            // Invert the camera projection for the final two coordinates.
            // Moving along screen-right preserves depth, so a side view
            // needs no body turn or translation to hit the same pixel.
            V tip=p.pawPoint({s,c});
            tip=tip+V{4.3f*c,-3.45f*s}*(side*p.pair());
            Joint landing{29.2f,0,3.4f};
            V correction=rot(tip-screen(landing),-p.roll);
            landing=landing+Joint{correction.x*s,correction.x*c,-correction.y/.948f};
            if(rearTap>0){
                // Invert the ground projection for a short, foreshortened
                // strike with the pad resting on the floor.
                V pivot{0,8.8f-air};
                V q=rot(tip-centre-pivot,-p.roll)+pivot;
                float depth=(q.y+air+.948f*3.42f-24.f)/.337f;
                landing=mix(landing,{q.x*s+depth*c,q.x*c-depth*s,3.42f},rearTap);
            }
            // Expose the wrist in front and rear views. In profile the
            // far arm reaches forward while the near arm bends towards us.
            float extend=sm(.68f,.995f,side*s);
            Joint raised{3.15f+25.7f*extend,side*(25.1f-8.7f*extend),34.6f+2.65f*extend};
            if(cat&&rearTap>0){
                // Keep the lifted pad just outside the shoulder in projection.
                // A diagonal view shortens the gap between wrist and cheek.
                float width=21.35f;
                if(wideFace(type))width+=3.95f*sm(.05f,.36f,-side*s);
                float dx=(-side*width-screen(raised).x)*rearTap;
                raised=raised+Joint{dx*s,dx*c,(3.6f-2.65f*side*s)*rearTap};
            }
            // In profile the distant wrist used to disappear behind the
            // cheek. Lift past its silhouette without turning the body.
            constexpr float aligned=.993f;
            float clear=sm(.08f,.57f,side*s)*sm(-.48f,.05f,c);
            if(clear>0){
                V target{std::clamp(head.x+side*(headRad+4.3f),-36.f,36.f),head.y+11.7f};
                V extra=rot(target-screen(raised),-p.roll)*clear;
                raised=raised+Joint{extra.x*s,extra.x*c,-extra.y/.948f};
                // A low cheek can project the raised wrist into the floor.
                // Keep enough height to cross the entire contact band only
                // after lateral alignment, with a soft knee at the limit.
                constexpr float minHeight=3.42f+2*Leg::touchTolerance/(1-aligned);
                raised.z=-join(-raised.z,-minHeight,3.f);
            }
            // A waking cat still has its cheek near the floor. Expose
            // just the rising wrist, never lengthen the downward stroke.
            if(cat&&kneel>0&&rearTap>0){
                V at=screen(raised);
                float expose=std::max(0.f,headRad+2.5f+side*(at.x-head.x));
                float dx=-side*std::min(12.f,expose)*rearTap*sm(.01f,.36f,kneel);
                raised=raised+Joint{dx*s,dx*c,0};
            }
            l.pad=l.pad+(raised-l.pad)*(p.lift*weight)+(landing-l.pad)*(p.reach*weight);
            // Lift between contact and home even if both are on the floor.
            l.pad.z+=rearTap*weight*14.f*p.reach*sat(1-p.lift-p.reach);
            if(p.reach*weight>.966f){
                // Finish the lateral travel just before ground contact and
                // lift vertically before withdrawing. At high refresh rates
                // the last airborne sample can already look flat.
                V v=rot(tip-screen(l.pad),-p.roll)*sm(.966f,aligned,p.reach*weight);
                l.pad=l.pad+Joint{v.x*s+v.y*c/.337f,v.x*c-v.y*s/.337f,0};
            }
            float flex=sm(.24f,.96f,p.reach)*weight;
            Joint elbow=mix(l.root,l.pad,.53f)+Joint{-1.5f*p.lift-3.9f*flex,
                                   side*(1.7f*p.lift+2.45f*flex),-2.5f*p.lift-.55f*flex};
            l.knee=mix(l.knee,elbow,p.paw*weight);
        }else if(front){
            l.pad.f-=1.65f*up;
            l.knee.z+=up*4.8f;
        }
        if(front){
            if(!l.swat&&p.scoop>0&&(!p.reachSide||side*p.reachSide>0)){
                // Extend only a paw already airborne. No new contact.
                float k=p.scoop*sm(.18f,3.6f,l.pad.z-3.42f+air)*(1-p.drag);
                scoopTravel=std::max(scoopTravel,k*V{6.35f*s,6.35f*.337f*c-1.47f*.948f}.len());
                l.pad.f+=k*6.35f;l.pad.z+=k*1.47f;
                l.knee.f+=k*3.65f;l.knee.z+=k*1.95f;
            }
            // The paste pat only moves the nearer wrist. It stays clear
            // of the real pointer, using the same projection as the note.
            bool nearWrist=side*s<-.06f||(std::abs(s)<=.06f&&side*c*key.side>0);
            if(nearWrist&&key.reach>0){
                V tip{key.side*(23.5f+3.9f*key.press),4.3f+12.15f*key.press};
                V v=(tip-screen(l.pad))*key.reach;
                l.pad=l.pad+Joint{v.x*s,v.x*c,-v.y/.948f};
                l.knee=mix(l.knee,mix(l.root,l.pad,.56f)+Joint{-1.f,side*1.25f,2.4f},key.reach);
            }
            if(key.spread>0){
                l.pad.s+=side*4.8f*key.spread;
                l.pad.f+=4.3f*key.spread;
                l.pad.z+=2.6f*key.spread;
                l.knee.s+=side*2.5f*key.spread;
            }
        }
        // On the back the distant pair reaches upward. The near pair
        // bends in over the chest, exposing the belly and tip of the tail.
        float raised=mix(front?0.f:1.f,sm(-.35f,.35f,side*s),sm(0,.57f,std::abs(s)));
        l.pad=mix(l.pad,{front?mix(13.3f,9.f,raised):mix(-6.2f,-10.8f,raised),side*6.3f,
                  mix(13.8f,32.5f,raised)+(front?-1.f:1.f)+1.35f*std::cos(t*12+side+(front?0:1.9f))},fall);
        l.knee=mix(l.knee,mix(l.root,l.pad,.5f)+Joint{1.4f*side,0,0},fall);
        l.pad=mix(l.pad,{front?4.f:1.f,side*3.65f,10.4f},tuck);
        l.knee=mix(l.knee,mix(l.root,l.pad,.5f),tuck);
        // Resolve the final contact in screen space, including offsets
        // from the shoulder, wrist, drag and optional body roll.
        const auto& pin=p.ground.contact[i];
        if(pin.shift.x!=0||pin.shift.y!=0||pin.rise!=0){
            V d=rot(pin.shift,-p.roll);
            Joint offset{d.x*s+d.y*c/.337f,d.x*c-d.y*s/.337f,pin.rise};
            l.pad=l.pad+offset;
            l.knee=l.knee+offset*.54f+Joint{front?-.48f*pin.rise:.57f*pin.rise,0,.21f*pin.rise};
        }
        l.depth=depth(l.root)+.09f*depth(l.pad)+weight*22*p.paw*(1-rearTap);
    }
    void solveTail(){
        float wag=std::sin(t*2.67f+.38f)+.54f*std::sin(t*4.1f);
        Joint a=pelvis+Joint{-6.45f,0,2.1f};
        float side=std::clamp(-2.2f*s,-1.f,1.f);
        Joint b=a+Joint{-8.65f,side*2.5f+.85f*wag,5.85f};
        Joint u=a+Joint{-14.8f-.92f*wag,side*6.9f+3.f*wag,16.5f+1.63f*wag};
        Joint d=a+Joint{-9.4f-3.1f*wag,4.2f*wag+side*4.9f,25.1f+2.2f*wag};
        // Keep the tail behind the shoulder when aligned with the camera.
        float curl=cat?std::sin(tau*t/2.f-.44f):0;
        float straightOn=sm(.74f,1.f,c);d.z-=9.f*straightOn;u.z-=4.7f*straightOn;
        if(cat){
            // The base travels with the pelvis. A softer tip follows the
            // turn a fraction later and traces an arc above the back.
            float turn=-p.bank*(1-tuck)*(1-fall);
            float beat=std::sin(tau*t/4.f+.36f);
            float drift=std::sin(tau*t/4.f-.38f);
            float front=sm(.45f,1.f,c);
            a=pelvis+Joint{-5.36f,0,2.32f};
            b=a+Joint{-7.42f,side*1.15f+beat+turn*.72f,5.14f};
            u=a+Joint{-14.71f-2.5f*beat,side*4.15f+3.19f*beat+turn*4.3f,26.34f+curl};
            d=a+Joint{-13.31f-2.29f*drift+1.36f*curl,side*2.58f+7.62f*drift+turn*8.8f,
                       42.32f-6.18f*front+(1.3f*beat-1.62f*curl)*(1-.34f*front)};
            // In a front view leave the gap between the ears open.
            d.s=mix(d.s,6.6f+2.16f*drift+1.14f*curl+turn*4.9f,front);
            u.s=mix(u.s,6.8f+beat*1.9f+turn*2.f,front);
            float curve=sm(.22f,.77f,c)*(1-sm(.81f,1.f,c));
            d.f+=10.6f*curve-1.43f*sm(.78f,.994f,std::abs(s));u.f+=7.85f*curve;
            d.z+=3.49f*curve-1.32f*sm(.81f,1.f,c);u.z+=2.41f*curve;
            d.s+=3.8f*s*curve;u.s+=2.45f*s*curve;
            // Do not project the tail past the ears when viewed from behind.
            float away=sm(.16f,.79f,-c);
            d.z-=8.28f*sm(.65f,1.f,-c);
            d.f+=7.6f*away;u.f+=5.6f*away;
            d.s-=3.3f*away*s;u.s-=2.4f*away*s;
            d.s+=2.6f*walk*std::sin(tau*p.phase-.6f);
            d.s+=p.ground.tail*walk;u.s+=p.ground.tail*walk*.62f;
            wag=beat+.44f*curl;
        }
        if(dog){
            float swing=std::sin(t*11.3f+std::sin(t*1.7f));
            b=a+Joint{-7,2*swing,4};
            u=a+Joint{-13,7*swing,11.8f};
            d=a+Joint{-17,10*swing,13.5f+4*swing};
            if(type==Pug){b=a+Joint{-14,0,8};u=a+Joint{-1.2f,2,21.2f};d=a+Joint{1,0,9.5f};}
        }
        float stride=std::sin(tau*p.phase-.4f);
        b=mix(b,a+Joint{-8,0,2},dash);
        u=mix(u,a+Joint{-17,3.5f*stride,5.25f+2.1f*stride},dash);
        d=mix(d,a+Joint{cat?-31.f:-27.f,5.5f*stride,8.84f+5.84f*stride},dash);
        if(cat){
            u=mix(u,a+Joint{-18,2*stride,4.61f+2.54f*stride},dash);
            // The stretched tail continues in the direction of the spine.
            b=mix(b,a+Joint{-2.85f,0,7.22f},stretch);
            u=mix(u,a+Joint{-3.83f,1.1f*wag,19.67f},stretch);
            d=mix(d,a+Joint{1.64f+1.18f*wag,2.02f*wag,23.82f+3.85f*p.drag},stretch);
        }
        // Counterbalance the paw with a small flick. The back and tail
        // keep their silhouette throughout the strike.
        d.z+=2.7f*smack-1.9f*up;u.z+=1.6f*smack-1.1f*up;
        d.f+=2.f*smack-1.2f*up;
        d.s-=5.8f*counterLean;u.s-=3.1f*counterLean;
        d.f+=1.15f*stretch;d.z+=3.3f*stretch;
        float counter=std::sin(tau*p.pullPhase-.58f)*pull;
        u.s-=counter*2.25f;d.s-=counter*3.7f;
        d.z+=1.32f*std::sin(2*tau*p.pullPhase-.94f)*pull;
        float floor=sat(idle+kneel+fall);
        a=mix(a,pelvis+Joint{-5.75f,0,0},floor);
        b=mix(b,a+Joint{-7.4f,1.8f*side,-8},floor);
        u=mix(u,{-22*bodyLong,side*8.3f,2.1f},floor);
        d=mix(d,{-25.f-2.2f*wag,side*(13.4f+5.8f*wag),2.6f},floor);
        b=mix(b,{-21.7f,side*2.35f,5.6f},kneel);
        u=mix(u,{-15.2f,side*16.6f,4.45f},kneel);
        d=mix(d,{3.15f+wag,side*11.2f,3.52f},kneel);
        if(cat){
            float e=1-2*sm(.015f,.39f,s);
            float floorDepth=std::abs(s);
            float rest=idle*(1-kneel);
            b=mix(b,{-18.46f,2.60f*e,2.28f},rest);
            u=mix(u,{-23.14f,9.12f*e,1.3f+2.05f*floorDepth},rest);
            d=mix(d,{-31.76f+2.16f*wag,e*(19.7f+3.16f*wag),2.09f+3.42f*floorDepth+1.65f*wag+2.83f*curl*curl},rest);
            // A visible loose coil on the near side, ending behind the jaw.
            b=mix(b,{-25.54f,8.8f*e,7.96f},kneel);
            u=mix(u,{-10.86f,14.48f*e,2.82f},kneel);
            d=mix(d,{6.47f+.72f*wag,9.56f*e,5.1f+1.94f*p.peek},kneel);
        }
        d=mix(d,{-37,side*4.25f,2.8f+.91f*wag},fall);
        b=mix(b,{-16,0,8},tuck);
        u=mix(u,{-2,0,8},tuck);
        d=mix(d,{6,0,16},tuck);
        if(wideFace(type)){
            // The long, round tail trails behind the hips. Keep its root
            // on the pelvis as the spine opens and the hind feet push.
            float free=(1-floor)*(1-tuck)*(1-stretch)*(1-dash);
            b=mix(b,a+Joint{-8.7f,side*3.3f,1.16f},free);
            u=mix(u,a+Joint{-17.4f,side*10.3f+2.9f*wag,3.2f+1.6f*curl},free);
            d=mix(d,a+Joint{-20.1f+1.63f*curl,side*15.6f+4.62f*wag,
                11.8f+3.66f*wag+1.35f*stride*walk},free);
            d.f+=2.15f*dash;
        }
        if(rab||ham){
            b=u=d=a+Joint{-3.8f,0,.6f};
        }
        for(int i=0;i<NT;i++){
            float k=float(i)/(NT-1),j=1-k;
            Joint q=a*(j*j*j)+b*(3*j*j*k)+u*(3*j*k*k)+d*(k*k*k);
            tail[i]=screen(q);
            tailR[i]=rab?4.75f:ham?2.6f:mix(type==Golden?4.85f:3.24f,
                type==Pug?2.12f:cat?1.33f:1.13f,k*k*.46f+.54f*k);
            if(wideFace(type)){
                tailR[i]=mix(1.78f,1.91f,sm(.58f,1,k));
                // Sweep to the side instead of rising between the ears
                // when the pointer travels straight up or down.
                float straight=sm(.49f,.99f,std::abs(c))*(1-kneel)*(1-tuck)*(1-fall);
                if(straight>0){
                    V base=screen(a);
                    V b1=base+V{7.5f,6.04f};
                    V b2=base+V{24.1f+1.3f*wag,12.54f-3.2f*walk};
                    V tip=base+V{27.9f+1.65f*wag,1.8f+3.12f*curl-3.5f*stride*walk};
                    tip.y-=4.85f*counterLean;
                    V arc=base*(j*j*j)+b1*(3*j*j*k)+b2*(3*j*k*k)+tip*(k*k*k);
                    tail[i]=mix(tail[i],arc,straight);
                }
                if(idle>0){
                    // One continuous ground-level curve. In the rear view
                    // the base comes out towards the viewer before bending.
                    float profile=s*s,back=sm(-.03f,.85f,-c)*(1-profile);
                    float flick=std::sin(t*2.43f)*.78f+.28f*std::sin(t*4.61f);
                    float dir=s>0?-1.f:1.f;
                    V root=mix(V{6.9f-7.75f*back,21.84f+.38f*back},V{dir*7.36f,21.4f},profile);
                    V one=mix(V{15.66f-10.94f*back,21.45f+4.09f*back},V{dir*12.1f,23.26f},profile);
                    V two=mix(V{20.45f-5.3f*back,21.18f+3.94f*back},V{dir*22.37f,22.8f},profile);
                    V end=mix(V{24.19f-1.09f*back,23.52f+.1f*back},V{dir*30.22f,22.73f},profile);
                    end.x+=.57f*flick;two.y+=.55f*flick;end.y+=flick;
                    V v=root*(j*j*j)+one*(3*j*j*k)+two*(3*j*k*k)+end*(k*k*k);
                    tail[i]=mix(tail[i],v,idle);
                }
            }
        }
    }
};
} // namespace ink
