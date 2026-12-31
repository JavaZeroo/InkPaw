#pragma once
#include "platform.hpp"
#include "footwork.hpp"

namespace ink {
// All channels in the layered DIB are premultiplied, including antialiasing.
inline Color attenuate(Color p,unsigned alpha){
    unsigned a=alpha+1;
    return ((((p>>8)&0xff00ff)*a)&0xff00ff00)|((((p&0xff00ff)*a)>>8)&0xff00ff);
}
// The renderer never modifies a Windows cursor scheme. In marker mode a tiny
// second instance owns the transient Magnification API state. It restores the
// pointer on process death, loss of heartbeat, pause, or normal shutdown.
struct CursorState {
    enum : LONG { RestoreFailed=-2, Failed=-1, Starting=0, Visible=1, Hidden=2, Hiding=3 };
    static bool needsRestore(LONG state){
        return state==Hiding||state==Hidden||state==RestoreFailed;
    }
    volatile LONG wantHidden,actual,stop;
    alignas(8) volatile LONG64 beat;
};
struct Magnifier {
    HMODULE dll=nullptr;
    using Init=BOOL(WINAPI*)();
    using Show=BOOL(WINAPI*)(BOOL);
    Init init=nullptr,finish=nullptr;
    Show show=nullptr;
    bool active=false,hidden=false;
    template<class T>T get(const char* name){
        FARPROC entry=GetProcAddress(dll,name);
        T result{};static_assert(sizeof(result)==sizeof(entry));
        std::memcpy(&result,&entry,sizeof(entry));return result;
    }
    bool prepare(){
        dll=LoadLibraryExW(L"Magnification.dll",nullptr,LOAD_LIBRARY_SEARCH_SYSTEM32);
        if(!dll)return false;
        init=get<Init>("MagInitialize");finish=get<Init>("MagUninitialize");show=get<Show>("MagShowSystemCursor");
        active=init&&finish&&show&&init();return active;
    }
    bool conceal(bool enabled){
        if(hidden==enabled)return true;
        if(!active||!show(!enabled))return false;
        hidden=enabled;return true;
    }
    ~Magnifier(){if(active)finish();if(dll)FreeLibrary(dll);}
};
constexpr bool heartbeatFresh(ULONGLONG tick,ULONGLONG latest){
    return tick-latest<820;
}
// A failed show must leave hidden set. Keep the entire retry window well
// inside the heartbeat deadline, including on parent exit or shutdown.
template<class Cursor>
inline bool restoreCursor(Cursor& mag){
    for(int attempt=0;attempt<3;++attempt){
        if(attempt)::Sleep(12);
        if(mag.conceal(false))return true;
    }
    return false;
}
template<class Cursor>
inline void cursorLoop(Cursor& mag,HANDLE parent,HANDLE event,CursorState* data){
    auto report=[&](LONG state){InterlockedExchange(&data->actual,state);};
    if(!mag.prepare()){report(CursorState::Failed);return;}
    report(CursorState::Visible);
    HANDLE waits[]={parent,event};
    for(;;){
        DWORD status=WaitForMultipleObjects(2,waits,FALSE,mag.hidden?180:INFINITE);
        bool stopping=status==WAIT_OBJECT_0||status==WAIT_FAILED||data->stop;
        LONG64 latest=InterlockedCompareExchange64(&data->beat,0,0);
        bool hide=!stopping&&data->wantHidden&&heartbeatFresh(GetTickCount64(),ULONGLONG(latest));
        if(hide&&!mag.hidden){
            // If we stop responding inside the API, the parent must still
            // know a restore may be required, even after wantHidden clears.
            report(CursorState::Hiding);
            stopping=data->stop!=0;
            hide=!stopping&&data->wantHidden;
            if(hide&&!mag.conceal(true)){report(CursorState::Failed);return;}
        }
        if(!hide&&mag.hidden&&!restoreCursor(mag)){
            report(CursorState::RestoreFailed);
            return;
        }
        if(status==WAIT_FAILED){report(CursorState::Failed);return;}
        report(mag.hidden?CursorState::Hidden:CursorState::Visible);
        if(stopping)return;
    }
}
inline int watchCursor(HANDLE parent,HANDLE memory,HANDLE event){
    if(!parent||!memory||!event)return 2;
    if(GetProcessId(parent)==0||WaitForSingleObject(parent,0)!=WAIT_TIMEOUT)return 2;
    auto data=static_cast<CursorState*>(MapViewOfFile(memory,FILE_MAP_WRITE,0,0,sizeof(CursorState)));
    if(!data)return 3;
    {
        Magnifier mag;
        cursorLoop(mag,parent,event,data);
    }
    const bool ok=data->actual==CursorState::Visible;
    UnmapViewOfFile(data);
    CloseHandle(event);CloseHandle(memory);CloseHandle(parent);
    return ok?0:4;
}
// The preference describes the next pointer mode. Only the helper or the
// recovery call can confirm the result of restoring the current pointer.
struct PointerFeedback {
    enum State { None, Retry, Restored } state=None;
    bool pending()const{return state==Retry;}
    const wchar_t* action()const{return pending()?L"重试恢复指针":L"恢复系统指针";}
    const wchar_t* text()const{
        return pending()?L"尚未确认系统指针已恢复，请重试。":state==Restored?L"已恢复系统指针。":L"";
    }
    bool update(bool unconfirmed,bool system,bool requested){
        State next=unconfirmed?Retry:system&&(requested||state!=None)?Restored:None;
        if(state==next)return false;
        state=next;return true;
    }
};
struct PointerGuard {
    HANDLE child=nullptr,event=nullptr,memory=nullptr;
    CursorState* data=nullptr;
    bool failed=false,restorePending=false;
    ULONGLONG awaiting=0;
    template<class Cursor>
    bool recover(Cursor& emergency){
        if(!restorePending)return true;
        // A fresh API instance cannot infer what the helper already hid.
        if(emergency.prepare()){
            emergency.hidden=true;
            restorePending=!restoreCursor(emergency);
        }
        if(restorePending)failed=true;
        return !restorePending;
    }
    void retry(){
        Magnifier emergency;
        failed=!recover(emergency);
    }
    bool launch(){
        if(failed||restorePending)return false;
        if(data)return true;
        SECURITY_ATTRIBUTES sa{sizeof(sa),nullptr,TRUE};
        HANDLE parent=nullptr;
        bool ok=DuplicateHandle(GetCurrentProcess(),GetCurrentProcess(),GetCurrentProcess(),&parent,
                SYNCHRONIZE|PROCESS_QUERY_LIMITED_INFORMATION,TRUE,0)!=FALSE;
        if(!ok)return false;
        event=CreateEventW(&sa,FALSE,FALSE,nullptr);
        memory=CreateFileMappingW(INVALID_HANDLE_VALUE,&sa,PAGE_READWRITE,0,sizeof(CursorState),nullptr);
        if(memory)data=static_cast<CursorState*>(MapViewOfFile(memory,FILE_MAP_WRITE,0,0,sizeof(CursorState)));
        HANDLE inherit[]={parent,memory,event};
        SIZE_T bytes=0;
        InitializeProcThreadAttributeList(nullptr,1,0,&bytes);
        std::vector<BYTE> temp(bytes);
        STARTUPINFOEXW si{};si.StartupInfo.cb=sizeof(si);
        si.lpAttributeList=reinterpret_cast<LPPROC_THREAD_ATTRIBUTE_LIST>(temp.data());
        bool init=bytes&&InitializeProcThreadAttributeList(si.lpAttributeList,1,0,&bytes);
        ok=data&&event&&init&&UpdateProcThreadAttribute(si.lpAttributeList,0,PROC_THREAD_ATTRIBUTE_HANDLE_LIST,
                            inherit,sizeof(inherit),nullptr,nullptr);
        wchar_t path[32768]{};DWORD n=GetModuleFileNameW(nullptr,path,DWORD(std::size(path)));
        if(n==0||n>=std::size(path))ok=false;
        if(ok){
            wchar_t handles[192]{};
            swprintf(handles,std::size(handles),L" --pointer-guard %llu %llu %llu",
                (unsigned long long)parent,(unsigned long long)memory,(unsigned long long)event);
            std::wstring line=std::wstring(L"\"")+path+L"\""+handles;
            PROCESS_INFORMATION proc{};
            ok=CreateProcessW(path,line.data(),nullptr,nullptr,TRUE,CREATE_NO_WINDOW|EXTENDED_STARTUPINFO_PRESENT,
                              nullptr,nullptr,&si.StartupInfo,&proc);
            if(ok){CloseHandle(proc.hThread);child=proc.hProcess;}
        }
        if(init)DeleteProcThreadAttributeList(si.lpAttributeList);
        CloseHandle(parent);
        if(!ok){close();failed=true;}
        return ok;
    }
    bool request(bool hide){
        if(!hide&&!data)return !restorePending;
        if(hide&&!launch()){failed=true;return false;}
        if(!data)return !hide;
        if(data->actual<0||WaitForSingleObject(child,0)!=WAIT_TIMEOUT){
            failed=true;close();return !hide&&!restorePending;
        }
        ULONGLONG tick=GetTickCount64();
        if(data->actual==(hide?CursorState::Hidden:CursorState::Visible))awaiting=0;
        else if(!awaiting||bool(data->wantHidden)!=hide)awaiting=tick;
        else if(tick-awaiting>900){
            failed=true;close();return !hide&&!restorePending;
        }
        if(hide)InterlockedExchange64(&data->beat,LONG64(tick));
        LONG old=InterlockedExchange(&data->wantHidden,hide?1:0);
        if(old!=LONG(hide)||(hide&&data->actual==CursorState::Visible))SetEvent(event);
        return !hide||!failed;
    }
    void close(){
        Magnifier emergency;
        closeWith(emergency);
    }
    template<class Cursor>
    void closeWith(Cursor& emergency){
        if(data&&event){InterlockedExchange(&data->stop,1);SetEvent(event);}
        if(child){
            // Read the final acknowledgement *after* waiting. A request to
            // show the cursor is not proof that the system accepted it.
            WaitForSingleObject(child,320);
            if(data&&CursorState::needsRestore(data->actual)){
                restorePending=true;
                recover(emergency);
            }
            CloseHandle(child);
        }
        if(data)UnmapViewOfFile(data);
        if(memory)CloseHandle(memory);
        if(event)CloseHandle(event);
        child=memory=event=nullptr;data=nullptr;awaiting=0;
    }
    ~PointerGuard(){close();}
};

// Only-pet mode gets a temporary guide during a long chase. Independent
// thresholds keep the guide from flickering near the end of a stride.
struct PointerCue {
    bool trailing=false;
    double settled=-100;
    int mode=0;
    float alpha=1,pulse=0;
    bool down=false;
    void update(double t,int style,const Motion& m,V at,V tip,float size,bool held=false){
        float distance=(tip-at).len();
        if(!trailing&&distance>size*.85f)trailing=true;
        if(trailing&&distance<size*.42f){trailing=false;settled=t;}
        float age=float(t-m.clicked);
        // A short click may be released before this paint. Keep its
        // highlight for a few frames, without delaying the next action.
        down=held||m.buttons||age<(style==3?.10f:.044f);
        bool signal=(m.clickResponse!=Motion::Strike||m.edgeTap||m.joined>=0)&&age>=0&&age<.238f;
        pulse=signal?sm(0,.238f,age):0;
        if(signal&&m.joined>=0){
            float finish=sm(0,.058f,float(t-m.joined));
            pulse=finish<1?mix(pulse,1.f,finish):0;
        }
        float linger=1-sm(0,.132f,float(t-settled));
        alpha=(style!=3||down||trailing)?1.f:std::max(linger,signal?1-sm(.134f,.238f,age):0.f);
        mode=markerFor(style,down||(style==3&&alpha>.005f));
    }
};

// A marker is always positioned at the unsmoothed system hot spot. Only the
// pet has inertia, so a missed frame cannot change Windows hit testing.
struct Marker {
    Layer layer;
    Canvas canvas;
    int mode=-1,pressed=-1,span=0,opacity=-1,ripple=-1;
    POINT previous{LONG_MIN,LONG_MIN};
    float paintedScale=0;
    int paintedColor=-1;
    static int diameter(float dpi,MarkerStyle look={}){
        return 2*std::max(8,rnd(dpi*look.scale()*13))+1;
    }
    // Mode zero paints only a ripple under the native system cursor.
    static void raster(Canvas& canvas,Color* pixels,int n,float dpi,int mode,bool down,int fade,float pulse,MarkerStyle look={}){
        canvas.begin(pixels,n,n,dpi*look.scale(),{n*.5f,n*.5f});
        Color accent=look.accent();
        Color pressed=look.color?tint(accent,0x152036,.36f):0xff8b3c;
        Color light=0xfffdf7,dark=0x17141c;
        if(pulse>0){
            const float radius=mix(4.5f,11.65f,pulse);
            V v{radius,0};
            for(int i=1;i<=28;i++){
                V next=forward(tau*i/28.f+pi*.5f)*radius;
                canvas.line(v,next,.95f,.95f,look.color?accent:0xf49419,(1-pulse)*.95f);
                v=next;
            }
        }
        if(mode==1){
            canvas.dot({},4.65f,light);
            canvas.dot({},3.4f,dark);
            canvas.dot({},2.15f,down?pressed:accent);
        }else if(mode==2){
            for(int pass=0;pass<2;pass++){
                float add=pass?0:1.35f;
                Color ink=look.color?tint(accent,dark,.23f):dark;
                Color rgb=pass?(down?(look.color?pressed:0xe88627):ink):light;
                canvas.ellipse({0,0},4.6f+add,3.25f+add,0,rgb);
                for(int side:{-1,1}){
                    canvas.ellipse({side*1.89f,-5.03f},1.64f+add,2.21f+add,side*.16f,rgb);
                    canvas.ellipse({side*5.43f,-2.97f},1.47f+add,1.96f+add,side*.63f,rgb);
                }
            }
            canvas.dot({},1.28f,look.color?light:0xffc554);
        }
        if(fade!=255)for(int j=0;j<n*n;j++)
            pixels[j]=attenuate(pixels[j],unsigned(fade));
    }
    bool draw(POINT pt,int which,float dpi,bool down,float visibility=1,float pulse=0,MarkerStyle look={}){
        int n=diameter(dpi,look);
        int fade=rnd(sat(visibility)*255),wave=rnd(sat(pulse)*240);
        bool paint=span!=n||mode!=which||pressed!=int(down)||opacity!=fade||ripple!=wave||
                   paintedColor!=look.color||paintedScale!=dpi*look.scale();
        if(!layer.window&&!layer.create())return false;
        if(!layer.frame.resize(n,n))return false;
        if(paint){
            mode=which;pressed=down;span=n;opacity=fade;ripple=wave;
            paintedColor=look.color;paintedScale=dpi*look.scale();
            raster(canvas,layer.frame.pixels,n,dpi,which,down,fade,pulse,look);
        }
        if(paint||pt.x!=previous.x||pt.y!=previous.y||!layer.visible){
            POINT target{pt.x-span/2,pt.y-span/2};
            bool moved=!paint&&layer.visible&&
                SetWindowPos(layer.window,nullptr,target.x,target.y,0,0,
                    SWP_NOSIZE|SWP_NOACTIVATE|SWP_NOZORDER|SWP_NOOWNERZORDER|SWP_NOSENDCHANGING);
            if(!moved&&!layer.present(target))return false;
            previous=pt;
        }
        return true;
    }
};

// Only a sustained drag can move the shoulders around the planted front feet.
// A tap aims the wrist from the current position without retargeting the body.
struct Follow {
    // The desktop has the same projected stop even at the display edge.
    // The enclosed settings playground must fit inside its own canvas.
    enum Bounds { Desktop, Enclosed };
    Bounds bounds=Desktop;
    Follow()=default;
    explicit Follow(Bounds area):bounds(area){}
    Footwork steps;
    Pursuit pursuit;
    V offset{},rate{};
    float gripWeight=0;
    V gripPoint{};
    bool hadGrip=false;
    bool started=false,between=false;
    double last=0;
    void reset(){started=between=hadGrip=false;offset=rate={};gripWeight=0;steps.reset();pursuit.reset();}
    void changeScreen(){
        started=hadGrip=false;offset=rate={};
        if(pursuit.ready&&steps.last>=0){
            pursuit.center=pursuit.target=steps.previous;
            pursuit.velocity=pursuit.targetVelocity={};pursuit.behind=true;
        }
    }
    void aim(Pose& p,V at,V center,float size,const Monitor& mon)const{
        if(bounds==Desktop){p.aim(at,center,size);return;}
        V low{float(mon.screen.left),float(mon.screen.top)};
        V high{float(mon.screen.right),float(mon.screen.bottom)};
        p.aim(at,center,size,(low-center)*(56.f/size),(high-center)*(56.f/size));
    }
    // Text avoidance, popup scaling and monitor changes happen after the
    // spring. Apply the same constraint to that final route. Never ask
    // the feet to keep pace with an unbounded interpolation.
    V finish(double t,V desired,V at,Pose& p,const Monitor& mon,float size,Pet kind,bool following=true,bool retarget=true){
        V center=desired;
        between=false;
        if(steps.last>=0&&steps.animal==kind&&t>=steps.last){
            float dt=std::clamp(float(t-steps.last),.00001f,.09f);
            V delta=center-steps.previous;
            float d=delta.len();
            if(d>.0001f){
                float cap=size*RunningGait::travelBudget(p.maxPace,dt,forward(p.yaw),delta/d);
                if(!p.gripping){
                    float rest=std::max({p.down,p.paw,p.fall,p.ball,p.purr});
                    cap*=1-sm(.05f,.60f,rest);
                    cap*=1-sm(.07f,.24f,p.sit);
                }
                if(p.ball>0)cap*=1-sm(.001f,.10f,p.ball);
                if(d>cap+.0001f){
                    center=steps.previous+delta*(cap/d);
                    between=true;
                    if(following){
                        pursuit.center=center; pursuit.behind=true;
                        pursuit.velocity=(center-steps.previous)/dt;
                    }
                }
                if(between||!following){
                    float rate=(center-steps.previous).len()/(size*dt);
                    float walk=sm(.03f,1.05f,rate)*(1-std::max({p.down,p.paw,p.fall,p.ball,p.drag}));
                    p.step=std::max(p.step,walk);
                }
            }
        }
        if(retarget&&(p.left||p.right))aim(p,at,center,size,mon);
        pursuit.tip=center+restingTip(forward(p.yaw))*(size/56);
        pursuit.validTip=true;
        pursuit.edgeDock=pursuit.edgeDock&&following&&!between&&!pursuit.behind;
        steps.place(t,center,size,p,kind);
        pursuit.tipTime=t;
        pursuit.support=0;
        if(following)for(int i=0;i<4;i++)
            if(p.ground.contact[i].support)pursuit.support|=1u<<i;
        pursuit.scoopTravel=steps.pins.scoopTravel;
        return center;
    }
    Pose sample(Motion& m,double t,V at,float dpi,bool busy,float size,int preference){
        pursuit.choose(preference,m.sit,size);
        return m.update(t,at,dpi,busy,size,pursuit);
    }
    V next(double t,V at,Pose& pose,const Monitor& mon,float size,Pet kind,bool placeFeet=true){
        float dt=std::clamp(float(t-last),.00001f,.09f);last=t;
        float k=size/56.f;
        float fx=std::sin(pose.yaw),fy=std::cos(pose.yaw);
        // Aim the feet at the pointer. Facing up foreshortens the ground
        // plane; it must not flip the entire body below the hot spot.
        V path=mix(V{fx,fy},pose.lead,pose.moving);
        V goal=restingTip(path)*-1.f;
        goal.x-=1.1f*path.x*pose.run;
        float close=pose.drag;
        V rawGrip=goal;pose.gripOffset={};
        if(close>.001f){
            Pose grip=pose;grip.strike({});
            Rig r(grip,kind);V point{};int n=0;
            for(const auto& foot:r.feet)if(foot.front){
                point=point+r.screen(foot.pad);n++;
            }
            if(n)rawGrip=point*(-1.f/n)-V{fx,fy}*4.f;
        }
        V base=at;
        // The preview has a physical frame. Do not apply this clamp to
        // desktop coordinates, even at the top or across two displays.
        float half=0,up=0,down=0;
        if(bounds==Enclosed){
            bool cat=isCat(kind);
            float side=kind==Doxie?47.f:wideFace(kind)?45.5f:cat?41.5f:43.f;
            half=std::max({side,mix(side,cat?57.f:56.f,pose.run),
                mix(side,55.f,pose.say),mix(side,54.f,pose.fall)});
            up=cat?std::max({54.f,47.f+8.f*pose.hearts,46.f+18.f*sm(0,.76f,pose.say)})
                  :std::max({47.f,47.f+7.f*pose.hearts,46.f+17.f*pose.say});
            down=38.f+6.f*pose.fall+(cat?2.f*pose.ball:0.f);
        }
        auto safe=[&](V off){
            if(bounds==Desktop)return off;
            auto edge=[](float rel,float low,float high){
                return low>high?(low+high)*.5f:std::clamp(rel,low,high);
            };
            float x=half*k+1.5f;
            return V{edge(base.x+off.x,mon.screen.left+x,mon.screen.right-x),
                     edge(base.y+off.y,mon.screen.top+up*k+1.5f,mon.screen.bottom-down*k-1.5f)}-base;
        };
        if(bounds==Enclosed&&close>.001f){
            // A screen clamp can put the wrists far from the hot spot even
            // after the body reaches the constrained goal. Keep walking
            // until the grip is attainable, then blend back into the pull.
            V contact=rawGrip*k;
            float miss=(contact-safe(contact)).len()/size;
            float attainable=1-sm(.01f,.41f,miss);
            close*=attainable;
            if(pose.gripping&&attainable<.5f)pose.chasingGrip=true;
        }
        V to=mix(goal,rawGrip,close)*k;
        base=at-pose.trail*(k*(1-close));
        to=safe(to);
        // Record the constraint, not just the distance to the pointer.
        // A pet waiting at a preview boundary has finished its approach.
        pursuit.edgeDock=bounds==Enclosed&&close<.001f&&pose.moving<.01f&&(to-goal*k).len()>.1f*mon.dpi;
        if(!started){offset=to;started=true;}
        // Let the shoulders turn around a planted grip. Filtering the
        // fully constrained paw a second time would make it slide on reversal.
        float kFollow=mix(44.f,156.f,close);
        float free=std::exp(-kFollow*dt)*(1-sm(.72f,.98f,close));
        V diff=offset-to,impulse=(rate+diff*kFollow)*dt;
        V desired=to+(diff+impulse)*free;
        rate=(rate-impulse*kFollow)*free;
        offset=safe(desired);
        if(std::abs(offset.x-desired.x)>.01f)rate.x=0;
        if(std::abs(offset.y-desired.y)>.01f)rate.y=0;
        V desiredCenter=base+offset;
        if(pursuit.bodySize<=0)pursuit.choose(autoFollow,pose.sit,size/mon.dpi);
        // Only a completed grip has to be put down. New travel takes
        // priority, including releases while chasing a distant pointer.
        if(hadGrip&&(at-gripPoint).len()>5.f*mon.dpi)hadGrip=false;
        V center=pursuit.place(desiredCenter,dt,mon.dpi,pose,hadGrip&&!pose.gripping);
        if(pose.gripping||pose.drag>.001f){
            // Close the gap by braking first. Reach through the last
            // fraction of a stride, even if the object stopped suddenly.
            // Releasing before arrival must not bring back a hidden grip.
            float miss=std::max((desiredCenter-center).len(),(at+rawGrip*k-center).len());
            float want=pose.gripping?pose.drag*(1-sm(.012f,.77f,miss/size)):
                                       std::min(pose.drag,gripWeight);
            gripWeight=std::clamp(want,gripWeight-dt/.082f,gripWeight+dt/.064f);
            float ratio=std::min(1.f,gripWeight/std::max(.0001f,pose.drag));
            pose.drag*=ratio;pose.stretch*=ratio;pose.pull*=ratio;
            if(pose.gripping){
                float chase=sm(.01f,.29f,(desiredCenter-center).len()/size);
                pose.step=std::max(pose.step,chase*(1-pose.drag)*(1-pose.paw));
                // A one-pixel report can exceed a single frame's stride at
                // high refresh rates. Reach with the wrists only. The hips
                // and supporting rear paws stay on their constrained path.
                float extend=sm(.965f,.994f,pose.drag)*(1-sm(.026f,.061f,miss/size));
                pose.gripOffset=(at+rawGrip*k-center)*(extend/k);
            }
        }else gripWeight=0;
        if(pose.gripping){hadGrip=pose.drag>.96f;gripPoint=at;}
        else if(!pursuit.behind&&pose.drag<.001f)hadGrip=false;
        pose.bounding=pursuit.behind&&(pursuit.target-center).len()>size*1.55f;
        if(placeFeet)return finish(t,center,at,pose,mon,size,kind);
        if(pose.left||pose.right)aim(pose,at,center,size,mon);
        return center;
    }
};
} // namespace ink
