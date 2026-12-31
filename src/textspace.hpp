#pragma once
#include "field.hpp"

namespace ink {
// A pet needs a clear route around the whole editor. Only a click in
// the field or the candidate strip belongs to the editor, though. Keep
// the empty corners of their bounding rectangle available for paw taps.
struct EditTargets {
    RECT control{},above{};
    bool contains(const RECT& route,POINT p)const{
        if(!usableField(route))return false;
        if(!usableField(control))return PtInRect(&route,p);
        return PtInRect(&control,p)||PtInRect(&above,p);
    }
};

// For a compact control near the bottom of the work area, allow the IME
// to open upwards. Work only with screen geometry, including negative
// desktop coordinates. Retain the ordinary route when there is room below.
inline RECT protectedText(const FieldInfo& info,POINT mouse,const RECT& work,float dpi,float size,
                          EditTargets* targets=nullptr){
    if(targets)*targets={};
    RECT field=info.field;
    int height=work.bottom-work.top;
    int pad=rnd(13*dpi);
    if(info.hasField()&&field.bottom-field.top<=height*.48f&&field.right-field.left>=30*dpi){
        InflateRect(&field,pad,pad);
        field.bottom+=rnd(54*dpi);
        const LONG depth=rnd(108*dpi);
        if(usableField(work)&&info.field.bottom>work.bottom-depth&&
           info.field.top>work.top&&info.field.top<work.bottom){
            LONG anchor=info.hasCaret()?info.caret.left:mouse.x;
            const LONG width=std::min<LONG>(work.right-work.left,rnd(384*dpi));
            const LONG left=std::clamp<LONG>(anchor-rnd(36*dpi),work.left,work.right-width);
            RECT strip{left,std::max(work.top,info.field.top-depth),left+width,info.field.top};
            if(targets)*targets={field,strip};
            field.top=std::min(field.top,strip.top-pad);
            field.left=std::min(field.left,strip.left-pad);
            field.right=std::max(field.right,strip.right+pad);
        }
        return field;
    }
    if(info.hasCaret()){
        RECT r=info.caret;
        int line=std::clamp(int(r.bottom-r.top),rnd(13*dpi),rnd(48*dpi));
        int halfWidth=rnd(std::max(335.f*dpi,2.75f*size));
        field={r.left-halfWidth,r.top-std::max(rnd(61*dpi),line*3),
               r.right+halfWidth,r.bottom-1+std::max(rnd(110*dpi),line*5)};
        if(info.hasField()){field.left=info.field.left-pad;field.right=info.field.right+pad;}
        return field;
    }
    int x=rnd(std::max(310*dpi,2.5f*size));
    int y=std::min(rnd(.24f*height),rnd(std::max(132*dpi,1.28f*size)));
    return {mouse.x-x,mouse.y-y,mouse.x+x,mouse.y+y+rnd(22*dpi)};
}

// Only the small reading area around the insertion point should trigger
// fading. A large editor rectangle is useful for routing, not for opacity.
inline RECT readingLine(const FieldInfo& info,POINT mouse,float dpi,RECT prior={}){
    if(info.hasCaret()){
        mouse={(info.caret.left+info.caret.right)/2,(info.caret.top+info.caret.bottom)/2};
    }else if(info.hasField()){
        if(usableField(prior)&&PtInRect(&info.field,{(prior.left+prior.right)/2,(prior.top+prior.bottom)/2}))
            return prior;
        if(!PtInRect(&info.field,mouse))return {};
        if(info.field.bottom-info.field.top<48*dpi)mouse.y=(info.field.top+info.field.bottom)/2;
    }else if(usableField(prior))return prior;
    int dx=rnd(54*dpi),dy=rnd(12*dpi);
    return {mouse.x-dx,mouse.y-dy,mouse.x+dx,mouse.y+dy};
}

// Measure the private, unattenuated pet bitmap. Nothing from the desktop
// or editor is sampled. Distinct enter/exit thresholds and a short hold
// keep IME changes and individual strokes from flashing the whole layer.
struct PetOpacity {
    float value=1,from=1,goal=1;
    double begin=0,holdUntil=-1;
    bool obscured=false;
    bool moving()const{return value!=goal;}
    static bool covers(RECT band,POINT origin,const Color* pixels,int width,int height,bool staying){
        if(!usableField(band))return false;
        int left=std::max(0,int(band.left-origin.x)),top=std::max(0,int(band.top-origin.y));
        int right=std::min(width,int(band.right-origin.x)),bottom=std::min(height,int(band.bottom-origin.y));
        if(left>=right||top>=bottom)return false;
        int area=int(band.right-band.left)*int(band.bottom-band.top);
        int needed=(area*(staying?3:10)+99)/100;
        if((right-left)*(bottom-top)<needed)return false;
        for(int y=top;y<bottom;++y){
            const Color* row=pixels+y*width;
            for(int x=left;x<right;++x)
                if((row[x]>>24)>=128&&--needed<=0)return true;
        }
        return false;
    }
    BYTE update(double t,bool covered,bool selecting){
        if(moving()){
            float duration=goal<from?.073f:.195f;
            float f=sm(0,duration,float(t-begin));
            value=f>=1?goal:mix(from,goal,f);
        }
        obscured=covered;
        if(covered||selecting)holdUntil=t+.082;
        float target=(covered||selecting||t<holdUntil)?.23f:1.f;
        if(target!=goal){from=value;goal=target;begin=t;}
        return BYTE(rnd(value*255));
    }
};

// Infer an input burst from session timestamps after excluding pointer
// activity. A single modifier is never enough to move a pet in a non-editor.
struct ActivityClock {
    bool initialized=false;
    DWORD stamp=0;
    int count=0;
    double last=-100,first=-100;
    bool sample(double t,DWORD tick,bool mouse){
        bool advanced=initialized&&stamp!=tick;
        stamp=tick;initialized=true;
        if(mouse){last=-100;count=0;return false;}
        if(t-last>1.05)count=0;
        if(!advanced)return false;
        if(!count)first=t;
        last=t;count=std::min(10,count+1);
        return true;
    }
};

struct Writing {
    struct Session {
        ActivityClock activity;
        HWND owner=nullptr,focus=nullptr;
        V at{};
        double pollAt=0,pointerAt=-100,clickAt=-100,askedAt=-100,checkedAt=-100,verifyAt=0;
        bool initialized=false,clicked=false,ibeam=false;
        unsigned ticket=0;
        FieldInfo field{};
        RECT box{},line{};
        EditTargets targets;
    } s;
    bool owns(POINT p)const{return s.targets.contains(s.box,p);}
    FieldProbe probe;
    HCURSOR text=LoadCursorW(nullptr,IDC_IBEAM);
    bool departed=false;
    void reset(){s=Session{};departed=false;}
    static bool intersects(const RECT& a,const RECT& b){
        return a.left<b.right&&b.left<a.right&&a.top<b.bottom&&b.top<a.bottom;
    }
    void mouseAction(double t,bool click,bool retain=false){
        s.pointerAt=t;
        s.clicked=click;s.clickAt=click?t:-100;s.pollAt=0;
        s.activity={};
        if(retain&&usableField(s.box)){
            // Invalidate the activity burst, not the geometry. A selection,
            // caret reposition or IME click is still an editing operation.
            if(click)s.verifyAt=0;
            return;
        }
        s.field={};s.ticket=0;s.box=s.line={};s.targets={};s.askedAt=-100;s.checkedAt=-100;
        s.focus=nullptr;
    }
    template<class Editor=ActiveEditor>
    RECT check(double t,POINT point,HCURSOR shape,bool shown,bool buttons,
               const Monitor& mon,float size,HWND panel,bool selecting=false){
        departed=false;
        bool inside=usableField(s.box)&&(selecting||owns(point));
        bool refresh=false;
        if(usableField(s.box)&&t>=s.verifyAt){
            s.verifyAt=t+.095;
            HWND owner=Editor::owner();
            HWND focus=Editor::focus();
            if(owner!=s.owner||(s.focus&&focus&&s.focus!=focus)){
                reset();departed=true;return {};
            }
            // Stop waking the UI Automation worker for an idle editor.
            // The cheap foreground/focus check still catches Alt+Tab.
            refresh=inside&&t-s.pointerAt<1.7;
        }
        V pos=vec(point);
        if(!s.initialized||(s.at-pos).len()>1.6f*mon.dpi){
            mouseAction(t,false,inside);s.initialized=true;s.at=pos;
        }
        if(buttons){s.pointerAt=t;return inside?s.box:RECT{};}
        if(t<s.pollAt)return s.box;
        s.pollAt=t+.031;
        LASTINPUTINFO li{sizeof(li)};
        bool input=GetLastInputInfo(&li)&&s.activity.sample(t,li.dwTime,
                        t-s.pointerAt<.075||DWORD(GetTickCount()-li.dwTime)>350);
        if(t-s.pointerAt<.075)return inside?s.box:RECT{};
        s.ibeam=shape==text;
        bool justClicked=s.clicked&&t-s.clickAt>.255&&t-s.clickAt<1.6;
        bool recent=t-s.activity.last<.65;
        if(!input&&!recent&&!justClicked&&!s.ticket&&!refresh)return s.box;
        HWND owner=Editor::owner();
        if(!owner||owner==panel||owner==GetDesktopWindow()||owner==GetShellWindow()){
            s.box=s.line={};s.targets={};s.ticket=0;return {};
        }
        if(owner!=s.owner){
            s.owner=owner;s.ticket=0;s.field={};s.box=s.line={};s.targets={};s.askedAt=-100;s.checkedAt=-100;
        }
        bool updated=s.ticket&&probe.poll(s.ticket,s.field);
        if(updated||t-s.askedAt>.55)s.ticket=0;
        if(!input&&!updated&&t-s.checkedAt<.085)return s.box;
        s.checkedAt=t;
        FieldInfo info=Editor::field();
        bool direct=info.hasField()&&info.field.bottom-info.field.top<.48f*(mon.work.bottom-mon.work.top);
        // On a web page, request only the bounds of the focused control,
        // no more than once per second even during sustained typing.
        if(!direct&&!s.ticket&&t-s.askedAt>1.&&
           (input||(justClicked&&s.ibeam)||recent||refresh)){
            s.ticket=probe.ask(owner);s.askedAt=t;
        }
        // Some code editors expose a focused edit control with a 0x0
        // rectangle and no Win32 caret. The type is still a valid hint.
        if(!direct&&s.field.edit)info.edit=true;
        if(!direct&&s.field.hasField()){
            info.field=s.field.field;
            // A native multi-line edit and some embedded web editors expose
            // only Document. Don't classify an entire web page as an editor.
            info.document=s.field.document;
            if(info.document&&recent&&PtInRect(&info.field,point)&&
               info.field.bottom-info.field.top<(mon.work.bottom-mon.work.top)*.48f)info.edit=true;
        }
        bool textHint=s.ibeam||info.edit;
        bool burst=s.activity.count>=3&&s.activity.last-s.activity.first>(shown?.14:.075);
        bool typed=recent&&(textHint||burst);
        if(inside&&(updated||direct)&&info.edit&&info.hasField()&&
           !PtInRect(&info.field,point)&&!intersects(info.field,s.box)){
            reset();departed=true;return {};
        }
        if(!typed&&!(justClicked&&info.edit)&&!(inside&&(refresh||updated)&&
           (info.hasCaret()||info.edit)))return s.box;
        if(!textHint&&exclusivePointer(point))return s.box;
        if(!direct&&!info.hasField()&&s.ticket&&t-s.askedAt<.085)return s.box;
        if(!info.hasCaret()&&info.hasField()&&!PtInRect(&info.field,point)&&
           !s.ibeam&&info.field.bottom-info.field.top>=(mon.work.bottom-mon.work.top)*.48f)return {};
        // Never drag a previously protected area along behind the mouse
        // when the field provider momentarily loses the rectangle.
        if(inside&&info.edit&&!info.hasField()&&!info.hasCaret())return s.box;
        RECT line=readingLine(info,point,mon.dpi,inside?s.line:RECT{});
        // A browser may expose only the field. Keep the first reading
        // position while picking candidates, even if the mouse moves.
        POINT anchor=usableField(line)?POINT{(line.left+line.right)/2,(line.top+line.bottom)/2}:point;
        EditTargets targets;
        RECT updatedBox=protectedText(info,anchor,mon.work,mon.dpi,size,&targets);
        if(!intersects(updatedBox,mon.work))return inside?s.box:RECT{};
        s.line=line;s.box=updatedBox;s.targets=targets;
        if(!s.focus)s.focus=Editor::focus();
        return s.box;
    }
};

struct TextSpace {
    enum Stage { Following, Leaving, Parked, Returning } stage=Following;
    V anchor{},position{},from{},destination{};
    Pose origin{},lastShown{};
    RECT reserved{};
    EditTargets targets;
    double begin=0,nudge=-1;
    float duration=0,heading=0,phase=0,returnYaw=0;
    bool actionReturn=false,routed=false;
    float turnStart=0,turnDuration=.12f,walkStart=0;
    float renderScale=1,fromScale=1,parkScale=1;
    bool away()const{return stage==Leaving||stage==Parked;}
    bool protects(V at)const{return away()&&targets.contains(reserved,point(at));}
    void keepClear(V mouse,V here,RECT box,const Pose& pose){
        // A short or narrow field may be clear already. Keep the current
        // location while the user edits instead of pursuing the caret.
        anchor=mouse;position=destination=here;reserved=box;stage=Parked;
        heading=pose.yaw;lastShown=pose;nudge=-1;actionReturn=false;
    }
    bool moving()const{return stage==Leaving||stage==Returning;}
    void reset(){*this=TextSpace{};}
    // When the pet is away, its visible heading can differ from the one
    // stored at the pointer. Adopt the visible one before aiming the wrist.
    void prepareAction(double t,Pose& pose,Motion& motion){
        if(stage==Following||actionReturn||routed)return;
        if(!motion.buttons&&t-motion.clicked>=.095&&t-motion.lastScroll>=.12)return;
        pose.yaw=motion.angle=std::remainder(lastShown.yaw+lastShown.spin-pose.spin,tau);
        motion.holdHeading();actionReturn=true;
        if(stage==Returning){
            from=position;fromScale=renderScale;begin=t;duration=.08f;
        }
    }
    static bool overlaps(V pos,float size,RECT box){
        return usableField(box)&&pos.x+size*.84f>box.left&&pos.x-size*.84f<box.right&&
               pos.y+size*.68f>box.top&&pos.y-size*.9f<box.bottom;
    }
    static V choose(V start,V mouse,float size,RECT box,RECT work){
        // Score only positions inside this monitor's work area. The closest
        // clear edge wins. Extra space below the field is left for candidates.
        float xPad=std::min(size*.78f+5,(work.right-work.left)*.48f);
        float yPad=std::min(size*.72f+5,(work.bottom-work.top)*.48f);
        const float l=work.left+xPad,r=work.right-xPad;
        const float t=work.top+yPad,b=work.bottom-yPad;
        V best=start;
        float bestCost=1.e20f;
        auto option=[&](float x,float y,float extra){
            V p{std::clamp(x,l,r),std::clamp(y,t,b)};
            float cost=(p-start).len()+extra;
            if(overlaps(p,size,box)){
                // Oversized pet or tiny display. Minimize the overlapping strip.
                float w=std::max(0.f,std::min(p.x+size*.84f,float(box.right))-std::max(p.x-size*.84f,float(box.left)));
                float h=std::max(0.f,std::min(p.y+size*.68f,float(box.bottom))-std::max(p.y-size*.90f,float(box.top)));
                cost+=100000.f+w*h+(p-mouse).len()*-.24f;
            }
            if(cost<bestCost){best=p;bestCost=cost;}
        };
        const float gap=std::max(10.f,size*.20f);
        float side=start.x>(l+r)*.5f?-1.f:1.f;
        float dx=side*size*.54f;
        option(start.x+dx,box.top-size*.68f-gap,0);
        option(box.left-size*.84f-gap,start.y,8);
        option(box.right+size*.84f+gap,start.y,8);
        option(start.x+dx,box.bottom+size*.9f+gap,32);
        option(l,t,65);option(r,t,65);option(l,b,65);option(r,b,65);
        return best;
    }
    void leave(double t,V start,V goal,V mouse,float size,const Pose& pose,Motion& motion){
        from=position=start;destination=goal;anchor=mouse;stage=Leaving;begin=t;origin=pose;
        fromScale=renderScale;nudge=-1;actionReturn=routed=false;
        V delta=destination-from;
        heading=std::atan2(delta.x,delta.y);
        // A smoothstep reaches 1.5 times its mean angular velocity. Use
        // the same 12 rad/s ceiling as the steering controller. A sleeping
        // pet gets up before pivoting; a half-turn takes longer than a nod.
        float rise=.142f*std::max(pose.sit,pose.down);
        turnStart=rise*.42f;
        turnDuration=std::max(.105f,std::abs(angleDiff(pose.yaw,heading))*.125f);
        walkStart=std::max(rise,turnStart+.51f*turnDuration);
        duration=walkStart+std::clamp(.19f+delta.len()/std::max(730.f,size*8.4f),.285f,.60f);
        phase=pose.phase;
        // Get up immediately even if the cursor had been completely idle.
        motion.woken=-100;motion.wasDown=false;motion.lastInput=t;motion.sit=0;
    }
    V place(double t,V mouse,V normal,float size,float dpi,RECT work,RECT box,
            bool resume,Pose& pose,Motion& motion,bool forceRecall=false,bool selecting=false,
            EditTargets activeTargets={}){
        if(usableField(box)){
            targets=activeTargets;
            if(away())reserved=box;
        }
        float travel=(mouse-anchor).len();
        bool recall=travel>std::max(4.f,dpi*5.f);
        if(forceRecall)resume=true;
        if(!forceRecall&&(protects(mouse)||(selecting&&away()))){
            recall=resume=false;nudge=-1;
        }else if(away()&&!resume&&overlaps(normal,size,reserved)){
            // A small nudge while typing should not put the pet back on top
            // of the current line. Let a deliberate motion clear the field.
            if(travel<18*dpi)nudge=-1;
            else if(nudge<0)nudge=t;
            recall=nudge>=0&&(t-nudge>=.22||travel>184*dpi);
        }else nudge=-1;
        if(away()&&(resume||recall)){
            stage=Returning;begin=t;from=position;origin=lastShown;fromScale=renderScale;
            phase=origin.phase;destination=normal;
            returnYaw=origin.yaw+angleDiff(origin.yaw,pose.yaw);
            duration=motion.buttons?.08f:std::clamp(.115f+(from-normal).len()/2300.f,.14f,.29f);
            motion.woken=-100;motion.wasDown=false;motion.sit=0;motion.lastInput=t;
        }
        if(stage==Returning){
            if(routed){
                // The ordinary pursuit now owns the path. Only restore
                // the temporary size reduction for a constrained editor.
                float u=sat(float(t-begin)/.215f);
                renderScale=mix(fromScale,1,sm(0,1,u));
                if(u>=1){stage=Following;renderScale=parkScale=1;routed=actionReturn=false;}
                return position=normal;
            }
            if(motion.buttons)duration=std::min(duration,.08f);
            float u=sat(float(t-begin)/duration);
            position=mix(from,normal,sm(0,1,u));
            renderScale=mix(fromScale,1,sm(0,1,u));
            if(u>=1){stage=Following;renderScale=parkScale=1;actionReturn=false;return normal;}
            if(!actionReturn&&!motion.buttons&&!pose.left&&!pose.right){
                // Blend directly into the live heading instead of adding a
                // second about-face on a short trip back to the pointer.
                float k=gate(0,.24f,.62f,1,u);
                returnYaw+=angleDiff(returnYaw,pose.yaw);
                pose.yaw=mix(origin.yaw,returnYaw,sm(0,1,u));
                pose.step=std::max(pose.step,.95f*k);
                pose.run=std::max(pose.run,.72f*k);
                float laps=std::clamp((destination-from).len()/(size*.96f),.58f,1.48f);
                float phaseHome=fract(phase+sm(0,1,u)*laps);
                float blend=sm(.71f,1,u);
                pose.phase=fract(phaseHome+std::remainder(pose.phase-phaseHome,1.f)*blend);
                float sit=1-sm(0,.29f,u);
                pose.down=origin.down*sit;pose.sleep=origin.sleep*sit;
                pose.sit=origin.sit*sit;pose.stretch=origin.stretch*sit;
            }
            lastShown=pose;
            return position;
        }
        if(!resume&&usableField(box)&&!motion.buttons){
            V start=stage==Following?normal:position;
            V testPos=stage==Leaving?destination:start;
            if(overlaps(testPos,size*parkScale,box)){
                V goal=choose(start,mouse,size,box,work);
                // Only shrink if every full-size position would cover text.
                // The DIB stays the same size during the interpolation.
                float fit=1.f;
                float smallest=std::min(1.f,std::max(.25f,22*dpi/size));
                while(fit>smallest&&overlaps(goal,size*fit,box)){
                    fit=std::max(smallest,fit*.90f);
                    goal=choose(start,mouse,size*fit,box,work);
                }
                if((stage==Following||(goal-testPos).len()>7.f*dpi||fit<parkScale-.04f)&&
                    (stage==Following||!overlaps(goal,size*fit,box)||t-begin>1.2)){
                    parkScale=fit;reserved=box;
                    if(stage!=Following)pose=lastShown;
                    leave(t,start,goal,mouse,size,pose,motion);
                }
            }
        }
        if(stage==Following)return position=normal;
        if(stage==Leaving){
            float u=sat(float(t-begin)/duration);
            float elapsed=float(t-begin);
            float progress=sm(walkStart,duration,elapsed);
            position=mix(from,destination,progress);
            renderScale=mix(fromScale,parkScale,sm(0,.8f,u));
            float stride=sat((elapsed-walkStart)/(duration-walkStart));
            float pivot=gate(.02f,.31f,.68f,1.f,(elapsed-turnStart)/turnDuration);
            float step=std::max(.38f*pivot,gate(0,.24f,.75f,1.f,stride));
            float stand=sm(0,.142f,elapsed);
            pose.down=origin.down*(1-stand);
            pose.sleep=origin.sleep*(1-stand);
            pose.sit=origin.sit*(1-stand);
            pose.stretch=origin.stretch*(1-stand);
            pose.yaw=origin.yaw+angleDiff(origin.yaw,heading)*sm(turnStart,turnStart+turnDuration,elapsed);
            pose.step=step;
            float laps=std::clamp((destination-from).len()/(size*.72f),.8f,2.75f);
            // Footwork chooses gallop and suspension from actual travel.
            // A pivot alone must not enter a flight phase for one frame.
            pose.run=0;
            pose.phase=fract(phase+progress*laps);
            if(u>=1)stage=Parked;
        }
        // Waiting beside a field continues the final step's heading.
        if(stage==Parked){
            pose.yaw=heading;
            pose.step=pose.run=0;
            // Bind new glances to the visible heading beside the field.
            // A glance still fading out from the trip must keep its shoulder.
            if(motion.gaze.speed>0&&pose.gaze.amount>0)
                motion.gaze.pose.heading=pose.gaze.heading=RestGaze::bearing(heading);
        }
        lastShown=pose;
        return position;
    }
};
} // namespace ink
