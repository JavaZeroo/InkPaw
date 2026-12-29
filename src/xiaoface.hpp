#pragma once
#include "inkpath.hpp"
#include "rig.hpp"

namespace ink {
// Control points use the supplied three-view sheet's units. The origin
// is at (248,332) in front, (637,332) in profile, (1095,332) at the back.
// The face turns on the neck independently of the trunk and the foot rig.
struct XiaoFace {
    Canvas& b;
    const Rig& r;
    const Pose& p;
    static constexpr Color black=0x010101,coat=0x1c1c1c,leaf=0x68ad54,shade=0x4b823d;
    static constexpr float unit=.13f;
    V pt(float x,float y)const{
        return r.facePoint(unit*x,r.headTall*y/127.f);
    }
    // The nearer ear stays broad in profile. The opposite one is seen
    // edge-on, with its root occluded by the round forehead.
    struct Ear {
        const XiaoFace& face;
        float e,turn,foreshorten,flex;
        Ear(const XiaoFace& art,float side):face(art),e(side){
            auto& r=face.r;
            turn=-side*r.fs;
            float q=r.fs*r.fs;
            foreshorten=q*(.76f+.24f*q);
            float twitch=gate(.762f,.80f,.812f,.887f,fract(r.t*.25f+(e>0?.15f:0)));
            flex=r.earFlex+twitch*1.75f*(1-r.walk);
        }
        V at(float x,float y,float nx,float ny,float fx,float fy)const{
            float t=foreshorten;
            x=mix(x,turn>=0?nx:fx,t);
            y=mix(y,turn>=0?ny:fy,t);
            float tip=sm(32,153,-y);
            x+=tip*flex*2.7f;
            y+=tip*flex*4.3f;
            return face.pt(e*x,y);
        }
        void shell()const{
            InkPath(face.b,at(40,-116,8,-115,-65,-105))
                .curve(at(72,-141,42,-137,-71,-130),at(118,-163,83,-160,-69,-162),at(149,-161.5f,132,-159,-51,-161.5f))
                .curve(at(168,-161,154,-159,-28,-161),at(171,-142,155,-143,7,-140),at(171,-108,153,-107,27,-115))
                .curve(at(171,-74,151,-64,39,-96),at(162,-35,140,-27,43,-78),at(147,-7,125,-5,43,-69))
                .to(at(56,-36,24,-43,-35,-64)).fill(coat);
        }
        void inside(bool behind)const{
            auto& b=face.b;auto& r=face.r;
            // Erase the part of the skull outline covered by the near ear.
            float visibleOnTop=sm(-.26f,.01f,turn);
            if(behind&&turn>=0)return;
            float cover=behind?0:std::max(visibleOnTop,sm(.26f,.79f,-r.fc));
            float rear=sm(.02f,.65f,-r.fc);
            float panel=sm(-.52f,-.035f,r.fc)*(1-sm(.12f,.89f,-turn));
            float fold=1-sm(.38f,.88f,r.tuck);
            InkPath(b,at(70,-112,17,-120,-59,-100))
                .curve(at(91,-131,55,-144,-48,-119),at(128,-151,91,-154,-39,-139),at(144,-146,132,-152,-29,-135))
                .to(at(151,-55,144,-82,-10,-98)).to(at(144,-15,117,-17,-16,-72))
                .to(at(44,-50,11,-59,-39,-61)).detail(coat,cover);
            panel*=behind?1-visibleOnTop:visibleOnTop;
            if(panel>.001f){
                auto g=[&](float x,float y,float px,float py){
                    // Turn the inner ear away in the last third of a head turn.
                    float k=(1-sm(.06f,.69f,-turn))*(1-sm(.04f,.63f,-r.fc));
                    float u=foreshorten;
                    // A receding ear is partly hidden by the cranium.
                    // Project the lining with the apex instead of leaving
                    // a clipped, stationary green strip at the silhouette.
                    float side=mix(mix(148.f,121.f,u),mix(x,px,u),k);
                    if(turn<0){
                        float end=23.f-77.f*sm(104.f,165.f,-y);
                        side=mix(mix(146.f,x,k),end,u)-22.f*u;
                    }
                    float h=mix(y,py,u)+(1-k)*14;
                    float tip=sm(32,153,-h);
                    return face.pt(e*(side+tip*flex*2.7f),h+tip*flex*4.3f);
                };
                float alpha=panel*fold;
                InkPath(b,g(89,-100,55,-97))
                    .curve(g(106,-123,69,-116),g(136,-152,113,-147),g(154,-153,136,-150))
                    .curve(g(166,-153,148,-151),g(170,-134,152,-130),g(170,-107,148,-101))
                    .curve(g(170,-71,145,-67),g(160,-34,135,-32),g(148,-11,118,-16))
                    .curve(g(140,-47,106,-50),g(119,-79,86,-77),g(89,-100,55,-97))
                    .fill(leaf,.93f,alpha,false);
                InkPath(b,g(91,-100,57,-97))
                    .curve(g(109,-122,74,-118),g(132,-145,110,-145),g(147,-150,130,-148))
                    .curve(g(134,-136,115,-132),g(126,-103,99,-99),g(123,-68,96,-61))
                    .quad(g(108,-87,74,-87),g(91,-100,57,-97)).detail(shade,alpha);
            }
            // Short attachment folds replace the green lining in rear view.
            if(behind)return;
            float crease=rear*sm(.47f,.92f,-r.fc);
            if(crease>.001f){
                InkPath(b,at(42,-112,14,-118,-65,-102))
                    .to(at(48,-123,23,-122,-46,-104))
                    .to(at(92,-138,48,-136,-24,-111))
                    .to(at(111,-78,61,-84,-27,-99))
                    .to(at(149,-46,117,-47,0,-72))
                    .to(at(144,-9,112,-12,4,-51))
                    .to(at(47,-35,26,-29,-37,-69)).detail(coat,crease);
            }
            if(crease>.002f){
                InkPath(b,at(47,-111,9,-110,8,-113))
                    .quad(at(52,-94,22,-96,11,-94),at(57,-83,25,-92,18,-88))
                    .stroke(black,.88f,crease);
                InkPath(b,at(91,-39,64,-51,-23,-97))
                    .quad(at(111,-17,82,-24,-7,-87),at(137,-11,117,-18,21,-81))
                    .stroke(black,.90f,crease);
            }
        }
    };
    void head(){
        Ear left(*this,-1),right(*this,1);
        left.shell();right.shell();
        left.inside(true);right.inside(true);
        // A slightly flatter jaw and a small protruding cheek in profile.
        float q=r.fs*r.fs;
        auto h=[&](float sign,float x,float y,float sideX,float sideY,float bulge=0){
            float front=sm(.45f,.995f,sign*r.fs);
            return pt(sign*(mix(x,sideX,q)+bulge*front),mix(y,sideY,q));
        };
        InkPath(b,pt(0,-126.5f))
            .curve(h(1,88,-126.5f,86,-126.5f),h(1,151,-64,136,-65),h(1,151,16,135,20))
            .curve(h(1,151,27,135,30,0),h(1,150,36,134,37,7),h(1,147,45,132,47,9))
            .curve(h(1,135,98,116,99,27),h(1,85,127.5f,67,126,30),pt(0,127.5f-1.6f*q))
            .curve(h(-1,85,127.5f,67,126,30),h(-1,135,98,116,99,27),h(-1,147,45,132,47,9))
            .curve(h(-1,150,36,134,37,7),h(-1,151,27,135,30,0),h(-1,151,16,135,20))
            .curve(h(-1,151,-64,136,-65),h(-1,88,-126.5f,86,-126.5f),pt(0,-126.5f)).fill(coat);
        left.inside(false);right.inside(false);
        features();
    }
    void features()const{
        float hide=(1-sm(-.19f,.32f,std::cos(std::abs(p.roll)-.58f)))*r.tuck;
        float show=(1-hide)*sm(-.49f,-.34f,r.fc);
        if(show<=.001f)return;
        float closed=std::max({p.eyeSleep(),p.yawn,p.blink,p.purr,r.key.shut,sm(.50f,.79f,p.meow)});
        float lid=sm(.74f,.945f,closed);
        float opening=1-.981f*sm(.015f,.995f,closed);
        float side=std::abs(r.fs),back=sm(0,.48f,-r.fc);
        for(float e:{-1.f,1.f}){
            float away=std::max(0.f,e*r.fs);
            bool farther=e*r.fs>0;
            float visible=show*(1-sm(.734f,.842f,away))*(farther?sm(0,.29f,r.fc):1.f);
            if(visible<=.001f)continue;
            float x=e*72.16f*r.fc+r.fs*(72.53f+8.5f*std::max(0.f,r.fc));
            float w=61.45f-12.42f*side*side;
            if(farther){
                w*=1-sm(.04f,.942f,away)*.94f;
                x=e*std::min(72.16f*r.fc+away*(86.f+away*25.f),141.f-18.f*side*side-w);
            }else{
                x+=r.fs*22.f*back;
                w*=1-.88f*back;
            }
            float y=3.25f+4.9f*r.dip+1.2f*away;
            float z=visible*(1-lid);
            float curve=sm(.33f,.92f,away);
            float hideFar=1-.91f*sm(.672f,.846f,away);
            float height=opening*hideFar*(1-.23f*curve-.18f*back);
            float h=71.69f*height*(1+.037f*p.lift+.061f*r.key.focus);
            auto eye=[&](float u,float v){return pt(x+u*w-e*5.5f*curve*v*v,y+v*h);};
            if(z>.001f){
                InkPath(b,eye(0,-1)).curve(eye(.637f,-1),eye(1,-.51f),eye(1,.11f))
                    .curve(eye(1,.73f),eye(.603f,1),eye(0,1))
                    .curve(eye(-.603f,1),eye(-1,.73f),eye(-1,.11f))
                    .curve(eye(-1,-.51f),eye(-.64f,-1),eye(0,-1))
                    .fill(0xffffff,.94f,z,false);
                if(p.stars>.01f){
                    V prev=eye(0,0);
                    for(int j=1;j<=29;j++){
                        float u=j/29.f,angle=u*tau*1.78f+r.t*2.43f;
                        V next=eye(.72f*std::cos(angle)*u,.76f*std::sin(angle)*u);
                        InkPath(b,prev).to(next).stroke(black,2.62f,z*p.stars);
                        prev=next;
                    }
                }
                // White sclera, unhighlighted pupils. They converge at rest
                // and lead the head into the turn without chasing cursor noise.
                float lead=std::clamp(38.f*r.eyeLead+22.f*p.look,-6.f,6.f);
                float pup=mix(-e*16.6f,29.77f*r.fs,side*side);
                float rx=12.54f*(1-.36f*side*side)*(.96f+.04f*opening);
                rx=std::min(rx,w*.33f);
                float limit=std::max(0.f,w-rx-3.f);
                float dx=std::clamp(pup+lead,-limit,limit);
                float dy=5.65f*height;
                V mid=pt(x+dx,y+dy);
                b.oval(mid,rx*unit,16.05f*height*r.headTall/127.f,r.tilt+p.roll,1,[&](int i,float d){
                    auto& px=b.map[i];
                    if(d<.51f&&px.shape<0)px.color=tint(px.color,0,z*(1-p.stars)*sat(.5f-d));
                });
            }
            if(lid>.001f){
                float arc=(p.purr>.5f||p.meow>.5f)?-1.f:1.f;
                V a=pt(x-.701f*w,y-3.f*arc),c=pt(x+.701f*w,y-3.f*arc);
                V m=pt(x,y+16.2f*arc);
                InkPath(b,a).quad(m,c).stroke(0xe6e6df,1.83f,visible*lid);
            }
        }
        float open=std::max(p.meow,p.yawn)*sm(-.22f,.14f,r.fc);
        if(open>.01f){
            float x=r.fs*117.f,y=69.f+3.45f*r.dip;
            auto mouth=[&](float u,float v){return pt(x+u*open*(1-.36f*side),y+v*open);};
            InkPath(b,mouth(-24,-13)).quad(mouth(0,-18),mouth(24,-13))
                .curve(mouth(25,31),mouth(-25,31),mouth(-24,-13)).fill(0x812436,1,show,false);
            InkPath(b,mouth(-13,10)).quad(mouth(0,-1),mouth(13,10))
                .quad(mouth(0,23),mouth(-13,10)).detail(0xf68e90,show);
            for(float e:{-1.f,1.f})InkPath(b,mouth(13*e,-12)).to(mouth(20*e,-12))
                .to(mouth(16*e,-2)).detail(0xffffff,show);
        }
    }
};
} // namespace ink
