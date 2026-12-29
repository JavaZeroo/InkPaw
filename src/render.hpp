#pragma once
#include "effects.hpp"
#include "keyprops.hpp"

namespace ink {
struct Artist {
    Canvas canvas;
    void paint(Color* dst,int width,int height,float size,V center,const Pose& pose,const Style& style=Style{},bool extras=true,bool reuse=false){
        canvas.begin(dst,width,height,size/56.f,center,reuse);
        Rig rig(pose,style.pet);
        Animal pet(canvas,rig,style);
        Effects effects{canvas,rig,pose};
        bool contact=extras&&(pose.hit>.008f||(pose.wave>0&&pose.wave<1));
        // In rear views the body naturally occludes the landing and ripple.
        if(contact&&rig.rearTap>0)effects.impact();
        bool keys=extras&&pose.keys.visible();
        if(keys)KeyProps{canvas,rig,style.mail}.paint(true);
        pet.paint();
        if(contact&&rig.rearTap==0)effects.impact();
        if(extras)effects.fx();
        if(keys)KeyProps{canvas,rig,style.mail}.paint(false);
    }
};
}
