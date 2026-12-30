#pragma once
#include "pointer.hpp"
#include "input-stream.hpp"
#include "tracking.hpp"

namespace ink {
// An isolated, in-window space for trying reactions without changing files or system volume.
struct Playground {
    static constexpr int count=11;
    inline static constexpr const wchar_t* names[count]={L"移动",L"左键",L"右键",L"中键",L"拖毛线",L"加载",L"滚轮",L"音量",L"轻摇",L"重摇",L"休息"};
    inline static constexpr Clip acts[count]={Walk,Left,Right,Both,Drag,Loading,Roll,Call,Purr,Dizzy,Sleep};
    inline static constexpr float fractions[count]={.39f,.24f,.24f,.24f,.6f,.44f,.53f,.57f,.37f,.66f,.26f};
    Motion engine;
    Follow follow{Follow::Enclosed};
    PointerCue cue;
    MenuZoom zoom;
    Monitor region;
    V mouse{318,291},position{382,224},entryPosition{382,224},yarn{596,307},grab{},lastPoint{};
    Pose pose;
    V yarnPrior{596,307},coast{};
    float thread=1;
    double spinTime=-100;
    bool loading=false,popup=false;
    static constexpr int choices[]={7,8,6,10};
    static bool inMenu(V pt){return pt.x>=555&&pt.x<736&&pt.y>=156&&pt.y<306;}
    int option(V pt)const{
        if(!popup||!inMenu(pt)||pt.y<163||pt.y>=299)return -1;
        return int((pt.y-163)/34);
    }
    int liveClip()const{
        if(selected>=0)return selected;
        if(holding||pose.drag>.24f)return 4;
        if(pose.ball>.05f)return 6;
        if(pose.say>.012f)return 7;
        if(last-engine.shaken<lengths[engine.shakeClip])return engine.shakeClip==Purr?8:9;
        if(pose.paw>.03f)return pose.left&&pose.right?3:pose.left?1:2;
        if(loading)return 5;
        if(pose.sleep>.01f||pose.down>.17f)return 10;
        return pose.step>.07f?0:-1;
    }
    bool over=false,holding=false,track=false,fileHover=false,pointKnown=false;
    double started=-100,last=0;
    int selected=-1;
    float size=148,yarnTurn=0,entryYaw=-.68f;
    void reset(double t){
        *this=Playground{};
        engine.start(t,mouse);
        follow.steps.seed=uint32_t(uint64_t(t*1000));
        region.screen={1,62,763,383};
        last=t;
    }
    bool inside(V p)const{return p.x>=0&&p.x<764&&p.y>=62&&p.y<383;}
    bool note(V p)const{return p.x>670&&p.x<754&&p.y>81&&p.y<159;}
    static V yarnGrip(V ball,float yaw,float magnification=1){
        // The paws touch the near rim. Keeping the ball below the muzzle
        // also leaves the profile eye visible during a horizontal pull.
        return ball-V{6.4f*std::sin(yaw),11.5f}*magnification;
    }
    void move(V pt,bool force=false){
        // Windows may resend WM_MOUSEMOVE at the same coordinates after a
        // modifier or IME changes. Let an explicitly selected action continue.
        if(!force&&pointKnown&&pt.x==lastPoint.x&&pt.y==lastPoint.y)return;
        lastPoint=pt;pointKnown=true;
        over=inside(pt);fileHover=note(pt);
        if(over||engine.buttons){
            if(!track){
                engine.angle=std::remainder(pose.yaw+pose.spin,tau);
                engine.resetAim(pt);
                engine.gaze.seed(pose.gaze);engine.previousRest.remember(pose);
                follow.changeScreen();engine.lastInput=now();
                if(selected==10)engine.beginWake(engine.lastInput);
            }
            PointerInput{now(),pt}.travel(engine);
            track=true;mouse=pt;
            selected=-1;
            if(holding){
                V next=pt+grab;
                next.x=std::clamp(next.x,25.f,731.f);
                next.y=std::clamp(next.y,87.f,356.f);
                yarnTurn+=(next.x-yarn.x)/17.f;yarn=next;
            }
        }
    }
    void choose(int which,double t){
        if(which<0||which>=count)return;
        bool stopLoad=which==5&&loading;
        popup=false;loading=which==5&&!stopLoad;
        selected=stopLoad?-1:which;track=false;started=t;over=false;
        entryYaw=std::remainder(pose.yaw+pose.spin,tau);
        entryPosition=position;
        engine.start(t,mouse,entryYaw);follow.changeScreen();
        if(loading){engine.sit=engine.loading=1;engine.loadAt=t-.2;}
        if(which==4){yarn=yarnPrior={395,291};yarnTurn=0;thread=1;coast={};}
    }
    void press(V pt,int bit){
        move(pt,true);
        if(popup){
            int row=option(pt);
            popup=false;
            if(row>=0){
                choose(choices[row],now());
                if(row==0||row==1){
                    engine.sound=row==0?Call:Purr;
                    engine.wantSound=true;
                }
            }
            return;
        }
        loading=false;
        if(fileHover){
            popup=true;
            if(bit==1)engine.voice(now());
            else PointerInput{now(),pt}.edge(engine,bit,true);
            return;
        }
        holding=bit==1&&(pt-yarn).len()<25;
        if(holding){grab=yarn-pt;yarnPrior=yarn;coast={};}
        PointerInput{now(),pt}.edge(engine,bit,true);
    }
    void release(int bit,V at){
        if(!(engine.buttons&bit))return;
        move(at,true);
        if(bit==1)holding=false;
        PointerInput{now(),at}.edge(engine,bit,false);
    }
    void release(int bit){release(bit,mouse);}
    void wheel(V pt,int amount){move(pt,true);popup=loading=false;PointerInput{now(),pt}.wheel(engine,float(amount));}
    // Integrate the last few pixels of yarn motion after the paw releases.
    // The free thread lags the ball, then settles on the trailing side.
    void rollYarn(float dt,double t){
        if(dt<=0)return;
        if(holding){
            V v=(yarn-yarnPrior)/dt;
            coast=mix(coast,v,ease(dt,.038f));
            float speed=coast.len();
            if(speed>465)coast=coast*(465/speed);
            spinTime=t;
        }else if(t-spinTime<.82&&coast.len()>.56f){
            float k=ease(dt,.088f);
            V next=yarn+coast*(.088f*k);
            coast=coast*(1-k);
            if(next.x<25||next.x>731)coast.x*=-.27f;
            if(next.y<87||next.y>356)coast.y*=-.27f;
            next.x=std::clamp(next.x,25.f,731.f);
            next.y=std::clamp(next.y,87.f,356.f);
            yarnTurn+=(next.x-yarn.x)/17.f;yarn=next;
        }else coast={};
        if(std::abs(coast.x)>14)thread=mix(thread,coast.x>0?-1.f:1.f,ease(dt,.077f));
        yarnPrior=yarn;
    }
    void advance(double t,const Settings& config){
        float dt=float(std::clamp(t-last,.0,.09));last=t;
        rollYarn(dt,t);
        float shrink=zoom.advance(t,popup&&over&&inMenu(mouse),96);
        engine.allowShake=config.shake&&config.playful();engine.allowRoll=config.roll&&config.playful();
        engine.precise=config.precise()||config.mode==3||zoom.inside;
        engine.rest=2.f;engine.response=config.response;
        pose=follow.sample(engine,t,mouse,1,loading,track?96*shrink:size,config.maxSpeed);
        V to{382,220};
        float desired=149;
        float u=float(t-started);
        if(selected>=0){
            Clip act=acts[selected];
            float elapsed=u;
            if(act==Walk){
                // Set out from the visible position. The same solver that
                // runs on the desktop clocks the stride along this arc.
                float a=sm(.12f,1.40f,u);
                float dx=(entryPosition.x>382?139.f:625.f)-entryPosition.x;
                float dy=226-entryPosition.y;
                float tangent=std::atan2(dx,dy+26*tau*std::cos(tau*a));
                float turn=entryYaw+angleDiff(entryYaw,tangent)*sm(0,.34f,u);
                to=entryPosition+V{dx*a,dy*a+26*std::sin(tau*a)};
                pose=sample(Walk,elapsed,turn);
                engine.angle=turn;engine.holdHeading();
                if(u>1.42f)selected=-1;
            }else if(act==Drag){
                float a=sm(.05f,1.59f,u);
                // Move the ball along the animal's current heading. The
                // shorter vertical run keeps both ball and ears in view.
                V direction=forward(entryYaw);
                float path=133.f/std::max(1.f,2.78f*std::abs(direction.y));
                pose=sample(Drag,u,entryYaw);
                pose.pull=gate(.05f,.24f,1.4f,1.60f,u);
                pose.pullPhase=fract(path*a/(desired*pullStride));
                V center=V{382,232}+direction*(path*(a-.5f));
                yarnTurn=(direction.x<0?-1:1)*path*a/17.f;
                to=center;
                if(u>2.1f)selected=-1;
            }else if(act==Sleep){
                if(u<lengths[Lie])pose=sample(Lie,u,engine.angle);
                else pose=sample(Sleep,u-lengths[Lie],engine.angle);
            }else if(act==Loading){
                pose=sample(act,elapsed,engine.angle);
            }else{
                if(act==Roll){
                    pose={};pose.time=u;pose.yaw=engine.angle;
                    action(pose,Roll,u/lengths[Roll],-1);
                }else pose=sample(act,std::min(elapsed,lengths[act]-.0001f),engine.angle);
                if(u>=lengths[act])selected=-1;
            }
        }else if(track){
            desired=96*shrink;
            if(holding){
                pose.gripping=true;pose.drag=pose.stretch=1;
                pose.strike({});
                pose.run=pose.step=0;
            }
            to=follow.next(t,holding?yarnGrip(yarn,pose.yaw):mouse,pose,region,desired,Pet(config.pet),false);
            if(popup&&zoom.inside){
                // Keep even the previous menu row clear of the pet.
                to.x=mix(to.x,696,zoom.weight());
            }
        }
        bool cat=isCat(config.pet);
        if(pose.say>.01f)to.y=std::max(to.y,62+desired*(cat?1.15f:1.08f));
        to.x=std::clamp(to.x,desired*.68f,764-desired*.68f);
        to.y=std::clamp(to.y,62+desired*(cat?.94f:.66f),383-desired*.72f);
        float response=holding?.011f:popup?.044f:(track?.009f:selected==4&&u>.16f?.015f:.068f);
        to=mix(position,to,ease(dt,response));
        size=mix(size,desired,ease(dt,.105f));
        pose.maxPace=RunningGait::pace(config.maxSpeed,size);
        Pet kind=Pet(config.pet);
        position=follow.finish(t,to,mouse,pose,region,size,kind,track,track&&!holding);
        cue.update(t,config.pointerMode(),engine,mouse,follow.pursuit.tip,size);
        if(!config.playful())cue.pulse=0;
        if(!track&&pose.gripping){
            Rig grip(pose,kind);V hands{};
            for(const auto& leg:grip.feet)if(leg.front)hands=hands+grip.screen(leg.pad)*.5f;
            yarn=position+(hands+forward(pose.yaw)*4.f)*(size/56.f)-yarnGrip({},pose.yaw);
        }
    }
    void yarnArt(Canvas& c){
        V center{};
        auto pt=[&](float x,float y){return center+rot({x,y},yarnTurn);};
        c.shadow({1,18},23,5,.145f);
        float u=thread,wave=std::sin(yarnTurn*1.46f)*2.27f;
        V a{7*u,12},m{16*u,25+wave},b{26*u,18+wave},n{32*u,13-wave*.76f},z{41*u,18-wave};
        c.arc(a,m,b,3.1f,2.78f,0xfffcf9);
        c.arc(b,n,z,2.75f,2.48f,0xfffcf9);
        c.arc(a,m,b,1.36f,1.29f,0xe49821);
        c.arc(b,n,z,1.28f,1.16f,0xe49821);
        c.dot(center,20.35f,0xfffdf6);c.dot(center,18.42f,0xcb7d13);c.dot(center,17.37f,0xffc549);
        for(int j=0;j<3;j++){
            float a=2.05f*j+.4f;
            auto q=[&](float x,float y){return rot({x,y},yarnTurn+a);};
            for(int k=0;k<4;k++){
                float x=-11.7f+3.15f*k,y=std::sqrt(16*16-x*x);
                c.arc(q(x,-y),q(x+1.5f,-3.5f),q(x-1.86f,2.f),.65f,.63f,0xcc7a1a);
            }
        }
        c.arc(pt(-15,8),pt(7,5),pt(9,-14),.77f,.66f,0xc17713);
        c.arc(pt(-13,10.5f),pt(8.4f,7.4f),pt(11.5f,-11.7f),.7f,.71f,0xc17713);
        c.arc(pt(-10,13.4f),pt(11,8),pt(14,-9),.66f,.71f,0xc17713);
    }
};
} // namespace ink
