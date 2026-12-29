#include "render.hpp"
#include <cstdio>
using namespace ink;
int main(){
    const char *name[]={"stay","sleep","busy","voice","wheel","purr","dizzy","demo","dragEnd"};
    puts("action,dir,maxYawDeg,faceErrorDeg");
    for(int i=0;i<9;++i)for(int dir=-8;dir<8;++dir){
        Motion motion;
        V mouse{550,360};motion.start(0,mouse);
        motion.angle=pi*dir/8;motion.resetAim(mouse);motion.rest=i==1?2:12;
        float start=motion.angle;
        if(i==3)motion.voice(0);
        if(i==4)motion.scroll(0,120);
        if(i==5||i==6)motion.shake(0,i==5?Purr:Dizzy);
        if(i==7)motion.trigger(0,Call);
        if(i==8){
            motion.button(0,1,true,mouse);
            for(int j=1;j<=120;++j){
                mouse=mouse+forward(start)*1.5f;
                motion.update(j/120.,mouse);
            }
            motion.button(1,1,false,mouse);
            start=motion.angle;
        }
        float worst=0,face=0;
        for(int frame=1;frame<=120*(i==0?3:i==1?5:i==4?1:i==3||i==7?1:4);++frame){
            auto pose=motion.update((i==8?1.:0.)+frame/120.,mouse,1,i==2);
            Rig actor(pose,Ink);
            worst=std::max(worst,std::abs(angleDiff(start+pose.spin,actor.yaw)));
            auto neutral=pose;
            neutral.yaw=start+pose.spin;neutral.spin=0;
            neutral.sit=neutral.down=neutral.load=neutral.meow=neutral.fall=neutral.ball=0;
            Rig reference(neutral,Ink);
            face=std::max(face,std::abs(angleDiff(reference.face,actor.face)));
        }
        printf("%s,%d,%.4f,%.4f\n",name[i],dir,worst*180/pi,face*180/pi);
    }
}
