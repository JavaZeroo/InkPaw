#pragma once
#include "motion.hpp"

namespace ink {
// Reactions are offsets on the head and front paws. They do not change
// steering, cursor targeting, the gait clock, the idle timer or the text zone.
struct KeyPose {
    float rise=0,cant=0,ears=0,shut=0,focus=0,spread=0;
    float reach=0,press=0,side=1;
    void add(const KeyCue& cue,float strength){
        float w=cue.weight*strength;
        if(w<.0001f)return;
        float s=cue.side,u=cue.u;
        switch(cue.action){
        case Shortcut::Copy:{
            float scoop=gate(0,.15f,.19f,.39f,u),lift=gate(.2f,.45f,.58f,.86f,u);
            rise+=w*(3.25f*lift-2.21f*scoop);
            cant+=s*w*(.118f*scoop-.17f*lift);
            ears+=w*(scoop-1.6f*lift);
            break;
        }
        case Shortcut::Paste:{
            float tap=gate(.28f,.46f,.54f,.73f,u);
            side=s;reach+=w*gate(.025f,.29f,.61f,.90f,u);press+=w*tap;
            rise+=w*(1.56f*gate(.07f,.23f,.27f,.40f,u)-2.62f*tap);
            cant+=s*.147f*w*tap;
            ears+=1.72f*w*tap;
            shut=std::max(shut,.83f*tap*w);
            break;
        }
        case Shortcut::Cut:{
            float snip=gate(.19f,.33f,.40f,.52f,u);
            rise+=w*(.97f-3.81f*snip);
            cant+=s*w*(.28f*snip-.12f);
            shut=std::max(shut,snip*w);ears+=w*(1.8f*snip-.8f);
            break;
        }
        case Shortcut::Save:{
            float beat=gate(.23f,.39f,.45f,.66f,u);
            rise+=w*(1.88f-3.94f*beat);cant-=s*w*.095f*(1-beat);
            shut=std::max(shut,w*gate(.22f,.36f,.47f,.61f,u));
            ears+=w*(1.95f*beat-1.25f);break;
        }
        case Shortcut::Undo:case Shortcut::Redo:{
            float dir=cue.action==Shortcut::Undo?-1.f:1.f;
            float a=tau*sm(.03f,.90f,u);
            cant+=dir*w*.259f*std::sin(a);
            rise+=w*1.38f*(1-std::cos(a));
            ears+=w*1.16f*std::cos(a);break;
        }
        case Shortcut::SelectAll:
            spread+=w*gate(.05f,.34f,.65f,.95f,u);
            rise+=w*2.86f*gate(.04f,.30f,.64f,.93f,u);
            ears-=w*1.45f;focus+=.36f*w;break;
        case Shortcut::Find:
            cant+=w*s*(.23f-.43f*sm(.29f,.76f,u));
            focus+=w;rise+=w*(1.92f*std::sin(u*pi)-.67f);
            ears-=1.6f*w;break;
        default:break;
        }
    }
    void apply(const Pose& p){
        float w=(1-p.ball)*(1-p.fall)*(1-.85f*p.drag)*(1-.65f*p.step);
        add(p.keys.previous,w);add(p.keys.current,w);
        float free=(1-p.down)*(1-p.stretch)*(1-p.drag)*(1-sm(0,.4f,p.step));
        // A tap owns the wrists through its landing. Fade the prop's
        // reach on either side of it instead of switching at clip expiry.
        free*=1-sm(0,.92f,std::max({p.paw,p.lift,p.reach}));
        reach*=free;press*=free;spread*=free;
        rise*=1-.64f*p.sleep;cant*=1-.62f*p.sleep;
    }
};
} // namespace ink
