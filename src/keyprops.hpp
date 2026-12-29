#pragma once
#include "rig.hpp"

namespace ink {
struct KeyProps {
    Canvas& b;
    const Rig& r;
    bool post=false;
    static constexpr Color ink=0x251f25,cream=0xfffcf1,gold=0xffbd37,mint=0x70dfc0,rose=0xff8465;
    void card(V c,float w,float h,float radius,float angle,Color fill,float a){
        b.rounded(c,w+1.66f,h+1.66f,radius+1.66f,angle,cream,a);
        b.rounded(c,w+.95f,h+.95f,radius+.95f,angle,ink,a);
        b.rounded(c,w,h,radius,angle,fill,a);
    }
    void sheet(V c,float angle,float size,float a,Color fill=cream){
        auto pt=[&](float x,float y){return c+rot({x*size,y*size},angle);};
        card(c,4.35f*size,5.58f*size,.88f,angle,fill,a);
        b.stroke(pt(-2.52f,-2.44f),pt(.4f,-2.44f),.48f*size,ink,a);
        b.stroke(pt(-2.52f,-.1f),pt(2.34f,-.1f),.48f*size,ink,a);
        b.stroke(pt(-2.52f,2.22f),pt(1.36f,2.22f),.48f*size,ink,a);
        b.line(pt(2.74f,-3.83f),pt(2.74f,-3.06f),.98f*size,.96f*size,fill==cream?gold:cream,a);
    }
    void gleam(V c,float size,float a){
        if(a<.01f)return;
        for(int j:{0,1})for(int i=0;i<4;++i){
            V v=forward(pi*.5f*i);
            b.line(c,c+v*size,.39f*size+(j?0.f:.7f),j?.09f:.69f,j?gold:cream,a);
        }
    }
    void curveArrow(V c,float u,bool undo,float a){
        float flip=undo?1.f:-1.f;
        float reach=sm(.01f,.48f,u);
        c.y-=1.63f*std::sin(u*pi);
        auto point=[&](float k){
            float angle=1.28f-3.36f*k;
            return c+V{(-.78f+std::cos(angle)*6.43f)*flip,std::sin(angle)*6.16f};
        };
        V end=point(reach);
        for(int j=0;j<3;++j){
            Color color=j==0?cream:j==1?ink:undo?gold:mint;
            float rim=j==0?1.70f:j==1?.95f:0.f;
            V last=point(0);
            for(int i=1;i<=16;++i){
                float k=i/16.f;
                V next=point(k*reach);
                b.line(last,next,rim+.36f+k*.91f,rim+.36f+k*.91f,color,a);
                last=next;
            }
            V dir=point(reach)-point(reach-.01f);
            dir=dir/std::max(.01f,dir.len());
            b.line(end-dir*1.31f,end+dir*3.62f,3.06f+rim,.34f+rim,color,a);
        }
    }
    void corners(float u,float a){
        float open=gate(0,.32f,.68f,.965f,u);
        for(float x:{-1.f,1.f})for(float y:{-1.f,1.f}){
            V corner{x*mix(22.f,35.7f,open),y*mix(22.f,36.2f,open)-6.f};
            for(int j=0;j<3;++j){
                float radius=j==0?2.36f:j==1?1.6f:.81f;
                Color col=j==0?cream:j==1?ink:gold;
                b.stroke(corner,corner-V{7*x,0},radius,col,a);
                b.stroke(corner,corner-V{0,7*y},radius,col,a);
            }
            b.rounded(corner,2.4f,2.4f,.74f,0,ink,a);
            b.rounded(corner,1.49f,1.49f,.44f,0,mint,a);
        }
    }
    void scissors(V c,float u,float s,float a){
        float snip=gate(.12f,.35f,.39f,.64f,u);
        float cut=sm(.27f,.47f,u);
        float open=mix(.54f,.065f,snip);
        float apart=sm(.37f,.77f,u);
        for(float k:{-1.f,1.f}){
            float angle=k*apart*s*.64f;
            V at=c+V{-s*(1.75f+2.74f*apart),k*(3.14f+apart*5.f)+apart*2.35f};
            card(at,4.18f,2.35f,.52f,angle,k<0?cream:gold,a);
            b.stroke(at-rot({2.37f,0},angle),at+rot({1.41f,0},angle),.5f,ink,a);
        }
        c.x+=s*(2.6f-2.45f*cut+1.8f*apart);
        for(float k:{-1.f,1.f}){
            V v{-s*std::cos(open),k*std::sin(open)};
            V tip=c+v*6.63f,handle=c+V{3.95f*s,-3.08f*k};
            b.line(handle,tip,1.4f,.90f,ink,a);
            b.line(c,tip,.88f,.22f,cream,a);
            b.dot(handle,2.72f,cream,a);b.dot(handle,2.15f,ink,a);b.dot(handle,1.38f,rose,a);
        }
        b.dot(c,1.44f,ink,a);b.dot(c,.69f,gold,a);
    }
    struct Page {V center;float angle,size;};
    Page copied(V at,float s,float u)const{
        V mouth=r.facePoint(r.fs*r.headRad*.68f,9.61f+r.dip);
        mouth.x=std::clamp(mouth.x,-27.f,27.f);
        float fan=sm(.24f,.54f,u),keep=sm(.64f,1.f,u);
        V pos=mix(mouth,at,sm(0,.39f,u));
        pos.y-=.96f*std::sin(u*pi);
        pos=pos+V{2.16f*s,1.5f}*fan+V{1.35f*s,-3.3f}*keep;
        return {pos,s*(.18f+.13f*(1-fan)-.28f*keep),.98f-.20f*keep};
    }
    void stamp(Page white,float u,float opacity,float a){
        float press=gate(.20f,.38f,.43f,.66f,u);
        V seal=white.center+rot({1.34f,1.87f},white.angle);
        float mark=opacity*sm(.32f,.4f,u);
        b.dot(seal,2.54f,ink,mark);b.dot(seal,2.f,0xe84a35,mark);
        b.dot(seal+V{-.43f,-.5f},.72f,cream,mark);
        float show=a*gate(.08f,.22f,.49f,.68f,u);
        V stamp=seal-V{0,2.42f+13.6f*(1-press)};
        b.line(stamp,stamp-V{0,4},2.74f,1.63f,ink,show);
        b.dot(stamp-V{0,5},2.87f,ink,show);b.dot(stamp-V{0,5},2.12f,rose,show);
        b.rounded(stamp,4.6f,1.57f,.72f,0,ink,show);
        b.rounded(stamp,3.91f,.83f,.4f,0,gold,show);
    }
    void draw(const KeyCue& cue,bool behind){
        if(cue.weight<.002f&&cue.paper.opacity<.002f)return;
        auto what=cue.action;
        if(behind&&what!=Shortcut::Paste)return;
        float u=cue.u,a=cue.weight,s=cue.side;
        // Reserve the face for the expression. A lens is the only
        // prop intentionally carried in front of an eye.
        V at{s*29.46f,std::clamp(r.head.y+16.9f,-13.f,12.f)};
        switch(what){
        case Shortcut::Copy:{
            // Lift the first slip from the mouth, then fan out the copy.
            Page white=copied(at,s,u);
            float fan=sm(.24f,.54f,u);
            V pos=white.center-V{2.16f*s,1.5f}*fan;
            sheet(pos+V{-2.74f*s,-2.65f}*fan,-s*.19f*fan,.94f,a*fan,gold);
            gleam(pos+V{6.1f*s,-7.66f},2.68f,a*gate(.34f,.52f,.59f,.82f,u));
            // Keep the same stacking order when paste takes the front page.
            float opacity=cue.paper.origin<0?a:cue.paper.opacity;
            if(opacity>0)sheet(white.center,white.angle,white.size,opacity);
            if(post&&opacity>0)stamp(white,u,opacity,a);
            break;
        }
        case Shortcut::Paste:{
            float land=sm(.045f,.46f,u),pop=gate(.395f,.49f,.52f,.70f,u);
            bool linked=cue.paper.origin>=0;
            Page from=linked?copied(at,s,cue.paper.origin):
                Page{{29.5f*s,cue.quick?9.f:at.y-4.33f},s*(cue.quick?.10f:.29f),.98f};
            V page=mix(from.center,V{28.47f*s,19.4f},land);
            page.x+=s*3.38f*std::sin(pi*land);
            page.y+=1.83f*pop;
            // Keep the sheet above the face at pickup and underneath
            // the approaching wrist at contact, without a second copy.
            if(behind==(!linked||land>=.64f)){
                Page moving{page,from.angle*(1-land),mix(from.size,.98f,land)};
                sheet(page,moving.angle,moving.size,linked?cue.paper.opacity:a);
                // Preserve the exact stamp and seal on the handoff frame.
                if(post&&linked)stamp(moving,cue.paper.origin,cue.paper.opacity,
                                      r.p.keys.previous.weight);
            }
            if(!behind&&pop>0)for(float angle:{-.79f,-.16f,.46f}){
                V v{std::cos(angle)*s,std::sin(angle)};
                V begin=page+v*7.23f,end=begin+v*2.73f;
                b.stroke(begin,end,1.43f,cream,a*pop);
                b.stroke(begin,end,.81f,ink,a*pop);
            }
            break;
        }
        case Shortcut::Cut:scissors(at,u,s,a);break;
        case Shortcut::Save:{
            V folder=at+V{0,2.4f};
            float drop=sm(.015f,.40f,u);
            folder.y+=1.22f*gate(.31f,.42f,.45f,.64f,u);
            card(folder+V{-3.05f,-3.5f},3.72f,2.33f,.82f,0,gold,a);
            card(folder,7.1f,4.93f,1.19f,0,gold,a);
            sheet(folder+V{.71f,mix(-10.4f,-1.84f,drop)},.29f*(1-drop),.82f,a);
            card(folder+V{.51f,1.47f},7.19f,3.85f,.97f,0,mint,a);
            V paw=folder+V{.43f,2.18f};
            b.ellipse(paw,1.71f,1.1f,0,ink,a);
            for(int j=-1;j<2;++j)b.dot(paw+V{j*1.57f,-2.33f+std::abs(j)*.54f},.64f,ink,a);
            gleam(folder+V{5.4f,-6.21f},3.6f,a*gate(.32f,.52f,.63f,.87f,u));
            break;
        }
        case Shortcut::Undo:case Shortcut::Redo:
            curveArrow(at,u,what==Shortcut::Undo,a);break;
        case Shortcut::SelectAll:corners(u,a);break;
        case Shortcut::Find:{
            float turn=sm(.21f,.76f,u);
            V eye=r.facePoint(std::sin(r.face+.462f*s)*r.headRad*.82f,r.dip+4.4f);
            V lens=eye+V{s*(5.78f-6.42f*std::sin(pi*u)),3.84f*(turn-.5f)};
            lens.x=std::clamp(lens.x,-28.f,28.f);
            lens.y=std::clamp(lens.y,-29.f,15.f);
            V axis=rot({0,1},-s*(.56f+.39f*turn));
            V handle=lens+axis*11.42f;
            b.stroke(lens,handle,2.77f,cream,a);b.stroke(lens,handle,2.07f,ink,a);
            b.stroke(lens,handle,1.08f,gold,a);
            b.dot(lens,8.07f,cream,a);b.dot(lens,7.25f,ink,a);
            b.dot(lens,6.18f,mint,a);b.dot(lens,4.9f,ink,a);
            b.dot(lens,4.12f,0xc4f2ed,a*.72f);
            b.arc(lens+V{-2.7f,.04f},lens+V{-2.84f,-2.38f},lens+V{-.06f,-2.59f},.54f,.78f,cream,a,5);
            break;
        }
        default:break;
        }
    }
    void paint(bool behind){
        draw(r.p.keys.previous,behind);
        draw(r.p.keys.current,behind);
    }
};
} // namespace ink
