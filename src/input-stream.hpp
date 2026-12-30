#pragma once
#include "platform.hpp"

namespace ink {
// Both window coordinates (playground) and physical desktop reports feed
// this gesture in their respective spaces. Keep the furthest movement
// between frames, even when a press and release land on the same pixel.
struct PointerInput {
    double time;
    V at;
    void travel(Motion& m)const{
        if(m.buttons&&!m.isDrag)m.checkDrag(time,at);
    }
    void edge(Motion& m,int bit,bool pressed,float dpi=1)const{
        m.button(time,bit,pressed,at,dpi);
    }
    void wheel(Motion& m,float delta,bool inside=false)const{
        m.scroll(time,delta,inside);
    }
};

struct InputStream {
    double previous=-1;
    template<class Move,class Edge,class Wheel>
    void dispatch(double arrival,double start,DWORD tick,DWORD stamp,V position,WORD flags,SHORT delta,
                  Move move,Edge edge,Wheel wheel){
        // The message clock wraps at 32 bits. Keep the position, time
        // and button mask from the same report, including after a stall.
        LONG delay=std::max<LONG>(0,LONG(tick-stamp));
        previous=std::min(arrival,std::max({start,previous,arrival-.001*delay}));
        PointerInput event{previous,position};
        bool recent=delay<=TapSequence::recoveryMs;
        if(recent)move(event);
        for(int i=0;i<3;i++){
            if(recent&&(flags&(1<<(2*i))))edge(event,1<<i,true,false);
            if(flags&(2<<(2*i)))edge(event,1<<i,false,!recent);
        }
        if(recent&&(flags&(RI_MOUSE_WHEEL|RI_MOUSE_HWHEEL)))wheel(event,delta);
    }
    template<class Pending,class Edge>
    static void reconcile(Motion& motion,int editing,int observed,Pending pending,Edge edge){
        // A live poll can overtake a queued release and even another
        // press. Draw the live point, but only classify drained events.
        int changes=observed^(motion.buttons|editing);
        bool undecided=motion.buttons&&!motion.isDrag;
        bool queued=(changes||undecided)&&pending();
        motion.deferFrameDrag=queued&&undecided;
        if(!queued)for(int bit:{1,2,4})if(changes&bit)edge(bit,(observed&bit)!=0);
    }
};
} // namespace ink
