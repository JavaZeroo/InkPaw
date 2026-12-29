#pragma once
// Exercise the same input routing and final, capped layout as the desktop.
// No global input, foreground windows, hooks or user preferences are touched.
struct DesktopTrace {
    App app;
    V at{},center{};
    Pose pose;
    float size=84,px=84;
    DesktopTrace(V target,float heading,float logical=84,float dpi=1,Pet kind=releasePet(8),int mode=1){
        at=target;
        app.test=true;
        app.monitor.dpi=dpi;
        app.monitor.screen=app.monitor.work={-4600,-2700,4600,2700};
        app.config.size=int(logical);app.config.pet=kind;
        app.config.mode=mode;app.config.sound=false;app.config.shake=false;app.config.rest=2;
        app.config.maxSpeed=quickFollow;app.config.response=2;
        app.motion.start(0,at,heading);app.follow.steps.seed=111;
        size=px=logical*dpi;
    }
    void frame(double t,RECT zone={},bool loading=false,TractionMeter* meter=nullptr){
        float zoom=1;
        center=app.advancePet(t,at,size,zoom,loading,zone,pose);
        px=size*zoom*app.space.renderScale;
        if(meter)meter->observe(pose,Pet(app.config.pet),center,px,8,t);
    }
    void press(double t,bool down){app.mouseButton(t,1,down,at);}
};
