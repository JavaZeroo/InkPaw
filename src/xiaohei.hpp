#pragma once
#include "xiaoface.hpp"

namespace ink {
// The body and limbs share the desktop IK solution. Local line art is
// redrawn at the current DPI, with the endpoints of all four paws pinned
// to the very same subpixel positions used by the contact solver.
struct XiaoArt {
    Canvas& b;
    const Rig& r;
    const Pose& p;
    static constexpr Color coat=XiaoFace::coat,black=XiaoFace::black;
    float pen()const{return std::max(.43f/b.scale,.2f);}
    void tail(bool front)const{
        float width=pen();
        for(int pass=front?0:1;pass<2;pass++){
            float add=pass&&front?-std::min(.9f,width*1.85f):0;
            for(int i=1;i<Rig::NT;++i){
                b.bone(r.tail[i-1],r.tail[i],r.tailR[i-1]+add,r.tailR[i]+add,.06f);
            }
            b.flush(pass?coat:black,0,.26f);
        }
        if(front){
            V base=r.tail[0];
            b.oval(base,3.4f,2.46f,0,1,[&](int i,float d){
                auto& t=b.map[i];
                if(t.shape<-.48f&&d<.54f)t.color=tint(t.color,coat,sat(.5f-d));
            });
        }
    }
    void seated(float seat)const{
        // A section through the shoulders broadens into two haunches.
        // In profile the near thigh and the front of the chest have
        // different curvature. The torso follows the hips, not the gaze.
        float side=r.s,profile=side*side;
        auto q=[&](float e,float x,float y,float shoulderX,float shoulderY,float rumpX,float rumpY){
            float w=x+profile*((shoulderX+rumpX)*.5f-x);
            float dx=e*w+side*(shoulderX-rumpX)*.5f;
            float dy=mix(y,side*e>0?shoulderY:rumpY,profile);
            V rest{dx*XiaoFace::unit,dy*XiaoFace::unit-14.65f};
            return mix(mix(r.breast,r.hip,sat((dy-128)/143.f)),rest,seat);
        };
        auto mid=[&](float y){return q(1,0,y,0,y,0,y);};
        InkPath body(b,mid(84));
        body.to(q(1,45,106,103,101,-13,102))
            .curve(q(1,65,134,116,128,5,143),q(1,75,171,118,161,26,157),q(1,79,199,111,197,46.4f,174))
            .curve(q(1,104,217,109,236,73,199),q(1,112,264,108,259,83,235),q(1,84,289,106,280,77,267))
            .quad(q(1,73,305,101,292,68,302),q(1,40,304,68,290,41,303))
            .to(mid(301.f-profile*19.f+sm(.3f,.9f,-r.c)*5.5f))
            .to(q(-1,40,304,68,290,41,303))
            .quad(q(-1,73,305,101,292,68,302),q(-1,84,289,106,280,77,267))
            .curve(q(-1,112,264,108,259,83,235),q(-1,104,217,109,236,73,199),q(-1,79,199,111,197,46.4f,174))
            .curve(q(-1,75,171,118,161,26,157),q(-1,65,134,116,128,5,143),q(-1,45,106,103,101,-13,102))
            .fill(coat,0);
    }
    void trunk()const{
        float seat=r.idle,free=1-seat;
        float chest=mix(9.65f-.39f*r.dash,5.2f,seat);
        float hip=mix(10.15f,5.8f,seat);
        V middle=mix(r.hip,r.breast,.51f)+rot({0,.33f-r.dash*1.83f*std::cos(tau*p.phase)},p.roll);
        b.bone(r.hip,middle,hip,chest,1.58f);
        b.bone(middle,r.breast,chest,chest,1.54f);
        b.bone(r.breast,mix(r.breast,r.head,.79f),chest*.96f,7.21f+1.73f*free,1.47f);
        if(r.kneel>.01f)b.egg(r.hip,(10.3f+4.7f*r.c*r.c)*r.kneel,10.9f*r.kneel,p.roll,2);
        if(r.tuck>.01f)b.bead(middle,16.8f*r.tuck,1.85f);
        b.flush(coat,0,1.96f);
        if(seat>.001f)seated(seat);
        float shade=(1-.65f*r.dash)*sm(-.09f,.68f,r.c)*(1-r.tuck)*(1-r.kneel);
        if(shade>.01f)b.oval(r.head+rot({0,14.13f},p.roll),8.17f,4.87f,p.roll,1,[&](int i,float d){
            auto& cell=b.map[i];
            if(cell.shape<-.45f&&d<.5f)cell.color=tint(cell.color,0x0e0e0e,shade*sat(.5f-d));
        });
    }
    void thigh(const Leg& l,float weight)const{
        if(weight<.005f)return;
        // Near hind leg curls into the paw when seated in profile.
        float sign=r.s>0?1.f:-1.f;
        V tip=r.screen(l.pad);
        auto pt=[&](float x,float y){return tip+V{x*sign,y};};
        InkPath(b,pt(1.1f,-11.25f))
            .curve(pt(4.97f,-11.28f),pt(8.4f,-4.31f),pt(3.2f,-1.28f))
            .stroke(black,.94f,weight);
        InkPath(b,pt(-6.26f,-.07f)).quad(pt(-7.31f,-.37f),pt(-8.1f,-1.79f))
            .stroke(black,.95f,weight);
    }
    void leg(const Leg& l,bool nearSide)const{
        V a=r.screen(l.root),m=r.screen(l.knee),f=r.screen(l.pad);
        float press=l.swat?p.paw:0;
        float seat=r.idle*(1-press)*(1-r.key.reach);
        float profile=r.s*r.s;
        float close=-l.side*r.s;
        float visible=(1-r.tuck)*(1-r.kneel*.91f);
        float folded=l.front?0:seat;
        Color fur=nearSide?coat:tint(0x141414,coat,.76f*seat);
        if(folded>.001f){
            float cover=sm(-.49f,.83f,r.c+close*profile);
            float width=mix(2.88f,6.54f,profile)*sm(-.96f,-.44f,r.c);
            if(width>.01f)b.egg(f,width*folded,(1.74f+.18f*profile)*folded,p.roll,.13f);
            b.flush(fur,-.06f,.18f);
            if(nearSide){
                float v=folded*sm(-.12f,.23f,r.c+close);
                V tip=f+V{width*.9f,0};
                InkPath(b,tip).curve(f+V{width,-2.25f},f+V{-width,-2.25f},f-V{width*.93f,0})
                    .stroke(black,.91f,cover*v*(1-profile));
                thigh(l,folded*sm(.34f,.91f,close));
            }
        }
        if(folded>.995f)return;
        float active=1-folded;
        float distant=std::max(0.f,-close)*seat;
        float airborne=sm(3.46f,5.24f,l.pad.z);
        float foot=mix((l.front?3.08f:3.28f)*(1-.083f*r.dash*airborne),2.97f-.63f*distant,seat)*active;
        float root=(l.front?4.23f:5.46f)*active;
        root=mix(root,3.65f-.58f*distant,seat*float(l.front));
        foot*=1+.20f*press*p.reach;
        float toe=foot*mix(.94f,.55f,seat)*(1+.05f*press*p.hit);
        V axis=f-a;
        float length=axis.len();
        V dir=length<.001f?V{0,1}:axis/length;
        V n{-dir.y,dir.x};
        // As the pad lands, level the toe while the shoulder continues
        // past it. A planted foot has a stable bottom edge as well as a
        // fixed centre. Release this constraint before a swat or a roll.
        float planted=(1-sm(3.46f,6.1f,l.pad.z))*(1-r.fall)*(1-r.tuck)*(1-r.kneel)*
            (1-sm(.01f,.32f,press))*(1-sm(.05f,.78f,r.key.reach))*(1-sm(.05f,.88f,r.air));
        float horizontal=std::max(seat,planted*sm(.02f,.31f,dir.y));
        V across=mix(n,{-1,0},horizontal);
        n=mix(n,{-1,0},seat);
        V down=mix(dir,{0,1},horizontal);
        V delta=m-mix(a,f,.5f);
        delta=delta*(1-seat);
        float bend=delta.dot(n);
        float hip=std::clamp(1.36f*bend,-length*.32f,length*.32f);
        V u=mix(a,f,.31f)+n*hip;
        V v=mix(a,f,.76f)+n*(hip*.69f);
        if(l.front){
            u.x+=seat*(-.36f*r.s+.05f*r.c*l.side);
            v.x+=seat*(.23f*r.s-.03f*r.c*l.side)-1.18f*r.s*distant;
        }
        v.y=mix(v.y,std::min(v.y,f.y-.9f),horizontal*(1-seat));
        float mid=mix(root,foot,.45f);
        V begin=a+n*root,back=a-n*root;
        InkPath path(b,begin);
        path.curve(u+n*mid,v+across*foot,f+across*foot)
            .curve(f+across*foot+down*(toe*.79f),f+across*(foot*.67f)+down*toe,f+down*toe)
            .curve(f-across*(foot*.67f)+down*toe,f-across*foot+down*(toe*.79f),f-across*foot)
            .curve(v-across*foot,u-n*mid,back);
        int sides=path.n;
        path.curve(back-dir*root*1.3f,begin-dir*root*1.3f,begin).fill(fur,0);
        path.n=sides;
        float outline=mix(.72f,1,seat)*visible*sm(0,.31f,active);
        path.stroke(black,.96f,outline);
    }
    void paint(bool outline)const{
        bool tailForward=(r.c<-.32f&&r.tuck<.3f)||r.kneel>.43f;
        bool reverse=r.fc<-.34f&&r.kneel<.12f&&r.fall<.22f&&r.tuck<.23f;
        auto foremost=[&](const Leg& l){
            if(l.swat&&p.paw>.015f&&r.rearTap<.01f)return true;
            if(!l.front&&r.idle>.65f)return (-l.side*r.s>0||r.c>.5f)&&r.c>-.45f;
            return l.depth>=2.3f;
        };
        XiaoFace face{b,r,p};
        if(!tailForward)tail(false);
        if(reverse)face.head();
        for(const auto& l:r.feet)if(!foremost(l))leg(l,false);
        trunk();
        for(const auto& l:r.feet)if(foremost(l))leg(l,true);
        if(tailForward)tail(true);
        if(!reverse)face.head();
        // All exposed silhouettes share a thin black contour. White
        // outlining is independent, just as on the other desktop pets.
        float edge=2*pen()*b.scale;
        b.finish(outline,1,edge,black);
    }
};
} // namespace ink
