#pragma once
#include "rig.hpp"
#include "pet-plugin.hpp"

namespace ink {
constexpr Color irises[]={0xf6b93e,0x81dec7,0x81c9ff,0xf6a8c7,0xfaf5da};
struct Style {
    Pet pet=Ink;
    bool outline=true,shadow=true;
    Color eyes=0xf6b93e;
    bool mail=false,reduced=false;
    Color leather=0xb9552b,trim=0xffbe56,flap=0xdf7634;
};
struct Coat {Color body,head,farSide,ears,muzzle,inside,nose;};
constexpr Coat coats[]={
    {0x070708,0x060607,0x09090a,0x060607,0x0a090c,0x302630,0x8e6674},
    {0xed872c,0xff9c40,0xb75521,0xeb782a,0xffdfa6,0xffc683,0x752d1f},
    {0x865532,0x9d6a46,0x56331f,0x58321f,0xffddac,0x452421,0x28171a},
    {0xd5ae80,0xedd1a9,0xa6724b,0x49332e,0x483534,0x3a2423,0x170f14},
    {0x3a2826,0x4d3330,0x2d201e,0x2f1e21,0xc57a43,0x1e1519,0x1a1015},
    {0xe5a146,0xf8bf61,0xae642d,0xc8802c,0xffebc3,0x965422,0x37221d},
    {0xeaa454,0xf7b663,0xd17a40,0xe2924a,0xffefd0,0xffc8ae,0x9a4a3f},
    {0x909cac,0xacb8c9,0x677689,0x8a9bb3,0xecf1f4,0xf4bcca,0xa15c67},
};
static_assert(std::size(coats)==PetCount);

struct Animal {
    Canvas& b;
    const Rig& r;
    const Pose& p;
    Style style;
    Pet type;
    Coat coat;
    float scale,ha;
    V earBase[2],earTip[2];
    Animal(Canvas& b,const Rig& rig,Style style):
        b(b),r(rig),p(rig.p),style(style),type(style.pet),coat(coats[releasePet(style.pet)]),scale(b.scale),ha(r.tilt+p.roll){}
    void drawShadow(){
        if(!style.shadow)return;
        float shadowF=1-.47f*sat(r.air/4.9f);
        float sweep=(1-p.ball)*r.s;
        V floor{r.cat?5.7f:1.75f,24.85f+(.93f*r.kneel)-4*(1-r.legTall)};
        b.shadow(floor+V{.5f,.3f},(r.cat?25.f:19.f)+8*std::abs(sweep)*r.bodyLong,
                 (r.cat?9.7f:8.f)+5.f*std::abs(r.c),(r.cat?.148f:.116f)*shadowF);
        b.shadow(floor+V{1.3f,0},13+6*std::abs(sweep)*r.bodyLong,5.65f+3.7f*std::abs(r.c),.123f*shadowF);
        for(const auto& foot:r.feet){
            float vis=(1-sm(4,11,foot.pad.z))*(1-p.ball);
            if(vis<.02f)continue;
            auto pad=foot.pad;pad.z=0;
            b.shadow(r.screen(pad)+V{1,r.air+.6f},8.4f,3.88f,.132f*vis*shadowF);
        }
        if(!r.ham&&!r.rab&&p.ball<.5f){
            for(int n=3;n<Rig::NT;n+=2){
                V pt=r.tail[n];
                b.shadow({pt.x+3.6f*float(n)/Rig::NT,23.4f-4*r.c+2.7f*n/Rig::NT},5.1f,3.25f,.032f);
            }
        }
    }
    void drawLeg(const Leg& l,bool nearer){
        V a=r.screen(l.root),m=r.screen(l.knee),f=r.screen(l.pad);
        float thickness=(l.front?4.05f:4.34f)*(1-.09f*r.dash-.185f*r.ham);
        if(r.cat)thickness*=1+(.083f-.033f*r.c*r.c)*(1-r.kneel)*(1-r.tuck);
        if(type==Pug)thickness*=1.1f;
        if(r.rab&&!l.front)thickness*=1.12f;
        float foot=thickness*(l.swat?1+.1f*p.hit:1);
        float mid=thickness*(r.cat?1.135f:1.f);
        b.bone(a,m,thickness*(r.cat?1.505f-.103f*std::max(0.f,r.c):1.35f),mid,r.cat?1.36f:.82f);
        b.bone(m,f,mid,foot*(r.cat?1.f:.95f),r.cat?1.44f:.8f);
        float toe=(l.front?1.f:-1.f)*r.s*(1-r.tuck)*(1-r.kneel);
        float stretch=r.cat?std::abs(toe)*(.10f+.14f*r.walk+.13f*r.stretch):0;
        // Merge the toe into the ankle so the weight-bearing leg reads
        // as one tapered curve even when the foot is flat on the floor.
        if(r.cat)b.egg(f,foot*(1.01f+stretch),foot*.88f,p.roll,1.12f);
        else b.egg(f,foot*1.08f,foot*.925f,p.roll,1.47f);
        Color color=nearer?coat.body:coat.farSide;
        if(type==Ink&&!nearer&&!l.front)color=tint(color,0x302d36,.72f*r.pull);
        if(type==Ink&&l.swat)color=coat.head;
        float rim=type==Ink?(l.swat?.08f:0.f)*p.paw+.063f*r.fall+.042f*r.pull:-.074f;
        b.flush(color,nearer?rim:0,nearer?2.72f:2.55f);
        if((type==Rabbit||type==Hamster||type==Tabby||type==Doxie||type==Brown||type==Golden)&&r.tuck<.6f){
            b.egg(f,foot*1.04f,foot*.794f,p.roll);
            Color fc=type==Hamster?0xffd0aa:coat.muzzle;
            b.flush(nearer?fc:tint(fc,coat.farSide,.37f),0,.58f);
        }
    }
    void drawTail(bool nearer){
        if(r.ham||r.rab){
            b.bead(r.tail.back(),r.tailR.back());b.flush(0xfff7e8,-.09f,1.f);return;
        }
        for(int i=1;i<Rig::NT;i++)b.bone(r.tail[i-1],r.tail[i],r.tailR[i-1],r.tailR[i],.2f);
        b.flush(coat.body,nearer?(type==Ink?.167f:-.13f):0,2.4f,
                r.tail.front(),type==Ink?mix(12.9f,10.f,r.kneel):0.f);
        if(type==Tabby||type==Golden||type==Doxie){
            int start=type==Tabby?12:13;
            for(int i=start;i<Rig::NT;i++)b.bone(r.tail[i-1],r.tail[i],r.tailR[i-1],r.tailR[i],.22f);
            b.flush(coat.muzzle,0,.16f);
        }
    }
    void drawBody(){
        float rw=r.torsoWidth;
        V a=r.hip,c=r.breast,f=r.head;
        V mid=mix(a,c,.5f)+rot({0,.32f-r.dash*2.36f*std::cos(p.phase*tau)},p.roll);
        b.bone(a,mid,rw*1.064f,rw*(r.cat?.98f:.925f),1.95f);
        b.bone(mid,c,rw*(r.cat?.98f:.92f),rw*1.01f,1.65f);
        b.bone(c,mix(c,f,.85f),rw*.91f,r.headRad*.697f,2.05f);
        if(r.ham||r.rab){
            b.egg(mid,rw*1.22f,rw*1.25f,p.roll,2.65f);
        }
        if(r.tuck>.02f)b.bead(mix(a,c,.48f),r.tuck*(r.cat?17.52f+1.15f*r.fold:15.63f),1.58f);
        if(r.cat&&r.kneel>.02f){
            // The tucked flank remains visible behind the chin when
            // viewed along the length of the body.
            float width=(1-sm(.12f,.74f,std::abs(r.s)))*r.kneel;
            if(width>.02f)b.egg(r.hip,19.55f*width,12.4f*width,p.roll,2.28f);
        }
        if(r.cat&&r.idle>.02f){
            V seat=r.screen(r.pelvis+Joint{.8f,0,-1.2f});
            b.egg(seat,13.22f*r.idle,10.48f*r.idle,p.roll,2.44f);
        }
        b.flush(coat.body,0,3.78f);
        if((r.ham||r.rab||type==Golden||type==Brown||type==Tabby)&&r.c>.06f&&!r.fall&&r.tuck<.4f){
            V at=r.screen(r.chest+Joint{4.1f,0,-2});
            b.egg(at,6.6f,6.85f,p.roll);
            b.flush(tint(coat.muzzle,coat.body,.083f),0,.6f);
        }
    }
    void drawHead(){
        V h=r.head;
        int order=r.fs>0?1:0;
        // The two ears have different azimuth, lag and lift, so they overlap in profile.
        for(int k=0;k<2;k++){
            int i=k^order;float e=i?1.f:-1.f;
            float twitch=(gate(.766f,.791f,.808f,.866f,fract(r.t*.25f+.15f*i))*2.6f+
                          gate(.118f,.141f,.145f,.162f,fract(r.t/4.f+.24f*i))*1.15f)*(1-r.walk);
            float def=r.earFlex+twitch;
            V a=r.headJoint(-.18f,e*6.22f,4.92f);
            V tip=r.headJoint(-.98f-def*.41f,e*(7.3f+def*.47f),20.76f-def*.61f-(i?.42f:0));
            if(r.cat){
                float rear=std::max(0.f,-e*r.fs)*sm(.62f,1.f,std::abs(r.fs));
                a=r.headJoint(-.4f,e*8.23f,4.38f);
                tip=r.headJoint(-.62f-def*.45f-5.48f*rear,e*(9.54f+def*.48f),
                                22.94f-def*.52f-(i?.33f:0)-.14f*rear);
                tip=tip+rot({-.54f*p.bank+.63f*p.rumble,.21f*p.bank*e},ha);
            }
            tip=mix(tip,h,(r.cat?.235f:.31f)*r.tuck+.47f*r.fold);
            earBase[i]=a;earTip[i]=tip;
            if(r.cat){
                V m=mix(a,tip,.313f)+rot({e*r.fc*.43f,.05f},ha);
                V ridge=mix(m,tip,.502f)+rot({e*r.fc*.09f,.06f},ha);
                b.bone(a,m,7.39f,6.24f,1.18f);
                b.bone(m,ridge,6.24f,4.14f,.65f);
                b.bone(ridge,tip,4.14f,1.76f,.65f);
                float edge=k?1-sm(.33f,.53f,std::abs(r.fc)):0;
                b.flush(coat.ears,edge*(type==Ink?.11f:-.145f),1.77f);
            }else if(r.ham){
                a=r.headJoint(0,e*8.74f,8.03f);earBase[i]=a;
                b.bead(a,4.76f); b.flush(coat.ears,0,.8f);
            }else if(r.rab){
                a=r.headJoint(-1,e*4.22f,6.75f);
                tip=r.headJoint(-2.54f-def*.89f,e*(6+def*.73f),26.7f-def*.52f+(i?.83f:0));
                tip=mix(tip,h,.53f*r.tuck);
                earBase[i]=a;earTip[i]=tip;
                b.bone(a,tip,2.77f,3.56f,.85f);
                b.flush(coat.ears,-.159f,1.43f);
            }else{
                V root=r.headJoint(-.72f,e*8.83f,7.73f);
                float flop=std::sin(p.phase*tau+.4f*e)*r.walk*2.1f;
                V end=r.headJoint(-2.4f-r.dash*4.3f,e*(type==Pug?13.25f:13.5f+1.3f*r.dash),
                      (type==Pug?1.f:type==Doxie?-7.3f:-4.5f)+flop+.65f*def);
                earBase[i]=root;earTip[i]=end;
                b.bone(root,end,3.45f,type==Pug?3.73f:5,.74f);b.flush(coat.ears,-.17f,1.85f);
            }
        }
        if(r.cat){
            // Broad, low cheeks and a narrower forehead in profile.
            b.egg(r.facePoint(0,1.69f),r.headRad,r.headTall*.896f,ha,1.9f);
            b.egg(r.facePoint(-.35f*r.fs,-3.74f),r.headRad*(.97f-.102f*r.fs*r.fs),r.headTall*.79f,ha,2.45f);
        }else b.egg(h,r.headRad,r.headTall,ha,1.9f);
        if(r.ham||r.rab){
            b.egg(r.facePoint(0,3.15f),r.headRad*1.056f,r.headTall*.726f,ha,2.24f);
        }
        b.flush(coat.head,type==Ink?0.f:-.105f,2.88f);
        if(r.dog){
            for(int i=0;i<2;i++){
                float e=i?1.f:-1.f;
                if(r.fs*e>.64f||r.fc<-.7f)continue;
                float k=type==Pug?.65f:1.f;
                b.bone(earBase[i],earTip[i],3.48f,(type==Pug?5.48f:5.f)*k,1.45f);
                b.flush(coat.ears,-.124f,.42f);
            }
        }
        if(!r.cat&&r.fc>-.44f&&r.tuck<.85f){
            V a=r.headJoint(r.headRad*.86f,0,-1.15f-r.dip);
            float f=type==Doxie?3.95f:2.f;
            V end=r.headJoint(r.headRad*.87f+f,0,-1.88f-r.dip);
            float wide=r.dog?5.5f:4.15f;
            if(type==Pug)wide=6.32f;
            b.bone(a,end,wide,wide*.92f,1.84f);
            b.flush(coat.muzzle,-.096f,1.16f);
        }
    }
    void markings(){
        if(r.fc<-.85f&&r.type!=Tabby)return;
        for(int i=0;i<2;i++){
            if(r.fc<.04f)break;
            V a=earBase[i],z=earTip[i];
            if(r.ham)b.dot(a,2.6f,coat.inside);
            if(r.rab)b.line(mix(a,z,.28f),z,1.16f,1.95f,coat.inside,.92f,true);
            if(type==Tabby)b.line(mix(a,z,.23f),mix(a,z,.8f),2.38f,.51f,coat.inside,
                                   .85f*sm(.06f,.54f,r.fc),true);
        }
        if(type==Tabby){
            for(int i=-1;i<=1;i++){
                float x=i*4.24f;
                V a=r.facePoint(x,-10.67f+std::abs(i)*.66f);
                V m=r.facePoint(x*.94f,-7.24f+std::abs(i)*.74f);
                V z=r.facePoint(x*.72f,-3.48f-std::abs(i)*.8f);
                b.arc(a,m,z,1.45f,.24f,0xb14e19,.77f,7,true);
            }
        }
    }
    void eyes(){
        if(r.fc<-.48f)return;
        float morph=sm(-.54f,-.14f,r.fc);
        float shut=std::max({p.eyeSleep(),p.yawn,p.blink,p.purr,r.key.shut,sm(.5f,.79f,p.meow)});
        // As the shoulders pass in front of the muzzle, the face
        // disappears into the roll and peeks out on the far side.
        float hide=r.cat?1-sm(-.19f,.32f,std::cos(std::abs(p.roll)-.58f)):
                          sm(-.48f,.18f,std::sin(std::abs(p.roll)-.2f));
        float show=1-r.tuck*hide;
        float headangle=ha;
        // Keep the pale amber rim of the original light coats. An explicit
        // color needs a slightly broader ring to read at small pointer sizes.
        bool natural=type!=Ink&&style.eyes==Style{}.eyes;
        Color iris=natural?0xffebbc:style.eyes;
        auto point=[&](V center,float x,float y){return center+rot({x,y},headangle);};
        for(int i=0;i<2;i++){
            float sign=i?1.f:-1.f;
            float a=r.face+r.eyeLead+(r.cat?.462f:.46f)*sign;
            float vz=std::cos(a);
            float vis=sm(-.145f,.166f,vz)*show*morph;
            if(vis<.01f)continue;
            float ww=std::clamp(.088f+1.03f*vz,.12f,1.f);
            float profile=r.cat?sm(.78f,1.f,std::abs(r.fs)):0;
            if(r.cat)ww=mix(ww,.6f+.275f*vz,profile);
            float eyeLevel=type==Ink?2.91f+.55f*sm(.78f,1.f,r.c)*(1-r.kneel):type==Tabby?1.08f:.79f;
            V x=r.facePoint(std::sin(a)*r.headRad*(.844f-.107f*profile),r.dip+eyeLevel+2.13f*vz);
            float ry=(r.cat?3.81f:(type==Pug?3.17f:2.49f))*(1+.07f*p.lift+.125f*r.key.focus);
            float rx=ry*ww;
            Color dark=type==Ink?coat.head:0x221720;
            if(type==Pug)b.ellipse(x,rx+1.36f,ry+1.65f,headangle,0x6a493c,vis,true);
            if(type==Doxie)b.ellipse(point(x,0,-3.61f),rx*.86f,.91f,headangle,0xe1a060,vis,true);
            if(p.stars>.35f){
                Color spiral=type==Ink?iris:0x422219;
                V old=x;
                for(int j=1;j<=29;j++){
                    float a=float(j)/29;
                    float theta=a*tau*1.78f+p.time*2.43f;
                    V z=point(x,std::cos(theta)*rx*a,std::sin(theta)*ry*a);
                    b.line(old,z,.396f,.35f,spiral,vis,true);old=z;
                }
                continue;
            }
            // Thin the eye ring as the curved lid takes over. The same
            // weights run backwards when a nudge opens the eyes.
            float lid=r.cat&&(p.gaze.amount>0||r.key.shut>0)?sm(.55f,.94f,shut):float(shut>.77f);
            if(lid<1){
                float open=vis*(1-lid);
                float ht=ry*(1-shut*.93f);
                float stroke=std::max(1.06f/scale,type==Ink?1.04f:.833f);
                b.ellipse(x,rx,ht,headangle,iris,open,true);
                float inner=natural?ry*.804f:std::max(type==Ink?.86f:ry*.64f,ry-stroke);
                b.ellipse(x,inner*ww,std::max(.187f,ht-(ry-inner)),headangle,dark,open,true);
                if(type!=Ink&&vz>.112f&&shut<.5f)
                    b.ellipse(point(x,-rx*.215f,-ht*.295f),.651f*ww,.67f,headangle,0xffffff,.95f*vis);
            }
            if(lid>0){
                float curve=(p.purr>.57f||p.meow>.5f)?-lid:lid;
                Color shutInk=type==Ink?iris:0x372225;
                b.arc(point(x,-rx*.865f,-.24f*curve),point(x,0,2.0f*curve),
                      point(x,rx*.865f,-.24f*curve),.49f,.48f,shutInk,vis*lid,6,true);
            }
        }
        // A meow is still visible in profile. Fade the foreshortened
        // mouth away as the muzzle passes behind the far cheek.
        float openness=std::max(p.meow,p.yawn);
        if(r.cat)openness*=sm(-.27f,-.04f,r.fc);
        if(r.fc<.05f&&(!r.cat||openness<.015f))return;
        V nose=r.headJoint(r.headRad*(r.cat?.88f:r.dog?1.121f:.92f),0,-1.37f-r.dip);
        // Fade the muzzle and the ear lining around the cheek as a
        // tabby turns through profile. Avoid a single-frame flash.
        float detail=type==Tabby?sm(.05f,.38f,r.fc):1.f;
        if(r.fc>=.05f&&(type==Tabby||r.ham||r.rab)){
            b.ellipse(point(nose,0,1.36f),4.62f*std::max(r.fc,.35f),2.65f,headangle,coat.muzzle,.93f*detail,true);
        }
        if(type!=Ink&&r.fc>=.05f){
            float w=r.dog?2.42f:1.15f;
            b.ellipse(nose,w*(.75f+.25f*r.fc),w*.723f,headangle,coat.nose,detail,true);
            if(r.fc>.39f){
                V a=point(nose,0,1.05f);
                for(int i=-1;i<=1;i+=2)b.arc(a,point(a,.9f*i,1.21f),point(a,1.7f*i,.2f),.3f,.246f,coat.nose,.83f*(type==Tabby?sm(.39f,.63f,r.fc):1.f),5,true);
            }
        }
        if(openness>.015f){
            V at=point(nose,0,2.55f);
            if(r.cat){
                float w=openness*std::clamp(r.fc+.13f,.53f,1.f);
                float profile=1-sm(.02f,.55f,r.fc);
                at=r.facePoint(r.fs*r.headRad*(.795f-.045f*profile),7.62f+r.dip+.72f*profile);
                // A little flat upper lip, rounded jaw, tongue and two fangs.
                b.ellipse(at,3.56f*w,2.96f*openness,headangle,0x932638,1,true);
                b.line(point(at,-2.29f*w,-1.79f*openness),point(at,2.29f*w,-1.79f*openness),
                       1.23f*w,1.23f*w,0x932638,1,true);
                b.ellipse(point(at,0,1.83f*openness),2.23f*w,.94f*openness,headangle,0xfb8692,1,true);
                for(int j:{-1,1})b.line(point(at,1.99f*w*j,-2.61f*openness),
                    point(at,1.82f*w*j,-1.03f*openness),.61f*w,.06f*w,0xfffcf0,1,true);
            }else{
                b.ellipse(at,2.88f*openness,openness*3.08f,headangle,0x5a2031,1,true);
                b.ellipse(point(at,0,1.12f*openness),2.48f*openness,1.9f*openness,headangle,0xff7e9a,1,true);
            }
        }
    }
    // The bag lives entirely in projected torso space. No accessory
    // contributes to the skeleton, foot constraints or cursor target.
    void satchel(){
        if(!style.mail)return;
        // The head hides the chest when pulling toward the viewer.
        float hidden=r.pull*sm(.17f,.83f,r.c);
        const float open=1-sm(.04f,.83f,std::max({r.tuck,r.kneel,r.fall,p.ball,hidden}));
        if(open<.01f)return;
        const float swing=style.reduced?0:r.walk*std::sin(tau*p.phase-.41f);
        float angle=p.roll-.16f*r.s+.115f*swing;
        const float side=sm(-.76f,.76f,r.c);
        // In a front view the muzzle sits over the chest. Project the
        // satchel along the flank, keeping the top of its strap behind the jaw.
        const float front=sm(.35f,.98f,r.c)*(1-.67f*r.idle);
        const float fit=(.5f+.5f*r.legTall)*(1-.13f*front);
        // Wrap continuously across the back instead of mirroring at zero yaw.
        V mid=mix(r.hip,r.breast,.34f)+rot({(-3.3f*r.s+5.9f*side*r.c)*fit+5.9f*front,
                 (1.4f+2.75f*side+.62f*swing)*fit+1.75f*front},p.roll);
        auto at=[&](float x,float y){return mid+rot({x,y},angle)*fit;};
        auto panel=[&](V center,float w,float h,float radius,float tilt,Color color){
            b.rounded(center,w*fit,h*fit,radius*fit,tilt,color,open);
        };
        V strap=r.breast+rot({-5.f*r.c,-3.8f},p.roll)*fit;
        strap=mix(strap,at(-5,-3),front);
        constexpr Color edge=0x41242a,letter=0xfff7d9;
        const Color leather=style.leather,trim=style.trim;
        b.stroke(strap,at(-1,-2),1.74f*fit,edge,open);
        b.stroke(strap,at(-1,-2),1.07f*fit,trim,open);
        panel(mid,6.95f,5.74f,2.25f,angle,edge);
        panel(mid,6.18f,5.f,1.63f,angle,leather);
        float lift=style.reduced?0:p.sit*gate(.07f,.24f,.36f,.56f,fract(r.t/3.8f));
        V paper=at(-.3f,-2.86f-4.2f*lift);
        float slant=angle+.06f+.19f*lift;
        panel(paper,5.18f,3.1f,.48f,slant,edge);
        panel(paper,4.73f,2.74f,.37f,slant,letter);
        for(float x:{-1.f,1.f})
            b.stroke(paper+rot({x*4.42f,-2.3f},slant)*fit,paper+rot({0,.61f},slant)*fit,.33f*fit,leather,open);
        panel(at(0,1),6.14f,2.43f,1.f,angle,style.flap);
        b.stroke(at(-5.51f,1.62f),at(5.51f,1.62f),.47f*fit,leather,open);
        b.dot(at(0,1.68f),1.8f*fit,edge,open);b.dot(at(0,1.68f),1.12f*fit,trim,open);
    }
    void paint(){
        drawShadow();
        if(type==LocalPet&&localRenderer){
            localRenderer->draw(b,r,style.eyes,style.outline);
            if(b.bodyDrawn){satchel();return;}
            // Never hide the pointer behind an unfinished distance field.
            b.begin(b.pixel,b.w,b.h,b.scale,b.origin);
            type=Ink;
            drawShadow();
        }
        bool tailFront=(r.c<-.38f&&r.tuck<.3f)||(r.cat&&r.kneel>.43f);
        bool back=r.fc<-.37f&&r.kneel<.12f&&r.fall<.22f&&r.tuck<.23f;
        if(!tailFront)drawTail(false);
        if(back)drawHead();
        for(auto& l:r.feet)if(l.depth<2.3f)drawLeg(l,false);
        drawBody();
        for(auto& l:r.feet)if(l.depth>=2.3f)drawLeg(l,true);
        if(tailFront&&r.kneel>.43f)drawTail(true);
        if(!back)drawHead();
        if(tailFront&&r.kneel<=.43f)drawTail(true);
        b.finish(style.outline);
        // A short tapered line helps separate the jaw and foreleg on dark coats.
        if(type==Ink&&!back&&p.ball<.68f){
            float e=r.fs<0?1.f:-1.f;
            float resting=p.gaze.amount*sm(.12f,.68f,std::abs(r.s));
            float v=std::max(sm(.12f,.67f,std::abs(r.fs)),resting*.8f)*(1-.72f*r.fall);
            if(resting>.01f&&r.kneel>.01f){
                // Show the cheek resting against the flank, even when
                // the face has turned almost square to the viewer.
                float edge=r.s>0?-1.f:1.f;
                float opacity=resting*r.kneel;
                b.arc(r.facePoint(.57f*r.headRad*edge,-10.3f),
                      r.facePoint(.99f*r.headRad*edge,-8.72f),
                      r.facePoint(.98f*r.headRad*edge,1.31f),
                      .036f,.33f,0x504d50,.85f*opacity,10,true);
            }
            b.arc(r.facePoint(r.headRad*.98f*e,1.3f),r.facePoint(r.headRad*.91f*e,9.85f),
                  r.facePoint(r.headRad*.36f*e,12.41f),.41f,.058f,0x565356,v*.92f,9,true);
            float frontal=(1-sm(.10f,.52f,std::abs(r.fs)))*(1-r.tuck)*(1-r.kneel);
            for(float side:{-1.f,1.f})
                b.arc(r.facePoint(r.headRad*.89f*side,6.65f),r.facePoint(r.headRad*.74f*side,11.f),
                      r.facePoint(r.headRad*.4f*side,12.43f),.27f,.067f,0x444348,frontal*.88f,6,true);
        }
        if(type==Ink&&r.tuck>.16f){
            float vis=sm(.16f,.87f,r.tuck);
            V center=mix(r.hip,r.breast,.48f);
            auto curl=[&](float x,float y){return center+rot({x*r.s,y},p.roll);};
            // These two curves follow the paws around the belly. They
            // remain visible briefly after the chin disappears.
            float v=vis*sm(.08f,.55f,std::abs(r.s));
            b.arc(curl(2.1f,4.1f),curl(10.5f,4.61f),curl(8.1f,11.16f),.31f,.045f,0x514d4f,v*.77f,10,true);
            b.arc(curl(10.83f,3.13f),curl(13.29f,7.73f),curl(8.84f,12.88f),.25f,.068f,0x514d4f,v*.68f,9,true);
        }
        if(type==Ink&&r.c>-.25f&&r.kneel<.6f&&r.tuck<.45f){
            // Taper a short interior contour where the nearer foreleg
            // overlaps the belly, especially when sitting on the haunches.
            float amount=sm(.08f,.52f,std::abs(r.s))*sm(-.25f,.08f,r.c)*
                         (1-r.pull)*(1-r.fall)*(1-r.dash)*(1-r.stretch)*
                         (1-sm(0,.45f,r.tuck))*(1-sm(0,.6f,r.kneel));
            for(const auto& l:r.feet)if(l.front&&l.side*r.s<0&&!l.swat){
                float side=r.s>0?-1.f:1.f;
                V a=r.screen(l.root),m=r.screen(l.knee),f=r.screen(l.pad);
                V first=mix(a,m,.42f)+V{4.8f*side,0};
                V middle=m+V{4.93f*side,1.f};
                V last=mix(m,f,.89f)+V{4.15f*side,0};
                b.arc(first,middle,last,.295f,.037f,0x49464b,.83f*amount,8,true);
            }
        }
        satchel();
        markings();
        eyes();
    }
};
} // namespace ink
