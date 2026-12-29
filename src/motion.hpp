#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include "shortcuts.hpp"

namespace ink {
constexpr float pi=3.14159265358979323846f, tau=pi*2;
inline float sat(float t){return std::clamp(t,0.f,1.f);}
inline float mix(float a,float b,float k){return a+(b-a)*k;}
inline float sm(float a,float b,float x){
    float t=sat((x-a)/(b-a)); return t*t*(3-2*t);
}
inline float gate(float a,float b,float c,float d,float x){return sm(a,b,x)*(1-sm(c,d,x));}
inline float fract(float x){return x-std::floor(x);}
inline float angleDiff(float a,float b){return std::remainder(b-a,tau);}
inline float ease(float dt,float seconds){return -std::expm1(-dt/seconds);}
struct V {
    float x=0,y=0;
    V operator+(V v)const{return {x+v.x,y+v.y};}
    V operator-(V v)const{return {x-v.x,y-v.y};}
    V operator*(float t)const{return {x*t,y*t};}
    V operator/(float t)const{return {x/t,y/t};}
    float dot(V v)const{return x*v.x+y*v.y;}
    float len()const{return std::sqrt(x*x+y*y);}
};
inline V mix(V a,V b,float t){return a+(b-a)*t;}
inline V rot(V p,float a){float c=std::cos(a),s=std::sin(a);return {p.x*c-p.y*s,p.x*s+p.y*c};}
inline V forward(float yaw){return {std::sin(yaw),std::cos(yaw)};}
// One projection for the stop, the actual wrist and the click feedback.
// At a three-quarter angle the spine is foreshortened by the camera.
// Viewed from behind, the target is inside the silhouette, ahead of the hips.
inline float quarterView(float s,float c){return 4.f*s*s*c*c;}
inline V restingTip(V facing){
    float angle=quarterView(facing.x,facing.y);
    return {32.f*facing.x*(1-.334f*angle),
            24.1f+12.97f*facing.y-1.55f*angle*sm(0,.62f,-facing.y)};
}
inline float rearStrike(float cosine){return sm(.08f,.63f,-cosine);}

// Ground travel (in multiples of the configured pet size) per pair of
// hind steps. Both the contact solver and the distance clock use this value.
constexpr float pullStride=.55f,pullContact=.54f,gripLift=3.25f;
constexpr float walkStride=.52f,walkContact=.575f,runStride=1.16f,runContact=.31f;


// One cycle takes a paw from one landing to its next landing. All presets
// share a single distance clock, reach limit and ground contact solver.
constexpr int easyFollow=-3,quickFollow=-2,autoFollow=-1;
struct RunningGait {
    static constexpr float easyPace=6.30f,normalPace=9.60f;
    static constexpr float maxStride=2.25f,maxHz=5.60f;
    static constexpr float topPace=maxStride*maxHz;
    static float pace(int preference,float size){
        if(preference==easyFollow)return easyPace;
        if(preference==autoFollow)return normalPace;
        if(preference>0)return std::min(topPace,float(preference)/std::max(1.f,size));
        return topPace; // also covers old "unlimited" profiles
    }
    static float projection(V axis){return 1.f-.23f*axis.y*axis.y;}
    static float length(float pace){
        if(pace<=easyPace)return mix(.76f,1.50f,sat((pace-2.f)/(easyPace-2.f)));
        if(pace<=normalPace)return mix(1.50f,1.92f,(pace-easyPace)/(normalPace-easyPace));
        return mix(1.92f,maxStride,sat((pace-normalPace)/(topPace-normalPace)));
    }
    static float travelBudget(float pace,float dt,V heading,V path){
        float vertical=std::max(path.y*path.y,heading.y*heading.y);
        // Keep at least one displayed support interval even after a
        // scheduling stall. A dropped frame cannot buy a longer stride.
        float perFrame=.322f*(1-.23f*vertical);
        return std::min(dt*pace,perFrame)*(1-.23f*vertical);
    }
    static float touch(int i){return (i<2?.53f:.085f)-(i%2==0?.050f:-.050f);}
};

// The foot moves backwards at constant speed in stance. A cubic swing
// returns it to the next landing with matching velocity at both ends.
struct StepPath {
    float advance,lift;
    StepPath(float phase,float stride,float contact){
        float u=fract(phase);
        float q=sat((u-contact)/(1-contact));
        advance=56*stride*(.5f*contact-u+sm(0,1,q));
        float a=std::sin(pi*q);lift=a*a;
    }
};

enum Clip : int { Idle,Walk,Run,Sit,Loading,Lie,Sleep,Wake,Left,Right,Both,Dizzy,Purr,Stretch,Call,Roll,Drag,ClipCount };
constexpr float lengths[ClipCount]={4,.72f,.44f,4,3.2f,2.1f,3.6f,2.8f,.42f,.42f,.52f,3.6f,2.6f,2.8f,1.1f,.64f,2.8f};
constexpr int frames[ClipCount]={32,16,12,32,32,32,32,42,16,16,20,48,40,24,28,24,24};
constexpr const wchar_t* clipNames[ClipCount]={L"待机",L"走路",L"奔跑",L"坐下",L"加载",L"趴下",L"睡觉",L"醒来",L"左爪",L"右爪",L"双爪",L"晕倒",L"呼噜",L"伸懒腰",L"叫声",L"翻滚",L"拖拽"};
// These IDs are persisted. Never reuse ID 8 in an edition without the guest.
enum Pet : int {
    Ink=0,Tabby=1,Brown=2,Pug=3,Doxie=4,Golden=5,Hamster=6,Rabbit=7,
#ifndef INKPAW_ORIGINAL
    XiaoHei=8,
#endif
    PetCount
};
constexpr Pet defaultPet=Ink;
#ifdef INKPAW_ORIGINAL
constexpr bool originalEdition=true;
constexpr bool isGuestCat(int){return false;}
#else
constexpr bool originalEdition=false;
constexpr bool isGuestCat(int id){return id==XiaoHei;}
#endif
constexpr bool hasPetSounds=!originalEdition;
constexpr bool isCat(int pet){return pet==Ink||pet==Tabby||isGuestCat(pet);}
constexpr Pet petOrder[]={
    Ink,Tabby,
#ifndef INKPAW_ORIGINAL
    XiaoHei,
#endif
    Brown,Pug,Doxie,Golden,Hamster,Rabbit
};
constexpr const wchar_t* petNames[]={
    L"黑猫",L"橘猫",L"小棕狗",L"巴哥",L"腊肠犬",L"金毛",L"仓鼠",L"灰兔",
#ifndef INKPAW_ORIGINAL
    L"罗小黑",
#endif
};
constexpr Pet releasePet(int id){
    for(Pet pet:petOrder)if(id==pet)return pet;
    return defaultPet;
}
constexpr int catCount(){
    int count=0;
    for(Pet pet:petOrder)if(isCat(pet))++count;
    return count;
}
static_assert(std::size(petOrder)==PetCount);
static_assert(std::size(petNames)==PetCount);

// Blend from the actual point in the previous stroke on a quick double
// click or when a tap becomes a drag. No queue and no frame-zero reset.
struct Tap {
    static constexpr float blendTime=.072f;
    float left=0,right=0,lift=0,reach=0,hit=0,paw=0,rebound=0,wave=0,compression=0;
    static Tap sample(Clip clip,float u,float rear=0){
        Tap a;
        a.left=clip!=Right;a.right=clip!=Left;
        // The wrist starts at button-down. Lift and landing are weights
        // on a single path. Keep the impact accents behind the wrist.
        // Start with a small visible displacement even when the input
        // arrives in the very same tick as the render.
        float start=mix(.267f,.272f,rear),land=mix(.397f,.375f,rear);
        float rise=.025f+.975f*sat(u/.232f);
        float sweep=mix(rise*(1+rise*(1-rise)),.025f+.975f*sm(0,.197f,u),rear);
        a.lift=sweep*(1-sm(start,land,u));
        a.reach=gate(start,land,.551f,mix(.811f,.746f,rear),u);
        a.hit=gate(land,land+.031f,.488f,.652f,u);
        if(rear>0&&u>=land){
            a.wave=sat((u-land)/.54f);
            a.compression=a.reach*sm(0,.14f,a.wave);
        }
        a.paw=gate(0,.105f,.64f,.95f,u);
        a.rebound=gate(.525f,.68f,.726f,.96f,u);
        return a;
    }
    Tap toward(const Tap& b,float k)const{
        // Carry the previous landing through a repeat or a drag. Let its
        // ripple expand and fade; the neck follows its own blended pose.
        float ring=wave>0?mix(wave,1.f,k):b.wave*sm(.975f,1.f,k);
        return {mix(left,b.left,k),mix(right,b.right,k),
                mix(lift,b.lift,k),mix(reach,b.reach,k),mix(hit,b.hit,k),
                mix(paw,b.paw,k),mix(rebound,b.rebound,k),ring,mix(compression,b.compression,k)};
    }
    float pair()const{return std::min(left,right);}
};

// A close double click is two contacts, not a restart in the air. Keep
// the stroke being drawn and at most two short rebounds. New input can
// replace a future rebound but cannot build a backlog after the user stops.
struct TapSequence {
    static constexpr int recoveryMs=280;
    struct Frame { Tap pose{}; V target{}; };
    struct Beat {
        double begin=-100;
        Frame from{};
        V to{};
        bool quick=false;
    };
    std::array<Beat,3> beats{};
    int count=0;
    static constexpr float apex=.030f,landing=.061f;
    float dwell=.034f;
    static float contact(Clip clip,float rear){
        return mix(.397f,.375f,rear)*lengths[clip];
    }
    Frame frame(double t,Clip clip,float rear)const{
        if(!count)return {};
        int i=count-1;
        while(i>0&&t<beats[i].begin)--i;
        const Beat& b=beats[i];
        float age=std::max(0.f,float(t-b.begin));
        const Tap& start=b.from.pose;
        Tap pose;
        if(b.quick&&age<landing){
            Tap raised=Tap::sample(clip,.24f,rear);
            raised.lift=std::max(.385f,start.lift);
            raised.reach=1-raised.lift;
            pose=age<apex?start.toward(raised,sm(0,apex,age)):
                 raised.toward(Tap::sample(clip,.397f,rear),sm(apex,landing,age));
        }else{
            float u=(b.quick?.397f:0.f)+(age-(b.quick?landing:0.f))/lengths[clip];
            if(u>=1)return {{},b.to};
            pose=Tap::sample(clip,u,rear);
            if(!b.quick&&age<Tap::blendTime&&start.paw>.001f)
                pose=start.toward(pose,sm(0,Tap::blendTime,age));
        }
        pose.hit*=sm(.86f,.995f,pose.reach);
        // Change the active point only while the wrist is off the surface.
        float transfer=b.quick?sm(.010f,.048f,age):sm(.002f,Tap::blendTime,age);
        return {pose,start.paw>.001f?mix(b.from.target,b.to,transfer):b.to};
    }
    void start(double t,V target,Frame prior,bool quick=false){
        count=1;beats[0]={t,prior,target,quick};
    }
    void repeat(double t,V at,Clip clip,float rear){
        int i=0;
        while(i+1<count&&beats[i+1].begin<=t)++i;
        if(i){
            count-=i;
            for(int j=0;j<count;++j)beats[j]=beats[j+i];
        }
        Beat& prev=beats[count-1];
        // Leave a full display interval on the previous contact, even
        // on a 30 Hz desktop. Never stretch a stroke to cover a stall.
        double next=std::max(t,prev.begin+(prev.quick?landing:contact(clip,rear))+dwell);
        // A complete pair can arrive with identical timestamps. Reserve
        // room for the first landing even for the longer two-paw stroke.
        bool firstPair=count==1&&!prev.quick;
        if(count==int(beats.size())||(!firstPair&&next>t+.134)){
            if(prev.begin>t)prev.to=at;
            return;
        }
        Frame base=frame(next,clip,rear);
        beats[count++]={next,base,at,true};
    }
    void recoverPair(double now,double painted){
        // Both presses arrived during one stall. Start partway through
        // the lift, before either impact. Never replay a visible stroke,
        // lengthen a chain or change the time of the actual input.
        if(count!=2||beats[0].quick||beats[0].begin<=painted)return;
        double age=now-beats[0].begin;
        if(age<=.060||age>recoveryMs*.001)return;
        for(int i=0;i<2;++i)beats[i].begin+=age-.045;
    }
};

struct FootPlan {
    struct Sole {
        V local{}; // projected ground point relative to the rendered body
        float lift=0;
        bool planted=false;
    };
    std::array<Sole,4> feet{};
    // The final pass operates after all action and camera transforms.
    struct Constraint {
        V shift{};
        float rise=0;
        bool support=false;
    };
    std::array<Constraint,4> contact{};
    std::array<Sole,2> rear{};
    bool hauling=false,carefulPull=false;
    float pounce=0;
    float weight=0,bounce=1,lean=0,tail=0,flight=0,suspension=0,airWeight=1;
};

// Independent of the steering spring. The neck remembers the shoulder
// chosen on entry, even if the body crosses +/-pi while walking away.
struct RestGaze {
    float amount=0,heading=0;
    static float bearing(float yaw){
        float a=std::remainder(yaw,tau);
        return std::abs(a)>pi-.0001f?pi:a;
    }
};
struct GazeMotion {
    RestGaze pose{};
    float speed=0;
    bool moving()const{return (pose.amount>0&&pose.amount<1)||speed!=0;}
    void seed(RestGaze start){pose=start;speed=0;}
    RestGaze advance(float dt,float target,float yaw){
        if(pose.amount==target&&speed==0)return pose;
        if(pose.amount==0&&speed==0)pose.heading=RestGaze::bearing(yaw);
        // Exact critically damped step, preserving velocity if a tap or
        // a wake-up interrupts an incomplete head turn.
        const float k=target<pose.amount?13.25f:16.5f;
        float d=pose.amount-target,j=speed+k*d,decay=std::exp(-k*dt);
        pose.amount=sat(target+(d+j*dt)*decay);
        speed=(speed-k*j*dt)*decay;
        if(std::abs(pose.amount-target)<.00015f&&std::abs(speed)<.003f){
            pose.amount=target;speed=0;
        }
        return pose;
    }
};

// Time is in seconds. A pose can simultaneously be walking, turning, and waving a paw.
struct Pose : Tap {
    FootPlan ground{};
    RestGaze gaze{};
    KeyFrame keys{};
    float time=0,yaw=-.7f,look=0,bank=0,phase=0,step=0,run=0;
    float sit=0,down=0,sleep=0,stretch=0,load=0,drag=0,blink=0,yawn=0;
    // A dragged object can still be far ahead of the front paws.
    bool bounding=false,gripping=false,chasingGrip=false;
    float maxPace=RunningGait::normalPace;
    float pull=0,pullPhase=0,peek=0,settle=0;
    // Only the eyes and neck respond. Sleep timing, breathing and all
    // supports continue to use the unmodified resting posture.
    float notice=0;
    float eyeSleep()const{return sleep*(1-.78f*notice);}
    float chinLift()const{return mix(peek,.76f,notice);}
    V trail{}; // Cursor minus the chase point, in rig units.
    V lead{};float moving=0; // independent ground direction during fast turns
    // The wrist follows the pointer in the plane of the screen. A click
    // never supplies a ground direction to the steering controller.
    V aimOffset{},pressPoint{},gripOffset{};
    bool fixedPress=false,edgeTap=false;
    V pawPoint(V facing)const{return restingTip(facing)+aimOffset;}
    float attention=0,scoop=0,ear=0;
    int reachSide=0;
    float spin=0,fall=0,stars=0,purr=0,hearts=0;
    float meow=0,say=0,roll=0,ball=0,rumble=0;
    void strike(const Tap& tap){
        static_cast<Tap&>(*this)=tap;
        step*=1-paw;run*=1-paw;
        bank*=1-pair()*paw;
    }
    void aim(V at,V center,float size,V low={-100,-100},V high={100,100}){
        if(!left&&!right)return;
        if(fixedPress)at=pressPoint;
        V normal=restingTip(forward(yaw));
        V delta=(at-center)*(56.f/std::max(size,1.f))-normal;
        // The last pointer report can arrive with the press. Keep the
        // full eight-unit reach around the projected stop in every view.
        V point=normal;
        if(!edgeTap)point=point+delta*(8.f/std::max(8.f,delta.len()));
        // Only a constrained preview has edges inside that reach.
        point.x=std::clamp(point.x,std::min(0.f,low.x+14.f),std::max(0.f,high.x-14.f));
        point.y=std::clamp(point.y,0.f,std::max(0.f,high.y-14.f));
        aimOffset=point-normal;
    }
};
inline void action(Pose& p,Clip clip,float u,float dir=1) {
    u=sat(u);
    switch(clip){
    case Left:case Right:case Both:p.strike(Tap::sample(clip,u,rearStrike(std::cos(p.yaw))));break;
    case Dizzy:
        p.spin=dir*tau*2*sm(.015f,.515f,u);
        p.fall=gate(.48f,.59f,.821f,.963f,u);
        p.stars=gate(.505f,.563f,.81f,.897f,u);
        p.rumble=gate(.43f,.50f,.545f,.61f,u)*std::sin(96*u);
        p.phase+=u*3.4f;
        p.step=gate(.02f,.08f,.42f,.53f,u);
        p.run*=1-p.fall;
        break;
    case Purr:
        p.spin=dir*tau*sm(.104f,.85f,u);
        p.purr=gate(.012f,.125f,.85f,.99f,u);
        p.hearts=p.purr;
        p.rumble=p.purr*std::sin(145*u);
        p.phase+=u*3.8f;
        p.step=mix(p.step,.7f,p.purr);
        break;
    case Call:
        p.say=gate(.01f,.149f,.776f,.94f,u);
        p.meow=gate(.04f,.18f,.65f,.905f,u)*(.89f+.11f*std::sin(16*u));
        break;
    case Roll:
        p.ball=gate(0,.18f,.82f,1,u);
        p.roll=dir*tau*(.38f*u+.62f*sm(.02f,.98f,u));
        break;
    case Wake:
        // Look up before unfolding the back, then sink onto the front paws.
        p.down=1-sm(.215f,.412f,u);
        p.sleep=1-sm(.015f,.122f,u);
        p.peek=gate(.054f,.164f,.228f,.395f,u);
        p.stretch=gate(.312f,.497f,.637f,.856f,u);
        p.blink=std::max(p.blink,gate(.404f,.49f,.63f,.75f,u));
        break;
    case Stretch:p.stretch=gate(0,.256f,.725f,1,u);break;
    default:break;
    }
}
inline void lieDown(Pose& p,float u,bool sitting){
    // The hindquarters drop first. The front legs support the chest
    // until the chin settles, the tail curls around, and the eyes close.
    p.sit=(sitting?1.f:sm(.054f,.26f,u))*(1-sm(.49f,.805f,u));
    p.down=sm(.406f,.792f,u);
    p.settle=gate(.44f,.735f,.794f,.912f,u);
    p.sleep=sm(.728f,.932f,u);
    p.blink=std::max(p.blink,gate(.253f,.288f,.30f,.35f,u));
}
inline void naturalBlink(Pose& p){
    float cycle=fract(p.time/4.f);
    p.blink=std::max(p.blink,gate(.52f,.537f,.544f,.568f,cycle));
}
inline Pose sample(Clip clip,float seconds,float yaw=-.67f){
    Pose p;p.time=seconds;p.yaw=yaw;p.phase=seconds/lengths[clip];
    float u=fract(p.phase);
    switch(clip){
    case Walk:p.step=1;break;
    case Run:p.step=p.run=1;break;
    case Sit:
        p.sit=1;
        p.gaze.amount=gate(.018f,.235f,.81f,.999f,u);
        break;
    case Loading:p.sit=p.load=1;break;
    case Lie:lieDown(p,u,false);p.gaze.amount=sm(.09f,.47f,u);break;
    case Sleep:p.down=p.sleep=p.gaze.amount=1;break;
    case Wake:action(p,Wake,u);p.gaze.amount=1-sm(.17f,.43f,u);break;
    case Drag:p.gripping=true;p.drag=p.stretch=p.pull=1;p.pullPhase=fract(p.phase*4);break;
    case Roll:p.ball=1;p.roll=(std::sin(yaw)<0?-1:1)*tau*u;break;
    case Stretch:p.stretch=.932f-.068f*std::cos(tau*u);break;
    case Idle:p.look=.13f*std::sin(tau*u);break;
    default:action(p,clip,u);break;
    }
    p.gaze.heading=RestGaze::bearing(yaw);
    naturalBlink(p);
    return p;
}

struct SleepLook {
    double last=-100;
    float level=0;
    static float interest(Shortcut action){return action==Shortcut::Find?1.f:.78f;}
    bool apply(Pose& p,double t,const ShortcutPlayer& keys,bool enabled){
        float age=float(keys.age(t));
        float dt=std::clamp(float(t-last),0.f,.05f);last=t;
        bool listen=enabled&&keys.active(t)&&age<.60f&&p.sleep>.01f&&p.down>.84f;
        if(!listen&&!level)return false;
        float target=listen?interest(keys.action)*(1-sm(.46f,.60f,age)):0.f;
        if(listen)dt=std::min(dt,age);
        level=mix(level,target,ease(dt,level<target?.055f:.076f));
        if(level<.0005f)level=0;
        p.notice=level*p.sleep*p.down;
        return level>0;
    }
};

inline Pose previewShortcut(Shortcut key,float seconds,float yaw=-1.06f,bool doze=false){
    // A quiet seated loop leaves room to see each individual reaction.
    Pose p=sample(Sit,1.44f+.19f*std::sin(seconds*tau/ShortcutPlayer::loop),yaw);
    if(doze){
        p=sample(Sleep,seconds,yaw);
        p.notice=SleepLook::interest(key)*gate(0,.15f,.46f,.80f,seconds);
    }
    p.keys.current=ShortcutPlayer::sample(key,seconds,std::sin(yaw)<-.16f?-1.f:1.f);
    return p;
}

// A shake needs reversals over real distances. Tiny tremors and a rapid straight sweep do not count.
struct Shake {
    struct Turn{double time=-100;float span=0;};
    std::array<Turn,9> turns{};
    int next=0;
    V origin{},tip{},axis{};
    double last=-100;
    void reset(){*this=Shake{};}
    int update(double t,V at,float scale){
        if(t-last>.215){origin=tip=at;axis={};last=t;return 0;}
        last=t;
        V travel=(at-origin)/scale;
        if(axis.dot(axis)<.5f){
            if(travel.len()>13){axis=travel/travel.len();tip=at;}
            return 0;
        }
        float projection=(at-tip).dot(axis)/scale;
        if(projection>=0){tip=at;return 0;}
        if(projection>-9)return 0;
        float span=(tip-origin).len()/scale;
        if(span>34.5f)turns[next++%turns.size()]={t,std::min(330.f,span)};
        origin=tip;
        V delta=at-origin;
        axis=delta/std::max(.01f,delta.len());
        tip=at;
        int n=0;float sum=0;
        for(auto& turn:turns)if(t-turn.time<.78){n++;sum+=turn.span;}
        if((n>=4&&sum>=465)||(n>=6&&sum>=325))return 2;
        // Require four distinct sweeps, not tiny aim corrections.
        return n>=4 && sum>137 ? 1:0;
    }
};

// The dot and gesture recognizer always use the raw mouse. This state belongs
// only to the pet. Work in logical pixels so changing DPI or frame rate does
// not change how far the user must move to initiate a turn.
struct Steering {
    V anchor{},drift{},velocity{};
    V guide{},smoothed{},courseVelocity{},stepStart{},stepAxis{};
    float straightTime=0,sinceStep=0;
    float desired=-.68f,angularSpeed=0,tempo=1;
    V confirmed{};
    bool engaged=false,planted=true;
    void reset(V at,float yaw){
        *this=Steering{};anchor=at;restartCourse(at);desired=yaw;
    }
    // The pointer position and the turn have different baselines. Only
    // travel outside this radius can change sides or pull the pet around
    // the pointer. Tiny out-and-back strokes cancel in both directions.
    void restartCourse(V at){
        guide=stepStart=smoothed=at;courseVelocity=stepAxis={};
        straightTime=sinceStep=0;engaged=false;
    }
    // Slow travel must actually progress in one direction. A biased
    // oscillation can have a nonzero mean indefinitely. Check successive
    // small displacements of the position filter instead of that mean.
    bool steady(V point,float scale,float dt){
        sinceStep+=dt;
        V d=(point-stepStart)/scale;
        float length=d.len();
        if(length>=2.35f){
            V dir=d/length;
            // A sharp corner starts a new stroke. Do not borrow distance
            // from the preceding straight segment for a sideways twitch.
            if(engaged&&dir.dot(forward(desired))<.58f){
                guide=smoothed=stepStart;
                engaged=false;straightTime=0;
            }else if(sinceStep>.62f||dir.dot(stepAxis)<.58f)straightTime=0;
            else straightTime=std::min(2.f,straightTime+sinceStep);
            stepAxis=dir;stepStart=point;sinceStep=0;
        }
        return straightTime>=1.06f&&sinceStep<.52f;
    }
    void followCourse(V at,V delta,float scale,float dt,float unit,bool drag){
        // Small quick strokes need direction as well as distance. Cap
        // this lag spatially so a real sweep still responds immediately.
        smoothed=mix(smoothed,at,ease(dt,drag?.065f:.107f));
        V lag=(at-smoothed)/scale;
        float lagLength=lag.len();
        float maxLag=drag?7.f:12.f;
        if(lagLength>maxLag)smoothed=at-lag*(maxLag*scale/lagLength);
        bool steadyPath=steady(anchor,scale,dt);
        V chord=(smoothed-guide)/scale;
        float span=chord.len();
        V progress{},axis=chord/std::max(span,.001f);
        bool slow=steadyPath&&span>=14.f&&axis.dot(stepAxis)>.73f;
        if(span>1.f&&delta.dot(chord)>.00001f){
            float radius=std::clamp(.13f*unit+12.f,21.f,28.f);
            radius=drag?std::clamp(radius*.86f,18.f,21.f):radius*mix(1.f,1.f/tempo,.36f);
            float bend=sm(.038f,.29f,1-axis.dot(forward(desired)));
            float limit=engaged?radius:mix(radius,drag?26.f:34.f,bend);
            if(span>=limit||slow){
                float target=std::atan2(axis.x,axis.y);
                confirmed=axis;
                if(!engaged||std::abs(angleDiff(desired,target))>.029f)desired=target;
                engaged=true;
                if(span>radius){
                    progress=axis*std::min(span-radius,delta.len());
                    guide=smoothed-axis*(radius*scale);
                }
            }
        }
        // Follow uses the same confirmed motion for its look-ahead. Raw
        // velocity would still swap sides even with a fixed body heading.
        courseVelocity=mix(courseVelocity,progress/dt,ease(dt,.041f));
    }
    // Once stopped, center the quiet zone on the resting mouse instead of
    // leaving it on the leading edge. Transfer the offset into the decaying
    // lag so the world position stays continuous on the transition.
    void plant(V point,float dpi){
        drift=drift+(point-anchor)/dpi;
        anchor=point;velocity={};
        // Clear the old course when a walk ends. Keep uncommitted slow
        // steps across pauses so repeated one-pixel movement accumulates.
        if(engaged)restartCourse(point);
        planted=true;
    }
    // Spatial hysteresis rejects hand tremor without discarding a sequence of
    // one-pixel movements. A trailing guide gives direction over a real
    // baseline instead of the angle of the most recent mouse report.
    V observe(V at,float scale,float dt,float unit,bool held,bool drag,bool precise,bool moved){
        V diff=(at-anchor)/scale;
        float dist=diff.len();
        // A fast response must not turn three pixels of hand tremor into a step.
        float zone=held?0.f:std::max(3.45f,std::clamp(unit*.045f,3.45f,4.5f)/tempo);
        V delta{};
        // Until the drag threshold is crossed, small button-induced
        // tremors belong to the wrist, never to the whole animal.
        if(dist>zone&&(!held||drag)){
            delta=diff*(1-zone/dist);
            anchor=at-(diff-delta)*scale;
        }
        if(held&&!drag)restartCourse(at);
        // Reconstructing a fractional deadband at a large desktop coordinate
        // can leave a tiny positive residual. Let the filters coast, but only
        // a new pointer position can confirm a change of course.
        else followCourse(at,moved?delta:V{},scale,dt,unit,drag);
        // Speed-controlled low-pass, following the 1 Euro filter principle.
        // A shared cutoff for x and y preserves diagonal trajectories.
        velocity=mix(velocity,delta/dt,ease(dt,.041f));
        float cutoff=std::clamp(1.82f+.0115f*velocity.len(),1.82f,7.8f);
        float tauPos=held?.012f:precise?.026f:1.f/(tau*cutoff*tempo);
        float a=ease(dt,tauPos);
        // Exact integral for a target moving linearly over this interval.
        V old=drift;
        drift=drift*(1-a)+delta*(tauPos*a/dt);
        float bound=unit*(drag?.09f:precise?.27f:held?.48f:2.25f);
        float length=drift.len();
        if(length>bound)drift=drift*(bound/length);
        if(length<.009f)drift={};
        return delta+old-drift;
    }
    float turn(float angle,float dt,float speed,bool drag,float urgency=0,bool natural=false){
        // Exact critical damping; take the short arc, keeping a consistent
        // direction when a reversal straddles -pi/+pi for several frames.
        float d=angleDiff(angle,desired);
        if(std::abs(d)>pi-.12f){
            float sign=std::abs(angularSpeed)>1.f?angularSpeed:-angle;
            if(d*sign<0)d-=std::copysign(tau,d);
        }
        float fast=std::max(urgency,sm(32,435,speed));
        float k=drag?mix(17.f,25.f,fast):mix(17.f,35.f,fast)*tempo;
        float cap=drag?mix(8.2f,11.4f,fast):mix(8.2f,16.2f,fast)*tempo;
        // For a distant destination, turn into the first bound while
        // horizontal speed is still ramping up. Fine motion uses 1x.
        k*=1+.44f*urgency;
        cap=std::min(cap*(1+.47f*urgency),natural?12.f:24.f);
        float decay=std::exp(-k*dt);
        float j=angularSpeed-k*d;
        float step=d+(j*dt-d)*decay;
        angularSpeed=std::clamp((angularSpeed-k*j*dt)*decay,-cap,cap);
        step=std::clamp(step,-cap*dt,cap*dt);
        if(std::abs(d)<.001f&&std::abs(angularSpeed)<.025f){step=d;angularSpeed=0;}
        return std::remainder(angle+step,tau);
    }
};

// The pointer keeps its original speed. The rendered body is constrained
// by one travel budget even during a long sweep, a drag or a reversal.
struct Pursuit {
    int limit=0;
    // Last presented landing area, in physical desktop coordinates.
    V tip{};
    bool validTip=false,edgeDock=false;
    // Last visible frame, after final projection and contact correction.
    double tipTime=-100;
    unsigned support=0;
    float scoopTravel=0;
    float rise=0,bodySize=0,pace=RunningGait::normalPace;
    bool ready=false,behind=false;
    V center{},target{},velocity{},targetVelocity{};
    void reset(){*this=Pursuit{};}
    void choose(int preference,float sit,float size){
        bodySize=size;pace=RunningGait::pace(preference,size);
        limit=int(std::ceil(size*pace));rise=sit;
    }
    V place(V goal,float dt,float dpi,const Pose& pose,bool puttingDown=false){
        V old=center,delta=goal-center;
        float d=delta.len();
        bool grip=pose.gripping;
        // Integer pointer reports can legitimately alternate with repeated
        // coordinates on fast displays. Estimate the object's travel across
        // several frames before applying the braking distance.
        if(!grip||!ready||dt<=0)targetVelocity={};
        else targetVelocity=mix(targetVelocity,(goal-target)/dt,ease(dt,.026f));
        if(!ready||d<.00001f){
            center=target=goal;ready=true;behind=false;velocity={};
            return center;
        }
        V dir=delta/d,shoulders=forward(pose.yaw);
        float scale=bodySize*dpi;
        float cruise=scale*RunningGait::travelBudget(pace,dt,shoulders,dir)/dt;
        float cap=cruise;
        // An interrupted impact must release its load before a long
        // pull can accelerate the shoulders into a new stride.
        if(grip&&pose.paw>0)cap*=1-sm(.02f,.985f,pose.paw);
        // If every available paw is still loaded, there is no free foot
        // to land ahead of a long frame. Budget a quarter stride for this
        // push-off in the ground plane, including camera foreshortening.
        if(support==15u||(pose.drag>.01f&&(support&12u)==12u)){
            float ground=std::sqrt(dir.x*dir.x+dir.y*dir.y/(.337f*.337f));
            cap=std::min(cap,.25f*scale/(ground*dt));
        }
        if(!grip||pose.chasingGrip){
            float facing=shoulders.dot(dir);
            float turning=sm(.26f,.90f,d/scale)*(1-sm(.18f,.955f,facing));
            // Wait for the haunches or a striking paw to come up. Hold a
            // stationary spin and roll in place until the feet return.
            float hold=std::max({sm(.01f,.11f,pose.down),sm(.07f,.19f,pose.sit),
                sm(.01f,.075f,pose.stretch),sm(.01f,.14f,pose.fall),
                sm(0,.985f,pose.paw),sm(0,.11f,pose.ball),sm(0,.12f,pose.purr)});
            cap*=1-.94f*turning;
            // Backing up or sidestepping to a dock is a short walk. Allow
            // a full bound only after the shoulders face the route again.
            float across=1-sm(.1f,.8f,facing);
            float pivot=scale*mix(.95f,2.25f,sm(-.65f,.33f,facing));
            cap=std::min(cap,mix(cruise,std::min(cruise,pivot),across));
            if(!grip&&d>.002f*scale)cap*=1-hold;
            // A released object is almost underneath the chest. Walk
            // back to the resting position without launching a gallop.
            if(puttingDown)cap=std::min(cap,scale*mix(1.49f,pace,sm(.68f,1.45f,d/scale)));
        }
        float advance=d;
        V nextVelocity=delta/dt;
        if(grip&&(!behind||d<=1.5f*dpi||(d<=cap*dt&&(goal-target).dot(dir)>=d-.001f*dpi))){
            // The wrists can ride a moving object, but only while the hind
            // paws can propel the body. Run after a faster object.
            advance=std::min(d,cap*dt);
            nextVelocity=dir*(advance/dt);
        }else if(behind||d>std::min(cap,scale*1.8f)*dt){
            if(!behind)dt=std::min(dt,1.f/30.f);
            float speed=std::clamp(velocity.dot(dir),0.f,cap);
            float acceleration=cruise/(.131f+.065f*rise);
            float ramp=std::min(dt,(cap-speed)/acceleration);
            float travel=(speed+.5f*acceleration*ramp)*ramp+cap*(dt-ramp);
            float feed=std::clamp((goal-target).dot(dir),0.f,d);
            if(grip)feed=std::max(feed,std::min(d,targetVelocity.dot(dir)*dt));
            float brake=cruise/(grip?.146f:.169f);
            float stop=std::sqrt(2*std::max(0.f,d-feed)/brake);
            float step=std::min(dt,stop);
            float closing=feed+brake*step*(stop-.5f*step);
            advance=std::min(travel,closing);
            if(d<=cap*dt&&d-advance<.025f*dpi)advance=d;
            if(advance<d)nextVelocity=dir*(travel<=closing?
                    std::min(cap,speed+acceleration*ramp):advance/dt);
        }
        behind=d-advance>.00001f;
        center=behind?old+dir*advance:goal;
        target=goal;velocity=nextVelocity;
        return center;
    }
};

struct Motion {
    Steering steer;
    GazeMotion gaze;
    V prev{},vel{},pressAt{},gap{},hindAnchor{},shakeAnchor{};
    double t0=0,lastMove=0,lastInput=0,lastSample=-100,clicked=-100,called=-100,woken=-100;
    double rolled=-100,shaken=-100,cool=-100,lastScroll=-100,gentleDue=-100;
    double forcedAt=-100,loadAt=-100;
    float angle=-.68f,bank=0,step=0,run=0,stride=0,sit=0,drag=0,loading=0;
    float pullPhase=0,pullStrength=0,pendingSteps=0,hindSpeed=0;
    double hindMove=-100;
    struct RestPosture {
        float down=0,sleep=0,sit=0,settle=0,peek=0;
        void remember(const Pose& p){*this={p.down,p.sleep,p.sit,p.settle,p.peek};}
    } previousRest,wakeFrom;
    double rising=-100;
    static constexpr float riseTime=.158f;
    float awakenTravel=0,wakeBoost=0,wakePace=0;
    bool precise=false,wasBusy=false;
    enum Response { Strike, InStride, Distant };
    Response clickResponse=Strike;
    bool newPress=false,edgeTap=false,deferFrameDrag=false;
    bool finishingStep=false,withinReach=false;
    double joined=-100;
    V clickedAt{};
    float wheelTravel=0,earStrength=0;
    double earAt=-100,scrollInput=-100;
    bool wheelPlayed=false,allowRoll=true;
    float visibleRoll=0,visibleTuck=0,cutAngle=0,cutTuck=0,unrollTime=0;
    double unrollAt=-100;
    float distance=0,rollDir=1,nextDir=1,turnDir=1,lastSpin=0,shakeRadius=0,rest=12.f;
    int response=1;
    int buttons=0;
    bool queued=false,rollingThrough=false,initialized=false,wantSound=false,isDrag=false,allowShake=true,wasDown=false;
    Clip strike=Left,shakeClip=Purr,forced=Idle,sound=Call;
    TapSequence taps;
    TapSequence::Frame visibleTap{},released{};
    double cancelAt=-100;
    float pressScale=1;
    Shake gesture;
    void resetAim(V point){
        steer.reset(point,angle);prev=point;vel=gap={};
    }
    void start(double t,V point,float facing=-.68f){
        *this=Motion{};angle=facing;resetAim(point);t0=lastInput=lastMove=t;initialized=true;
    }
    // The cursor path owns the heading. An action can stop a turn already
    // in progress, but does not set a camera-facing target of its own.
    void holdHeading(){
        steer.desired=angle;steer.angularSpeed=0;
        steer.confirmed={};
        steer.restartCourse(steer.anchor);
    }
    float facingNow()const{return std::remainder(angle+lastSpin,tau);}
    void interruptSpin(){
        // A tap or wheel event interrupting a spin must start on the
        // just-displayed side of the animal, even between refreshes.
        angle=facingNow();lastSpin=0;
        shaken=forcedAt=gentleDue=-100;shakeRadius=0;
        holdHeading();
    }
    void resume(double t,V point){start(t,point,facingNow());}
    void beginWake(double t){
        woken=t;wakeFrom=previousRest;
        awakenTravel=wakeBoost=wakePace=0;
    }
    void active(double t){
        if(wasDown&&!performing(t))beginWake(t);
        wasDown=false;lastInput=t;
    }
    void quickWake(double t){
        // A tap or a roll starts immediately. Uncurl underneath it, from
        // the last displayed pose, with no second wind-up on a double tap.
        if(previousRest.down>0&&t-rising>=riseTime){
            rising=t;wakeFrom=previousRest;
        }
        woken=-100;
    }
    TapSequence::Frame tapFrame(double t)const{
        if(t-cancelAt<Tap::blendTime){
            Tap pose=released.pose.toward({},sm(0,Tap::blendTime,float(t-cancelAt)));
            pose.hit*=sm(.86f,.995f,pose.reach);
            return {pose,released.target};
        }
        if(clickResponse!=Strike)return {};
        double sample=t;
        if(joined>=0){
            // Catch up during the lift only. A sped-up downswing can
            // cross a third of the body between two high-refresh frames.
            double age=t-joined;
            sample=joined+std::min(age*1.49,age+.235*lengths[strike]*(1-1/1.49));
        }
        return taps.frame(sample,strike,rearStrike(std::cos(angle)));
    }
    void releaseTap(double t){
        // A stalled frame can span an entire click, or even the second
        // press. Unwind the last visible pose at its own screen position.
        if(clicked<0)return;
        released=visibleTap;cancelAt=t;
        clicked=joined=-100;taps.count=0;
        finishingStep=newPress=false;
    }
    bool releaseMoved(V at)const{
        return (at-pressAt).len()>=5.f*pressScale;
    }
    void checkDrag(double t,V at){
        distance=std::max(distance,(at-pressAt).len()/pressScale);
        if(!isDrag&&distance>=5){
            releaseTap(t);
            isDrag=true;
        }
    }
    void releaseRoll(double t){
        // Preserve the last displayed pose, including when a raw event
        // lands between two frames. Return by the shorter arc. The paw
        // still starts its stroke now and reaches the ground after release.
        if(t-rolled<lengths[Roll]&&(visibleTuck>0||visibleRoll!=0)){
            cutAngle=std::remainder(visibleRoll,tau);
            cutTuck=visibleTuck;
            unrollAt=t;
            unrollTime=.069f+.077f*std::abs(cutAngle)/pi;
        }
        rolled=-100;queued=rollingThrough=false;
    }
    void button(double t,int bit,bool held,V at,float dpi=1){
        if(held){
            if(buttons&bit)return;
            // With a second button, the same input packet can also be
            // the first evidence of a drag. Hand off the *visible* paw
            // before replacing the target with a two-paw stroke.
            if(buttons)checkDrag(t,at);
            if(!buttons){
                pressScale=dpi;
                pressAt=hindAnchor=at;distance=hindSpeed=0;isDrag=false;pendingSteps=0;hindMove=-100;
                if(lastSpin!=0||t-shaken<lengths[shakeClip]||performing(t))interruptSpin();
            }
            buttons|=bit;
            active(t);
            if(!isDrag){
                TapSequence::Frame prior=tapFrame(t);
                Clip next=(buttons&4)||(buttons&3)==3?Both:((buttons&1)?Left:Right);
                bool repeat=next==strike&&t-clicked<.27&&prior.pose.paw>.02f;
                // A second complete press before the first paint still
                // counts, even when timestamp resolution hides its gap.
                bool waiting=newPress&&next==strike&&t-clicked<.27;
                bool close=(repeat||waiting)&&buttons==bit&&joined<0&&taps.count&&
                           (at-clickedAt).len()<=3.f*dpi+.51f;
                if(close)taps.repeat(t,at,strike,rearStrike(std::cos(angle)));
                else taps.start(t,at,prior,repeat&&prior.pose.lift<.55f);
                cancelAt=joined=-100;finishingStep=withinReach=false;
                strike=next;
                clicked=t;clickedAt=at;newPress=true;
            }
            releaseRoll(t);quickWake(t);
            gesture.reset();gentleDue=-100;
        }else{
            if(!(buttons&bit))return;
            // Button-up can arrive before we ever saw the drag in update().
            if(!isDrag)checkDrag(t,at);
            buttons&=~bit;
            if(!buttons){
                if(isDrag){clicked=joined=-100;finishingStep=false;holdHeading();}
                isDrag=false;lastInput=t;
            }
        }
    }
    // A high-resolution wheel can report a single detent as dozens of
    // small impulses. A burst owns one roll, even while inertia continues.
    void scroll(double t,float delta,bool quiet=false){
        if(!delta||isDrag||buttons)return;
        finishingStep=false;
        bool fresh=t-scrollInput>.24;
        if(fresh){wheelTravel=0;wheelPlayed=false;}
        if(delta*wheelTravel<0)wheelTravel=0;
        wheelTravel=std::clamp(wheelTravel+delta,-120.f,120.f);
        scrollInput=t;
        if(fresh||t-earAt>.47){
            earAt=t;
            earStrength=std::copysign(.40f+.60f*sm(1.f,120.f,std::abs(delta)),delta);
        }
        if(quiet||!allowRoll){wheelPlayed=true;return;}
        if(wheelPlayed||std::abs(wheelTravel)<119.99f)return;
        wheelPlayed=true;
        if(t-clicked<.29||t-unrollAt<unrollTime||(t-lastMove<.08&&step>.28f))return;
        if(t-rolled>=lengths[Roll])interruptSpin();
        active(t);
        nextDir=delta>0?-1.f:1.f;
        if(t-rolled>=lengths[Roll]){
            rollingThrough=queued&&t-lastScroll<.455&&t-rolled<lengths[Roll]+.07;
            rollDir=nextDir;rolled=t;queued=false;
        }
        else if(t-lastScroll>.045||t-rolled>.34)queued=true;
        lastScroll=t;quickWake(t);
    }
    void voice(double t){
        finishingStep=false;
        if(t-called>.6){holdHeading();called=t;wantSound=true;sound=Call;active(t);}
    }
    void trigger(double t,Clip c){
        finishingStep=false;
        interruptSpin();
        forced=c;forcedAt=t;active(t);woken=-100;
        if(c==Call||c==Purr){sound=c;wantSound=true;}
    }
    void shake(double t,Clip c){
        finishingStep=false;
        interruptSpin();
        shakeClip=c;shaken=t;cool=t+lengths[c]+.43;
        // Do not interpret the remaining oscillations of this gesture as
        // alternating walking directions. A new path can leave the gesture.
        shakeAnchor=prev;shakeRadius=26;
        for(const auto& turn:gesture.turns)if(t-turn.time<.78)
            shakeRadius=std::max(shakeRadius,turn.span*1.1f+12);
        gesture.reset();turnDir=angle>0?1.f:-1.f;
        active(t);
        if(c==Purr){sound=c;wantSound=true;turnDir=-turnDir;}
        releaseRoll(t);quickWake(t);
    }
    bool performing(double t)const{return t-forcedAt<lengths[forced];}
    bool lively(double t)const{
        return t-earAt<.32||t-lastSample<.125||t-lastMove<.38||t-lastInput<.58||t-called<1.1||t-woken<2.8||
               t-rolled<.66||t-shaken<lengths[shakeClip]||t-clicked<.56||buttons||
               gap.dot(gap)>.17f||step>.015f||std::abs(steer.angularSpeed)>.05f||
               (t-lastInput>1.07&&t-lastInput<1.97)||
               gaze.moving()||loading>.01f||performing(t)||(rest>0&&t-lastInput>rest&&t-lastInput<rest+2.2);
    }
    Pose update(double t,V at,float scale=1,bool busy=false,float petSize=68,const Pursuit& chase={}){
        if(!initialized)start(t,at);
        if(busy&&!wasBusy)holdHeading();
        wasBusy=busy;
        if(newPress)taps.recoverPair(t,t0);
        float dt=std::clamp(float(t-t0),.00001f,.08f);t0=t;
        taps.dwell=std::clamp(dt*1.04f,.018f,.036f);
        V priorPoint=prev,delta=(at-priorPoint)/scale;prev=at;
        float d=delta.len();
        const float unit=std::max(30.f,petSize);
        if(newPress){
            // Immediate feedback comes from the last visible pose, even
            // when press and release both arrive between display frames.
            newPress=false;clickResponse=Strike;edgeTap=false;
            if(chase.validTip){
                float gap=(clickedAt-chase.tip).len()/scale;
                float moving=std::max(0.f,chase.velocity.dot((clickedAt-chase.tip)/
                    std::max(1.f,gap*scale))/scale);
                float nearRange=unit*.115f+1.f;
                if(gap>nearRange){
                    edgeTap=chase.edgeDock&&(clickedAt-priorPoint).len()<=nearRange*scale;
                    if(!edgeTap)clickResponse=gap<unit*.49f+.112f*moving?InStride:Distant;
                    // Only a real approach already in progress may finish
                    // a short strike. A pointer warp is never a queued tap.
                    finishingStep=clickResponse==InStride&&strike!=Both&&gap<unit*.74f&&
                                  moving>unit*.12f&&t-lastSample<.13&&drag<.01f&&!busy;
                }
            }
            if(clickResponse==Strike){holdHeading();steer.restartCourse(clickedAt);}
            else if(visibleTap.pose.paw>0||visibleTap.pose.reach>0||visibleTap.pose.lift>0){
                // A new, distant click gets its own pointer feedback now.
                // The old wrist still has to come home from its last pose.
                released=visibleTap;cancelAt=t;taps.count=0;
            }
        }else if(finishingStep){
            double age=t-clicked;
            float miss=(chase.tip-clickedAt).len()/scale;
            float radius=std::min(unit*.115f+1.f,unit*.137f);
            // Briefly retain an arrival while a hind paw is touching
            // down. A completed scoop must never turn into a second hit.
            if(chase.tipTime>=clicked&&chase.tipTime-clicked<=.0901&&miss<=radius)
                withinReach=true;
            if(age>.142||isDrag||busy||!chase.validTip||chase.scoopTravel>1.10f||
               (at-clickedAt).len()>2.25f*scale||(!withinReach&&chase.tipTime-clicked>.0901)){
                finishingStep=false;
            }else if(withinReach&&age>=.018&&t-cancelAt>=Tap::blendTime&&miss<=radius&&
                     (chase.support&~(strike==Left?1u:2u))&&
                     chase.velocity.len()<1.25f*unit*scale&&
                     std::abs(steer.angularSpeed)<.84f&&std::abs(angleDiff(angle,steer.desired))<.055f){
                // Start from the last visible shoulder position. Leave the
                // OS event time, its target and the existing foot anchors alone.
                joined=t;clickResponse=Strike;finishingStep=false;
                taps.start(t,clickedAt,{});holdHeading();
            }
        }else if(joined>=0&&t-joined<.145&&(at-clickedAt).len()>3.f*scale){
            releaseTap(t);
        }
        bool warp=d>std::max(800.f,unit*10);
        if(warp){
            resetAim(at);gesture.reset();gentleDue=-100;
            active(t);lastMove=t;
        }
        // A queued report or the button-up position can cancel a stroke
        // through checkDrag. Motion after release cannot cancel a rebound.
        if(buttons&&!isDrag&&!deferFrameDrag)checkDrag(t,at);
        if(d>.0001f){
            lastSample=t;
            if(!buttons&&allowShake&&t>cool&&!performing(t)){
                if(d>700)gesture.reset();
                int strength=gesture.update(t,at,scale);
                if(strength==2)shake(t,Dizzy);
                else if(strength==1&&gentleDue<0)gentleDue=t+.16;
            }
        }
        if(!steer.planted&&!buttons&&t-lastMove>.153)steer.plant(priorPoint,scale);
        // A corner can disarm a previous course while leaving a long,
        // unconfirmed chord. Expire it after the slow-step timeout so a
        // one-pixel tremor cannot complete a turn after a full stop.
        if(isDrag&&t-lastMove>(steer.engaged?.16:.62))steer.restartCourse(priorPoint);
        steer.tempo=response==0?.78f:response==2?1.24f:1.f;
        if(shakeRadius>0&&(t-shaken>=lengths[shakeClip]||
                (t-lastMove>.17&&t-shaken>.17)||(at-shakeAnchor).len()>scale*shakeRadius))
            shakeRadius=0;
        V before=steer.anchor;
        bool holding=buttons&&(isDrag||clickResponse==Strike);
        V travel=steer.observe(at,scale,dt,unit,holding,isDrag,precise,d>.0001f);
        V accepted=(steer.anchor-before)/scale;
        if(t-rolled<lengths[Roll]&&accepted.len()>.02f&&t>rolled)releaseRoll(t);
        if(d>.0001f&&(accepted.len()>.002f||buttons)){
            steer.planted=false;active(t);lastMove=t;
        }
        if(gentleDue>0&&t>=gentleDue&&!buttons&&allowShake)shake(t,Purr);
        if(shakeRadius>0)holdHeading();
        bool pursuing=chase.limit>0&&chase.behind&&!holding&&!isDrag;
        if(pursuing||buttons||busy)active(t);
        float idle=float(t-lastInput);
        gap=steer.drift;
        // observe() already applies the precise 26 ms time constant. Preserve
        // its deadband even in pet-only mode and on popup menus.
        V trail=gap+(at-steer.anchor)/scale;
        float maxTrail=unit*(isDrag?.09f:precise?.27f:holding?.48f:2.25f);
        if(trail.len()>maxTrail)trail=trail*(maxTrail/trail.len());
        V measured=pursuing?chase.velocity/scale:(isDrag?delta:travel)/dt;
        vel=mix(vel,measured,ease(dt,holding?.028f:pursuing?.033f:.045f));
        float spd=vel.len();
        if(chase.limit>0&&!holding&&spd>chase.limit){
            vel=vel*(chase.limit/spd);spd=float(chase.limit);
        }
        bool catching=pursuing||(gap.dot(gap)>1.4f&&!buttons);
        // Rest, loading and speech only change posture. Edge clearance
        // is handled by Follow and does not need to change the heading.
        bool tapping=clickResponse==Strike&&!isDrag&&t-clicked<lengths[strike]&&(buttons||lastMove<=clicked+.055);
        bool resting=!buttons&&!tapping&&(idle>1.13f||(busy&&t-lastMove>.22));
        // A quick sweep can leave the pointer far ahead. While running,
        // face the remaining route. A stationary tap, roll or call can
        // still interrupt this turn just as it interrupts a normal turn.
        float urgency=0;
        bool fixed=tapping||(t-rolled<lengths[Roll]&&lastMove<=rolled)||
                   (t-called<lengths[Call]&&lastMove<=called);
        // A held button is not proof of contact. Until caught, face the
        // remaining path even if the mouse briefly reverses far ahead.
        bool chasingDrag=isDrag&&(warp||d>150||(chase.behind&&(chase.target-chase.center).len()>.32f*unit*scale));
        if(chase.limit>0&&chase.ready&&!fixed&&shakeRadius<=0&&
           ((!holding&&(warp||pursuing||d>150))||chasingDrag)){
            V route=delta+(chase.target-chase.center)/scale;
            float remaining=route.len();
            if(remaining>(chasingDrag?unit*.77f:std::max(56.f,unit*.83f))){
                float heading=std::atan2(route.x,route.y);
                // The artist's docking offset changes during a turn. Ignore
                // that small cross-track component on a confirmed straight
                // stroke. Large departures still steer into the actual route.
                if(steer.confirmed.dot(steer.confirmed)>.99f){
                    float target=std::atan2(steer.confirmed.x,steer.confirmed.y);
                    float correction=angleDiff(target,heading);
                    heading=target+correction*sm(.089f,.34f,std::abs(correction));
                }
                steer.desired=heading;
                urgency=sm(140,370,remaining);
            }
        }
        float was=angle;
        angle=steer.turn(angle,dt,spd,isDrag,urgency,chase.limit>0);
        float turningRate=angleDiff(was,angle)/dt;
        bank=mix(bank,std::clamp(turningRate*.059f,-.66f,.66f),ease(dt,.087f));
        float pivot=(!isDrag&&!resting&&!tapping)?.46f*sm(.42f,5.3f,std::abs(turningRate)):0;
        float move=(catching||t-lastMove<.16)?sm(.85f,10.f,spd):0.f;
        step=mix(step,std::max(pivot,move),ease(dt,mix(.065f,.049f,urgency)));
        float pace=spd/unit;
        run=mix(run,sm(2.82f,6.85f,pace),ease(dt,mix(.082f,.046f,urgency)));
        // A fallback clock for previews and non-grounded actions. Live
        // footfalls are timed after the final on-screen position is known.
        float cadence=mix(std::min(3.13f,pace/walkStride),std::min(4.65f,pace/runStride),run);
        stride=fract(stride+dt*std::max(cadence,3.77f*pivot));
        drag=mix(drag,isDrag?1.f:0.f,ease(dt,isDrag?.046f:.085f));
        // Drive the hind paws by real pointer travel, independently of the
        // stretched forelegs. Absorb single-pixel bursts on fast displays.
        // Keep the front grip exact. Measure rear foot travel inside its own
        // small tolerance so resting on the button does not cause running.
        float traction=0;
        if(isDrag){
            V span=(at-hindAnchor)/scale;
            float reach=span.len();
            if(reach>2.95f){
                traction=reach-2.95f;
                hindAnchor=at-span*(2.95f*scale/reach);
                if(traction>.002f)hindMove=t;
            }
            pendingSteps=std::min(.21f,pendingSteps+traction/(unit*pullStride));
            float advance=std::min(pendingSteps,dt*4.65f);
            pendingSteps-=advance;
            pullPhase=fract(pullPhase+advance);
        }else pendingSteps=0;
        hindSpeed=mix(hindSpeed,traction/dt,ease(dt,.045f));
        bool stepping=isDrag&&t-hindMove<.073;
        pullStrength=mix(pullStrength,stepping?sm(1,19,hindSpeed):0.f,ease(dt,stepping?.035f:.05f));
        if(!busy)loadAt=t;
        loading=mix(loading,busy&&t-loadAt>.12?1.f:0.f,ease(dt,.079f));
        float lowering=rest>0?sat((idle-rest)/(rest<=2?1.52f:lengths[Lie])):0;
        float asit=sm(1.12f,1.58f,idle);
        sit=mix(sit,std::max(asit,loading*(1-sm(.08f,.55f,step))),ease(dt,.104f));
        // Keep the cat tucked through a train of wheel events and preserve
        // the elapsed fraction at the boundary, even at a low frame rate.
        bool continueRoll=queued&&lastScroll-rolled>lengths[Roll]-.455;
        if(queued&&t-rolled>=lengths[Roll]){
            if(continueRoll&&t-rolled<lengths[Roll]+.12){
                rolled+=lengths[Roll];rollDir=nextDir;rollingThrough=true;
            }
            queued=continueRoll=false;
        }
        Pose p;
        p.time=float(std::fmod(t,7200.0));
        p.phase=stride;p.yaw=angle;p.bank=bank;p.step=step;p.run=run*step;
        p.gripping=isDrag;p.chasingGrip=chasingDrag;p.maxPace=chase.pace;
        p.sit=sit*(1-step);p.load=loading;p.drag=drag;p.trail=trail*(56.f/unit);
        // A quick U-turn should not make the whole animal orbit the mouse.
        // Steer the ground contact from travel while the shoulders catch up.
        float inputSpeed=steer.courseVelocity.len();
        p.lead=steer.courseVelocity/std::max(1.f,inputSpeed);
        p.moving=sm(62.f,308.f,inputSpeed)*.87f*(1-drag);
        if(lowering>0)lieDown(p,lowering,true);
        p.pull=drag*pullStrength;p.pullPhase=pullPhase;
        p.look=(.115f*std::sin(p.time*1.57f)+.041f*std::sin(p.time*3.53f))*(1-step);
        // Let the face lead a fast turn very slightly.
        p.look+=std::clamp(turningRate*.009f,-.21f,.21f)*urgency;
        wasDown=p.down>.025f;
        if(performing(t)){
            Pose preview=sample(forced,float(t-forcedAt),angle);
            gaze.seed(preview.gaze);previousRest.remember(preview);
            lastSpin=preview.spin;return preview;
        }
        // Begin with the sit, taking a little longer to look over a
        // shoulder. Keep one envelope through the descent into sleep.
        float length=.494f+.173f*sm(1.49f,2.68f,std::abs(RestGaze::bearing(angle)));
        float age=std::min(idle-1.10f,float(t-shaken)-lengths[shakeClip]);
        float gazeTarget=sm(0,length,age-.5f*dt);
        if(buttons||busy||t-called<lengths[Call])gazeTarget=0;
        if(t-rising<riseTime){
            float elapsed=float(t-rising);
            float keep=1-sm(0,riseTime,elapsed);
            p.down=wakeFrom.down*keep;
            p.sleep=wakeFrom.sleep*(1-sm(0,.086f,elapsed));
            p.peek=wakeFrom.peek*keep;p.settle=wakeFrom.settle*keep;
            p.sit=mix(p.sit,wakeFrom.sit,keep);
            gazeTarget=0;
        }else if(t-woken<lengths[Wake]){
            // Small motions play the full wake-up. For a long sweep the
            // eyes open promptly and the stretch gives way to running.
            awakenTravel+=warp?d:accepted.len();
            // Integrate the change in playback rate. Rescaling the entire
            // elapsed time would skip frames if a nudge became a fast sweep.
            float elapsed=float(t-woken);
            float interval=std::min(elapsed,dt);
            float hurry=std::min(sm(.18f,1.68f,awakenTravel/unit),wakePace+interval*8.f);
            wakeBoost+=interval*.5f*(wakePace+hurry)*(1/.62f-1/lengths[Wake]);
            wakePace=hurry;
            float u=elapsed/lengths[Wake]+wakeBoost;
            if(u<1){
                // Finish stretching before starting a new sit. In the
                // shortest sleep setting the two timeouts can overlap.
                if(u<.84f)lastInput=t;
                action(p,Wake,u);
                gazeTarget=(1-sm(.15f,.36f,u))*(1-hurry)*wakeFrom.down;
                p.down*=wakeFrom.down;p.sleep*=wakeFrom.sleep;p.peek*=wakeFrom.down;
                p.step*=1-p.down;p.run*=1-p.down;
                p.stretch*=(1-hurry)*wakeFrom.down;
                p.blink*=1-hurry;
                p.sit=wakeFrom.sit*(1-sm(0,.18f,u));
                p.settle=wakeFrom.settle*(1-sm(0,.12f,u));
            }
        }
        if(drag>.002f){
            p.stretch=drag;
            p.sit*=1-drag;p.step*=1-drag;p.run*=1-drag;
        }
        visibleTap={};
        if(t-clicked<lengths[strike]||t-cancelAt<Tap::blendTime||
           (taps.count&&t-taps.beats[taps.count-1].begin<lengths[strike])){
            if(clickResponse==Strike||t-cancelAt<Tap::blendTime){
                visibleTap=tapFrame(t);p.strike(visibleTap.pose);
                p.fixedPress=true;p.pressPoint=visibleTap.target;p.edgeTap=edgeTap;
                if(joined>=0)p.attention=gate(0,.063f,.092f,.269f,float(t-clicked))*
                                           (1-sm(0,.066f,float(t-joined)));
            }
            if(clickResponse!=Strike){
                float age=float(t-clicked);
                p.attention=gate(0,.063f,.092f,.269f,age);
                if(clickResponse==InStride){
                    p.scoop=gate(.005f,.092f,.137f,.278f,age);
                    p.reachSide=strike==Left?1:strike==Right?-1:0;
                }
            }
        }
        float ageEar=float(t-earAt);
        p.ear=earStrength*gate(0,.062f,.082f,.286f,ageEar)*(1-p.sleep*.56f);
        if(t-called<lengths[Call])action(p,Call,float(t-called)/lengths[Call]);
        if(t-shaken<lengths[shakeClip]){
            action(p,shakeClip,float(t-shaken)/lengths[shakeClip],turnDir);
            p.sit*=1-std::max({p.purr,p.fall,p.step});
        }
        if(t-rolled<lengths[Roll]){
            float u=float(t-rolled)/lengths[Roll];
            action(p,Roll,u,rollDir);
            if((rollingThrough&&u<.5f)||(continueRoll&&u>=.5f))p.ball=1;
        }else if(t-unrollAt<unrollTime){
            float u=sat(float(t-unrollAt)/unrollTime);
            p.roll=cutAngle*(1-sm(0,.98f,u));
            p.ball=cutTuck*(1-sm(.12f,1,u));
        }
        visibleRoll=p.roll;visibleTuck=p.ball;
        if(p.ball>0){
            p.sit*=1-p.ball;p.load*=1-p.ball;
        }
        previousRest.remember(p);
        p.gaze=gaze.advance(dt,gazeTarget,angle);
        naturalBlink(p);
        lastSpin=p.spin;
        return p;
    }
};
} // namespace ink
