#pragma once
#include "animal.hpp"
namespace ink {
struct Effects {
    Canvas& b;
    const Rig& r;
    const Pose& p;
    static constexpr Color honey=0xf4ab27, paper=0xfffcf4, ink=0x201c24;
    void heart(V xy,float size,float alpha){
        for(int k=0;k<2;k++){
            float border=k?0:.58f;
            for(int i=-1;i<=1;i+=2)
                b.line(xy+V{.46f*i,-.25f}*size,xy+V{0,.79f}*size,.59f*size+border,.18f*size+border,
                    k?honey:paper,alpha);
        }
    }
    void spark(V at,float rad,float alpha){
        for(int i=0;i<2;i++)for(int j=0;j<5;j++){
            float a=tau*.2f*j-pi*.5f+.18f*std::sin(p.time*4.f);
            b.line(at,at+V{std::cos(a),std::sin(a)}*rad,.57f*rad+(i?0:.51f),.076f*rad+(i?0:.45f),
                   i?0xf4b638:paper,alpha);
        }
    }
    void glyph(char c,V base,float scale,Color color){
        auto L=[&](float x,float y,float X,float Y){
            b.stroke(base+V{x,y}*scale,base+V{X,Y}*scale,.64f*scale,color);
        };
        switch(c){
        case 'M':L(0,5,0,0);L(0,0,2,2.85f);L(2,2.85f,4,0);L(4,0,4,5);break;
        case 'E':case 'F':L(3.5f,0,0,0);L(0,0,0,5);L(.1f,2.42f,2.9f,2.42f);if(c=='E')L(0,5,3.5f,5);break;
        case 'O':case 'Q':
            b.ellipse(base+V{1.9f,2.5f}*scale,2.61f*scale,3.15f*scale,0,color);
            b.ellipse(base+V{1.9f,2.5f}*scale,1.29f*scale,1.84f*scale,0,paper);
            if(c=='Q')L(2.6f,3.7f,4.2f,5.3f);
            break;
        case 'W':L(0,0,1,5);L(1,5,2.4f,1.92f);L(2.4f,1.92f,3.7f,5);L(3.7f,5,4.78f,.03f);break;
        case 'P':L(0,0,0,5);L(0,0,2.7f,0);L(2.7f,0,3.48f,1);L(3.48f,1,3.48f,2.5f);L(3.48f,2.5f,2.47f,3.19f);L(2.47f,3.19f,0,3.19f);break;
        case 'I':L(0,0,3.41f,0);L(0,5,3.41f,5);L(1.7f,0,1.7f,5);break;
        case '!':L(0,0,0,2.95f);L(0,5,.03f,5);break;
        }
    }
    void speak(){
        const char* text=r.dog?"WOOF!":(r.rab||r.ham?"PEEP!":"MEOW!");
        float size=p.say*(1.065f+.065f*std::sin(p.time*14.57f));
        float dir=r.fs;
        V bubble=r.head+V{dir*14.76f,-29.7f-2.6f*p.say-1.02f*std::sin(9*p.time)};
        bubble.x=std::clamp(bubble.x,-31.6f,31.6f);
        bubble.y=std::max(bubble.y,-54.4f);
        for(int i=0;i<2;i++){
            V a=mix(bubble,r.head,i?.326f:.445f)+V{dir*(i?-.45f:.55f),0};
            b.dot(a,(i?2.60f:1.97f)*size,paper);
            b.ellipse(a,(i?2.19f:1.56f)*size,(i?1.88f:1.39f)*size,.14f,ink);
            b.ellipse(a,(i?1.58f:.97f)*size,(i?1.21f:.77f)*size,.14f,paper);
        }
        b.ellipse(bubble,19.93f*size,8.08f*size,-.024f,ink);
        b.ellipse(bubble,18.88f*size,7.13f*size,-.024f,paper);
        for(int i=0;i<5;i++)
            glyph(text[i],bubble+V{-12.91f+i*6.39f,-2.46f-(i%2)*.34f}*size,1.04f*size,ink);
    }
    void sleep(){
        for(int i=0;i<3;i++){
            float q=fract(p.time/1.8f+i/3.f);
            float dozing=r.cat?sm(.63f,.995f,p.eyeSleep()):p.eyeSleep();
            float alpha=gate(0,.16f,.71f,1,q)*dozing;
            // A tiny idle eye movement must not send the Zs across the head.
            float e=r.s>.015f?-1.f:1.f;
            V a=r.head+V{e*((r.cat?16.7f:10.1f)+10*q+.74f*std::sin(tau*q)), -15.6f-14*q};
            float f=(1.62f+1.16f*q)*alpha;
            if(f<.01f)continue;
            V v=rot({f,0},-.24f),u=rot({0,f*1.2f},-.24f);
            for(int k=0;k<2;k++){
                float thick=(k?.48f:1.06f)*std::sqrt(alpha);
                Color color=k?ink:paper;
                b.stroke(a-v-u,a+v-u,thick,color,alpha);
                b.stroke(a+v-u,a-v+u,thick,color,alpha);
                b.stroke(a-v+u,a+v+u,thick,color,alpha);
            }
        }
    }
    void impact(){
        if(p.wave>0&&p.wave<1&&r.rearTap>0&&!p.edgeTap){
            // The ripple stays on the ground while the wrist withdraws.
            V center=p.pawPoint({r.s,r.c});
            float u=1-(1-p.wave)*(1-p.wave),fade=r.rearTap*(1-p.wave);
            float room=std::max(4.65f,39.f-std::abs(center.x));
            float rx=std::min(4.65f+22.f*u,room),ry=2.5f+5.6f*u;
            b.ellipse(center,rx,ry,0,ink,.11f*fade);
            V from=center+V{rx,0};
            for(int i=1;i<=26;i++){
                float a=i*tau/26;
                V to=center+V{rx*std::cos(a),ry*std::sin(a)};
                b.line(from,to,.78f,.78f,paper,.85f*fade);
                from=to;
            }
        }
        if(p.hit>.008f&&!p.edgeTap){
            V pos{};int count=0;
            for(const auto& l:r.feet)if(l.swat){pos=pos+r.screen(l.pad);++count;}
            if(count){
                pos=pos/float(count);
                if(r.rearTap>0)pos=p.pawPoint({r.s,r.c});
                float tilt=std::atan2(std::max(.35f,r.c*.86f),r.s*.85f);
                for(int j=-2;j<=2;j++){
                    V v=rot({1,0},tilt+j*.56f);
                    float length=j==0?4.62f:std::abs(j)==1?2.36f:3.58f;
                    V a=pos+v*(5.66f+.38f*p.hit+(count-1)*1.62f),z=a+v*(length*p.hit);
                    float visible=p.hit*(1-.45f*r.rearTap);
                    b.line(a,z,1.05f,.96f,paper,visible);
                    b.line(a,z,.59f,.5f,ink,visible);
                }
            }
        }
    }
    void fx(){
        if(p.load>.01f){
            V a=isGuestCat(r.type)?r.facePoint(r.fs*3.1f,-12.1f):r.facePoint(r.fs*4.72f,-5.28f);
            for(int i=0;i<9;i++){
                float ang=tau*i/9;V dir=rot({1,0},ang+r.tilt);
                float lum=1-fract(r.t*1.25f-float(i)/9);
                Color col=(r.type==Ink||isGuestCat(r.type))?paper:ink;
                b.line(a+dir*2.62f,a+dir*3.63f,.494f,.612f,col,p.load*(.15f+.85f*lum*lum),true);
            }
        }
        if(p.sleep>.001f)sleep();
        if(p.say>.01f)speak();
        if(p.hearts>.005f){
            for(int k=0;k<3;k++){
                float q=fract(p.time*.93f+k/3.f);
                float f=gate(.01f,.19f,.71f,.995f,q)*p.hearts;
                V pos=r.head+V{11.8f*std::cos(k*2.3f)+std::sin(q*7)*2,-17.7f-16.5f*q};
                heart(pos,(2.38f+q*.64f)*f,f);
            }
            for(int i=-1;i<=1;i+=2)for(int k=0;k<2;k++){
                V a=r.body+V{(14+8*std::abs(r.s)+k*2.62f)*i,-1.35f};
                b.arc(a+V{0,-6},a+V{2.45f*i,0},a+V{0,6},.316f,.24f,ink,(.47f+.21f*p.rumble)*p.hearts);
            }
        }
        if(p.stars>.005f){
            for(int i=0;i<5;i++){
                float a=tau*i/5+4.97f*p.time;
                V xy=r.head+V{-r.s*5.5f+std::cos(a)*14,-21.22f+std::sin(a)*4.94f};
                spark(xy,(1.95f+.35f*std::sin(a))*p.stars,p.stars);
            }
        }
    }
};
} // namespace ink
