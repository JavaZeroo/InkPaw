#pragma once
#include "playground.hpp"
#include "theme-control.hpp"
#include <oleacc.h>

namespace ink {
namespace gd=Gdiplus;
struct Box {
    float x,y,w,h;
    bool hasPoint(V p)const{return p.x>=x&&p.x<x+w&&p.y>=y&&p.y<y+h;}
    float cx()const{return x+w*.5f;}
    float cy()const{return y+h*.5f;}
};
constexpr Color graphite=0x212125,quiet=0x726f6b,faint=0xdedbd6,amber=0xffc14d,paper=0xfffefa;
struct Painter {
    gd::Graphics g;
    gd::FontFamily family{L"Microsoft YaHei UI"};
    bool high=false;
    Color ink=0xff000000,page=0xffffffff,accent=0xff003a8f;
    static Color systemColor(int index){
        COLORREF c=GetSysColor(index);
        return 0xff000000u|(GetRValue(c)<<16)|(GetGValue(c)<<8)|GetBValue(c);
    }
    Painter(HDC dc,float dpi,bool contrast=false,bool system=false):g(dc),high(contrast||system){
        if(system){
            ink=systemColor(COLOR_WINDOWTEXT);page=systemColor(COLOR_WINDOW);
            accent=systemColor(COLOR_HIGHLIGHT);
        }
        g.SetPageUnit(gd::UnitPixel);
        g.SetSmoothingMode(gd::SmoothingModeAntiAlias);
        g.SetTextRenderingHint(gd::TextRenderingHintAntiAliasGridFit);
        g.ScaleTransform(dpi,dpi);
    }
    static gd::Color rgb(Color c){return gd::Color(0xff000000|c);}
    void frame(Box box,bool focused=false){
        gd::Pen outside(rgb(high?page:0xffffff),4.5f);
        gd::Pen inside(rgb(high?ink:0x145884),focused?2.4f:1.2f);
        if(focused)g.DrawRectangle(&outside,box.x,box.y,box.w,box.h);
        g.DrawRectangle(&inside,box.x,box.y,box.w,box.h);
    }
    void contrastButton(Box box,bool selected,bool hover){
        fill(box,selected?ink:page,8,ink,hover?2.8f:1.25f);
    }
    void fill(Box a,Color color,float radius=0,Color outline=0,float width=1.f){
        gd::SolidBrush brush(rgb(color));
        if(radius<=0){g.FillRectangle(&brush,a.x,a.y,a.w,a.h);return;}
        float d=std::min(std::min(a.h,a.w),radius*2);
        gd::GraphicsPath path;
        path.AddArc(a.x,a.y,d,d,180.f,90.f);path.AddArc(a.x+a.w-d,a.y,d,d,270.f,90.f);
        path.AddArc(a.x+a.w-d,a.y+a.h-d,d,d,0.f,90.f);path.AddArc(a.x,a.y+a.h-d,d,d,90.f,90.f);
        path.CloseFigure();g.FillPath(&brush,&path);
        if(outline){gd::Pen pen(rgb(outline),width);g.DrawPath(&pen,&path);}
    }
    void disk(float x,float y,float r,Color c){
        gd::SolidBrush brush(rgb(c));g.FillEllipse(&brush,x-r,y-r,2*r,2*r);
    }
    void ring(float x,float y,float r,Color c,float w=1.f){
        gd::Pen pen(rgb(c),w);g.DrawEllipse(&pen,x-r,y-r,2*r,2*r);
    }
    void line(float x,float y,float x1,float y1,Color c,float thick=1.5f){
        gd::Pen pen(rgb(c),thick);pen.SetStartCap(gd::LineCapRound);pen.SetEndCap(gd::LineCapRound);
        g.DrawLine(&pen,x,y,x1,y1);
    }
    void tri(V a,V b,V c,Color color){
        gd::PointF pts[]={{a.x,a.y},{b.x,b.y},{c.x,c.y}};
        gd::SolidBrush brush(rgb(color));g.FillPolygon(&brush,pts,3);
    }
    void spark(float x,float y,float r,Color col){
        gd::GraphicsPath path;
        path.AddBezier(x-r,y,x-.26f*r,y+.06f*r,x-.07f*r,y+.24f*r,x,y+r);
        path.AddBezier(x,y+r,x+.08f*r,y+.27f*r,x+.28f*r,y+.07f*r,x+r,y);
        path.AddBezier(x+r,y,x+.28f*r,y-.07f*r,x+.08f*r,y-.27f*r,x,y-r);
        path.AddBezier(x,y-r,x-.07f*r,y-.24f*r,x-.26f*r,y-.06f*r,x-r,y);
        gd::SolidBrush brush(rgb(col));g.FillPath(&brush,&path);
    }
    void label(const wchar_t* str,Box box,float px,Color col=graphite,bool bold=false,int align=0,bool inverse=false){
        if(high)col=inverse?page:ink;
        gd::Font font(family.GetLastStatus()==gd::Ok?&family:gd::FontFamily::GenericSansSerif(),
            px,bold?gd::FontStyleBold:gd::FontStyleRegular,gd::UnitPixel);
        gd::SolidBrush brush(rgb(col));
        gd::StringFormat fmt;fmt.SetLineAlignment(gd::StringAlignmentCenter);
        fmt.SetAlignment(align==0?gd::StringAlignmentNear:align==1?gd::StringAlignmentCenter:gd::StringAlignmentFar);
        fmt.SetFormatFlags(gd::StringFormatFlagsNoWrap);
        g.DrawString(str,-1,&font,gd::RectF(box.x,box.y,box.w,box.h),&fmt,&brush);
    }
    void picture(Surface& image,Box box){
        gd::Bitmap bitmap(image.width,image.height,4*image.width,PixelFormat32bppPARGB,(BYTE*)image.pixels);
        g.SetInterpolationMode(gd::InterpolationModeHighQualityBicubic);
        g.DrawImage(&bitmap,gd::RectF(box.x,box.y,box.w,box.h),0.f,0.f,float(image.width),float(image.height),gd::UnitPixel);
    }
};
struct PanelAccess;
struct Panel {
    static constexpr int W=764,H=536,leftW=284;
    static constexpr UINT Invoke=WM_APP+58;
    enum Id { No=0,Prev=1,Play,Next,Timeline,Tab1=10,Tab2,Tab3,Tab4,Tab5,
              Pet1=20,Size=30,Mode1=32,Outline=40,Shadow,Eyes1=43,
              Clip1=50,Dir1=70,Slow1=80,Bones=84,Rate1=90,Rest1=100,Feel1=106,
              Sounds=110,ShakeIt,VolumeIt,Reset,Pause,Exit,Hide,AvoidText,RollIt,Key1=120,Field=130,Play1=140,KeyFx=159,Shortcut1=160,Speed1=172,Slower=176,Faster,
              FadeText=180,SleepEyes,MarkerEdit,MarkerDone,EditDot,EditPaw,MarkerReset,
              Work1=190,MarkSize1=195,MarkColor1=200,KeyToggle1=210,
              Guide=220,TryDot,TryPaw,ApplyTrial,RestoreArrow,Privacy,Report,License,Credits,Feedback,Continue,AlternateKey,
              Rules=240,MailTry,MailApply,MailBack,MailOff,MailSit,MailWalk,MailCopy,ImportTheme,DefaultTheme,
              MailPrev,MailNext,MailPaste,ToggleRule };
    struct Hit {int id;Box box;std::wstring name;LONG role,state;};
    PanelAccess* reader=nullptr;
    LRESULT accessible(WPARAM token);
    ~Panel();
    static constexpr int tracks[]={Idle,Walk,Run,Sit,Loading,Lie,Sleep,Wake,Left,Right,Both,Dizzy,Purr,Stretch,Call,Roll};
    std::vector<Hit> hits;
    HWND window=nullptr;
    Surface base,thumb,buffer,preview,toy,mark;
    Canvas markerCanvas;
    Canvas toyCanvas;
    float toyDpi=0,toyAngle=0,toyThread=1;
    Playground game;
    Artist mini,iconArtist;
    float dpi=1,angle=-pi*.25f,speed=1,seconds=0;
    Clip clip=Walk;
    int selectedKey=0,editingMarker=0,trial=0;
    Settings previewConfig(Settings cfg)const{
        if(tab==3&&trial){cfg.mode=trial;cfg.precision=false;cfg.ruleMode=-1;}
        return cfg;
    }
    RuleHint rule;
    OutfitTrial outfit;
    bool autoHidden=false;
    bool systemContrast=false;
    bool presenting=false;
    float keySeconds=0;
    bool keyPage()const{return tab==4;}
    bool keyPreview()const{return keyPage()||outfit.reaction>=0;}
    int previewKey()const{return outfit.reaction>=0?outfit.reaction:selectedKey;}
    Style displayStyle(const Settings& cfg)const{return outfit.style(cfg);}
    void endTryOn(bool reduced){
        if(!outfit.active())return;
        outfit.cancel();focus=MailTry;startClip(Walk);
        if(reduced)playing=false;
    }
    float& playhead(){return keyPreview()?keySeconds:seconds;}
    float duration()const{return keyPreview()?ShortcutPlayer::loop:lengths[clip];}
    int frameCount()const{return keyPreview()?ShortcutPlayer::frames:frames[clip];}
    void startKey(int index){
        selectedKey=index;keySeconds=0;playing=true;last=now();dirty=true;
    }
    int tab=0,hover=0,down=0,focus=0;
    int announcedPage=-1,announcedFocus=0;
    bool playing=true,bones=false,dirty=true,trackMouse=false;
    double last=0;
    int refresh=60;
    bool keyConfirmed=false,keyRejected=false;
    PointerFeedback restore;
    bool pointerFailed=false,volumeFailed=false,hotkeyFailed=false,saveFailed=false;
    bool saveReadOnly=false;
    bool isOpen()const{return window&&IsWindowVisible(window)&&!IsIconic(window);}
    void startClip(Clip c){clip=c;seconds=0;playing=true;last=now();dirty=true;}
    void advance(double t){
        if(last==0)last=t;
        if(playing)playhead()=std::fmod(playhead()+float(std::clamp(t-last,0.,.09))*speed,duration());
        last=t;
    }
    void singleStep(int direction){
        float d=duration();
        playing=false;
        int n=frameCount();
        int i=(int(std::floor(playhead()*n/d+.0001f))+direction+n)%n;
        playhead()=(i+.001f)*d/n;dirty=true;
    }
    void redraw(){dirty=true;if(window)InvalidateRect(window,nullptr,FALSE);}
    V xy(LPARAM l)const{return {GET_X_LPARAM(l)/dpi,GET_Y_LPARAM(l)/dpi};}
    int at(V pos)const{
        for(auto it=hits.rbegin();it!=hits.rend();++it)if(it->box.hasPoint(pos))return it->id;
        return No;
    }
    const Hit* findHit(int id)const{
        for(const auto& h:hits)if(h.id==id)return &h;
        return nullptr;
    }
    void link(int id,Box box,std::wstring name,LONG role=ROLE_SYSTEM_PUSHBUTTON,LONG state=0){
        if(id)hits.push_back({id,box,std::move(name),role,state});
    }
    void moveFocus(int by){
        if(hits.empty())return;
        int idx=-1;
        for(size_t i=0;i<hits.size();i++)if(hits[i].id==focus)idx=int(i);
        if(idx<0&&by<0)idx=0;
        focus=hits[(idx+by+int(hits.size()))%int(hits.size())].id;
        redraw();
    }
    void button(Painter& a,int id,Box box,const wchar_t* label,bool selected=false,float px=14){
        const wchar_t* prefix=L"";
        if(id>=Rate1&&id<Rate1+8)prefix=L"帧率上限 ";
        if(id>=Rest1&&id<Rest1+6)prefix=L"闲置后入睡 ";
        if(id>=Slow1&&id<Slow1+3)prefix=L"预览速度 ";
        if(id>=Key1&&id<Key1+keyCount)prefix=L"暂停快捷键 ";
        if(id>=Mode1&&id<Mode1+pointerModes)prefix=L"指针 ";
        std::wstring name=id==Slower?L"降低最高速度":id==Faster?L"提高最高速度":std::wstring(prefix)+label;
        if(id==ToggleRule)name=rule.detail+L"，"+name;
        if(id==MailPrev||id==MailNext){
            name=id==MailPrev?L"试穿上一只":L"试穿下一只";
            name+=std::wstring(L"，当前")+petNames[petCatalog.resolve(outfit.model)];
        }
        bool primary=id==Continue||id==ApplyTrial||id==MailApply;
        link(id,box,std::move(name),ROLE_SYSTEM_PUSHBUTTON,
             primary?STATE_SYSTEM_DEFAULT:selected?STATE_SYSTEM_PRESSED:0);
        Color fill=selected?0xffe1a1:0xf5f4f1;
        if(hover==id)fill=selected?0xffd480:0xedeae4;
        if(down==id)fill=0xffcf74;
        if(a.high)a.contrastButton(box,selected,hover==id||down==id);
        else a.fill(box,fill,9,selected?0xf7b639:0,1.35f);
        a.label(label,box,px,selected?0x312514:graphite,selected,1,selected);
    }
    void toggle(Painter& a,int id,Box box,const wchar_t* text,bool on){
        link(id,box,text,ROLE_SYSTEM_CHECKBUTTON,on?STATE_SYSTEM_CHECKED:0);
        a.label(text,{box.x,box.y,box.w-42,box.h},14,hover==id?0x855215:graphite);
        float x=box.x+box.w-37,y=box.cy()-10;
        if(a.high)a.contrastButton({x,y,37,20},on,hover==id);
        else a.fill({x,y,37,20},on?(hover==id?0xcc8a18:0xe39b21):(hover==id?0x9b9996:0xc3c2bf),10);
        a.disk(x+(on?27:10),y+10,7.46f,a.high?(on?a.page:a.ink):0xffffff);
    }
    void line(Painter& a,float y){a.fill({310,y,426,1},a.high?a.ink:0xe9e7e4);}
    void setup(HWND win,const Monitor& mon,POINT where,bool existing){
        window=win;
        dpi=std::min({mon.dpi,float(mon.work.right-mon.work.left-22)/W,float(mon.work.bottom-mon.work.top-70)/H});
        dpi=std::max(.55f,dpi);
        RECT bounds{0,0,rnd(W*dpi),rnd(H*dpi)};
        AdjustWindowRectExForDpi(&bounds,DWORD(GetWindowLongPtrW(win,GWL_STYLE)),FALSE,
                    DWORD(GetWindowLongPtrW(win,GWL_EXSTYLE)),UINT(96*mon.dpi));
        int w=bounds.right-bounds.left,h=bounds.bottom-bounds.top;
        int x=existing?int(where.x):int((mon.work.right+mon.work.left-w)/2);
        int y=existing?int(where.y):int((mon.work.bottom+mon.work.top-h)/2);
        x=std::clamp(x,int(mon.work.left),std::max(int(mon.work.left),int(mon.work.right)-w));
        y=std::clamp(y,int(mon.work.top),std::max(int(mon.work.top),int(mon.work.bottom)-h));
        SetWindowPos(win,nullptr,x,y,w,h,SWP_NOZORDER|SWP_NOACTIVATE);
        dirty=true;
    }
    void leftPanel(Painter& a,const Settings& config,bool paused){
        if(a.high)a.line(leftW,0,leftW,H,a.ink,1.f);
        else a.fill({0,0,leftW,H},0xffedc7);
        // A warm paper stage, with a single contact shadow supplied by the pose renderer.
        a.label(L"墨爪",{22,17,65,38},24,graphite,true);
        a.label(L"InkPaw",{80,23,100,29},15,0x765833,true);
        a.disk(205,37,4.12f,a.high?a.ink:paused?0x9b8e7b:0x2c9261);
        a.label(presenting?L"演示中":paused?L"已暂停":config.precise()?L"精细操作":L"运行中",
                {213,23,69,28},13,0x5a4933);
        if(!a.high){
            for(int i=0;i<12;i++)for(int j=0;j<10;j++){
                float x=21.f+i*22.f,y=81.f+j*22.f;
                if((x-142)*(x-142)+(y-204)*(y-204)>126*126)continue;
                a.disk(x,y,.94f,0xf8dca6);
            }
            a.spark(54,154,9.1f,0xf6b338);a.spark(226,104,12,0xf5b039);
            a.spark(242,123,5.8f,0xfffcf5);a.spark(206,257,5.5f,0xffffff);
            a.spark(43,171,4.7f,0xffffff);
        }
        const auto model=displayStyle(config).pet;
        a.label(keyPreview()?shortcuts[previewKey()].name:clipNames[clip],{0,316,leftW,33},21,graphite,true,1);
        wchar_t meta[94]{};
        if(playing&&keyPreview())
            swprintf(meta,94,L"%ls    /    %.2f 秒",shortcuts[previewKey()].label,ShortcutPlayer::duration);
        else if(playing)
            swprintf(meta,94,L"%ls   /   预览 %.2f 秒",petNames[model],duration());
        else{
            int i=std::clamp(1+int(playhead()*frameCount()/duration()),1,frameCount());
            swprintf(meta,94,L"%ls   /   %.2f 秒   /   第 %d 帧，共 %d 帧",petNames[model],duration(),i,frameCount());
        }
        a.label(meta,{0,352,leftW,23},13,0x725c39,false,1);
        link(Timeline,{27,381,230,24},L"预览进度，左右键逐帧查看",ROLE_SYSTEM_SLIDER);
        for(int i=-1;i<=1;i++){
            float x=leftW/2.f+i*61.f,y=435;
            int id=Play+i;
            link(id,{x-22,y-22,44,44},i<0?L"上一帧":i>0?L"下一帧":playing?L"暂停预览":L"播放预览");
            Color glyph=a.high?a.ink:graphite,inside=a.high?a.page:0xffffff;
            if(i==0){
                a.disk(x,y,22.f,hover==Play&&!a.high?0x4a4138:glyph);
                if(playing){
                    a.fill({x-6,y-7,4,14},inside,1);
                    a.fill({x+2,y-7,4,14},inside,1);
                }else a.tri({x-4,y-8},{x-4,y+8},{x+8,y},inside);
            }else{
                if(a.high)a.ring(x,y,18.f,glyph,hover==id?2.5f:1.2f);
                else if(hover==id)a.disk(x,y,18.f,0xffda8b);
                a.tri({x-i*5.5f,y-6.7f},{x-i*5.5f,y+6.7f},{x+i*4.7f,y},glyph);
                a.line(x+6.4f*i,y-6.6f,x+6.4f*i,y+6.6f,glyph,2.2f);
            }
        }
        const int current=presenting?2:config.precise()?1:0;
        for(int i=0;i<3;++i){
            const float x[]={20,91,200},width[]={64,102,64};
            Box r{x[i],466,width[i],31};
            bool chosen=current==i;
            link(Work1+i,r,std::wstring(L"工作模式 ")+workNames[i],ROLE_SYSTEM_RADIOBUTTON,chosen?STATE_SYSTEM_CHECKED:0);
            if(a.high)a.contrastButton(r,chosen,hover==Work1+i);
            else a.fill(r,chosen?graphite:hover==Work1+i?0xffdb8f:0xfff7e5,9);
            a.label(workNames[i],r,13,chosen?paper:graphite,chosen,1,chosen);
        }
        if(rule.visible()&&!hotkeyFailed){
            a.label(rule.summary.c_str(),{10,501,145,29},12,graphite,true,1);
            button(a,ToggleRule,{156,501,110,29},rule.action.c_str(),false,12);
            return;
        }
        wchar_t tip[96]{};
        if(hotkeyFailed)wcscpy(tip,L"快捷键已占用，可在偏好设置中切换");
        else if(hover==Work1+1)wcscpy(tip,hasPetSounds?L"使用系统指针，静音，减少动作干扰":L"使用系统指针，减少动作干扰");
        else if(hover==Work1+2)wcscpy(tip,L"暂时收起宠物，保留系统指针");
        else if(hover==Work1)wcscpy(tip,L"恢复你选择的指针和动作");
        else if(!config.hotkey)wcscpy(tip,L"右键托盘图标也可切换模式");
        else swprintf(tip,std::size(tip),L"%ls    %ls",keyNames[config.hotkey],presenting?L"结束演示":L"暂停 / 继续");
        a.label(tip,{8,500,268,29},12,0x72562f,false,1);
    }
    void markerPanel(Painter& a,const Settings& config){
        const MarkerStyle look=config.marker(editingMarker);
        button(a,MarkerDone,{310,78,88,32},L"‹  外观",false,14);
        button(a,EditDot,{528,78,98,32},L"圆点",editingMarker==1);
        button(a,EditPaw,{637,78,98,32},L"爪印",editingMarker==2);
        for(int i=0;i<2;++i){
            Box card{310.f+218.f*i,129,207,127};
            if(a.high)a.contrastButton(card,i!=0,false);
            else a.fill(card,i?0x26252b:0xf0ede7,14);
            for(int j=0;j<2;++j){
                bool pressed=j!=0;
                float x=card.x+(j?150.f:57.f);
                float factor=dpi*2.4f;
                int n=Marker::diameter(factor,look);
                if(mark.resize(n,n)){
                    Marker::raster(markerCanvas,mark.pixels,n,factor,editingMarker,pressed,255,0,look);
                    float side=n/dpi;
                    a.picture(mark,{x-side/2,card.y+55-side/2,side,side});
                }
                a.label(j?L"按下":L"平时",{x-43,card.y+85,86,31},13,i?0xefeae2:quiet,false,1,i!=0);
            }
        }
        a.label(L"放大预览 · 调整样式不会改变点击位置",{310,262,427,24},13,quiet,false,1);
        a.label(L"标记大小",{310,304,100,32},14,graphite,true);
        const wchar_t* sizesText[]={L"小",L"标准",L"大"};
        for(int i=0;i<int(std::size(markerSizes));++i)
            button(a,MarkSize1+i,{417.f+109.f*i,304,99,32},sizesText[i],look.size==i);
        a.label(L"标记颜色",{310,352,100,35},14,graphite,true);
        for(int i=0;i<int(std::size(markerColors));++i){
            float x=439+67.f*i;
            const wchar_t* colors[]={L"金黄",L"薄荷绿",L"天蓝",L"珊瑚粉",L"淡紫"};
            static_assert(std::size(colors)==std::size(markerColors));
            link(MarkColor1+i,{x-22,350,44,40},std::wstring(L"标记颜色 ")+colors[i],ROLE_SYSTEM_RADIOBUTTON,look.color==i?STATE_SYSTEM_CHECKED:0);
            if(look.color==i)a.ring(x,370,16.5f,a.high?a.ink:graphite,1.8f);
            a.disk(x,370,12.5f,markerColors[i]);
            if(hover==MarkColor1+i)a.disk(x,370,3,graphite);
        }
        line(a,405);
        a.label(L"圆点和爪印各自保存，切换指针请回到外观。",{310,422,310,29},12,quiet);
        button(a,MarkerReset,{625,421,110,31},L"恢复此样式",false,13);
    }
    void appearance(Painter& a,const Settings& config){
        if(outfit.active()){
            const auto& theme=outfit.palette;
            button(a,MailBack,{310,76,92,33},L"‹  外观");
            if(theme.colors.custom||theme.pending)
                button(a,DefaultTheme,{455,76,133,33},L"恢复内置配色",false,13);
            button(a,ImportTheme,{600,76,135,33},L"导入配色包…",false,13);
            if(a.high)a.frame({310,122,425,88});
            else a.fill({310,122,425,88},0xfff2d6,14);
            a.label(theme.colors.custom?L"邮差装扮 · 自定义配色":L"邮差装扮",{327,132,294,34},21,graphite,true);
            float dot=643;
            for(auto color:{theme.colors.leather,theme.colors.trim,theme.colors.flap}){
                a.disk(dot,149,10,color);a.ring(dot,149,10,a.high?a.ink:graphite,1);dot+=29;
            }
            a.label(L"用左右键换宠物试穿。应用时只保存装扮和配色。",{328,170,395,26},14,graphite);
            button(a,MailPrev,{310,225,106,37},L"‹  上一只");
            button(a,MailNext,{629,225,106,37},L"下一只  ›");
            std::wstring wearer=petNames[petCatalog.resolve(outfit.model)];
            wearer+=L"   "+std::to_wstring(outfit.index()+1)+L" / "+std::to_wstring(petCatalog.size());
            a.label(wearer.c_str(),{420,225,205,37},16,graphite,true,1);
            button(a,MailWalk,{310,280,100,36},L"走路",!keyPreview()&&clip==Walk);
            button(a,MailSit,{418,280,101,36},L"整理信件",!keyPreview()&&clip==Sit);
            button(a,MailCopy,{527,280,100,36},L"复制盖章",outfit.reaction==0);
            button(a,MailPaste,{635,280,100,36},L"粘贴投递",outfit.reaction==1);
            a.label(theme.pending?L"配色尚未保存。返回或关闭设置可放弃更改。":
                L"所有宠物共用装扮。试穿不会换掉桌面上的宠物。",{310,334,425,26},13,quiet);
            a.label(config.reduced?L"已开启减少动效，桌面只显示静态挎包。":
                config.reactions()&&config.allows(Shortcut::Copy)&&config.allows(Shortcut::Paste)?
                L"复制时盖章，粘贴时送出信件。可随时取下装扮。":
                L"桌面盖章与投递需使用日常模式并开启相应动画。",{310,362,425,26},13,quiet);
            button(a,MailOff,{310,409,130,39},config.mail?L"取下装扮":L"取消试穿");
            button(a,MailApply,{536,409,199,39},theme.pending?
                (theme.colors.custom?L"应用并安装配色":L"应用并恢复内置配色"):config.mail?L"已应用 · 完成":L"应用到桌面",true);
            return;
        }
        if(editingMarker){markerPanel(a,config);return;}
        const int count=petCatalog.size(),columns=(count+1)/2;
        const float step=435.f/columns;
        const Pose portrait=sample(Idle,.64f,-.54f);
        Style style=config.style();
        for(int item=0;item<count;++item){
            Pet i=petCatalog[item];
            int row=item/columns,slots=std::min(columns,count-row*columns);
            float column=item%columns+.5f*(columns-slots);
            Box box{310.f+step*column,78.f+89*row,step-10,79};
            int id=Pet1+i;bool on=config.pet==i;
            link(id,box,petNames[i],ROLE_SYSTEM_RADIOBUTTON,on?STATE_SYSTEM_CHECKED:0);
            if(a.high)a.fill(box,a.page,13,a.ink,on?3.f:hover==id?2.f:1.f);
            else a.fill(box,on?0xfff0cf:hover==id?0xf0eee8:0xf6f5f2,13,on?0xf4af2f:0,1.72f);
            if(thumb.resize(152,140)){
                style.pet=i;
                mini.paint(thumb.pixels,152,140,92.f,{76,81},portrait,style);
                // Use the renderer's bounds for every portrait, including
                // optional appearances with different ears or proportions.
                const Rect area=mini.canvas.covered;
                if(area.r>area.l&&area.b>area.t){
                    float scale=std::min(55.f/(area.b-area.t),(box.w-14)/(area.r-area.l));
                    a.picture(thumb,{box.cx()-(area.l+area.r)*.5f*scale,
                              box.y+29-(area.t+area.b)*.5f*scale,152*scale,140*scale});
                }
            }
            if(on){
                a.disk(box.x+box.w-13,box.y+13,7.6f,0xffc044);
                a.line(box.x+box.w-16,box.y+13,box.x+box.w-13.5f,box.y+15.1f,graphite,1.4f);
                a.line(box.x+box.w-13.5f,box.y+15.1f,box.x+box.w-9.68f,box.y+10.8f,graphite,1.4f);
            }
            float labelSize=13;
            if(std::wcslen(petNames[i])>5){
                gd::Font font(&a.family,labelSize,on?gd::FontStyleBold:gd::FontStyleRegular,gd::UnitPixel);
                gd::RectF bounds{};
                a.g.MeasureString(petNames[i],-1,&font,gd::PointF{},&bounds);
                if(bounds.Width>box.w-4)labelSize*=(box.w-4)/bounds.Width;
            }
            a.label(petNames[i],{box.x,box.y+54,box.w,21},labelSize,graphite,on,1);
        }
        line(a,262);
        a.label(L"大小",{309,276,73,34},14,graphite);
        wchar_t sz[30]{};swprintf(sz,30,L"%d px",config.size);
        a.label(sz,{659,276,77,34},14,graphite,true,2);
        float k=0;
        for(int i=0;i<8;i++)if(sizes[i]==config.size)k=float(i);
        const float dx=37;
        link(Size,{377,276,283,34},std::wstring(L"宠物大小 ")+sz+L"，左右键调节",ROLE_SYSTEM_SLIDER);
        a.fill({389,291,dx*7,4},a.high?a.ink:0xebe7df,2);
        if(k>0)a.fill({389,291,dx*k,4},a.high?a.accent:0xffb937,2);
        for(int i=0;i<8;i++)a.disk(389+dx*i,293,2.86f,a.high?a.ink:i<=k?0xeda533:0xd6d0c7);
        a.disk(389+dx*k,293,hover==Size?9.46f:8.4f,a.high?a.ink:graphite);
        a.disk(389+dx*k,293,3.3f,a.high?a.page:amber);
        a.label(L"指针",{309,319,74,36},14);
        for(int i=0;i<pointerModes;i++)
            button(a,Mode1+i,{383.f+90.6f*i,320,82,34},modes[i],i==config.mode,14);
        const wchar_t* hint=restore.pending()?L"指针恢复未确认，请按 F1 重试。":
                presenting?L"演示期间已收起宠物和指针标记。":
                config.precise()?L"精细操作使用系统指针，切回日常后生效。":
                pointerFailed&&config.mode?L"无法隐藏指针，已保留系统箭头。":
                config.mode==3?L"追赶或点击时显示圆点，选字时保留系统指针。":
                config.mode?L"编辑文字或缩放窗口时，自动显示系统指针。":
                            L"保留 Windows 指针，宠物在旁边跟随。";
        a.label(hint,{309,356,312,25},12,restore.pending()||(pointerFailed&&config.mode)?0x9b521b:quiet);
        link(MarkerEdit,{625,355,110,28},L"指针样式");
        a.label(L"指针样式  ›",{624,355,111,28},13,hover==MarkerEdit?graphite:0x88580a,true,2);
        toggle(a,Outline,{309,386,184,32},L"白色描边",config.outline);
        toggle(a,Shadow,{544,386,190,32},L"地面投影",config.shadow);
        button(a,MailTry,{309,424,132,31},config.mail?L"邮差装扮 · 已穿戴":L"试穿邮差装扮  ›",config.mail,13);
        a.label(L"眼睛颜色",{454,426,81,28},13);
        const wchar_t* colors[]={L"琥珀",L"薄荷绿",L"天蓝",L"粉色",L"米白"};
        static_assert(std::size(colors)==std::size(irises));
        for(int i=0;i<int(std::size(irises));i++){
            float x=551+43.f*i;
            link(Eyes1+i,{x-16,423,32,33},std::wstring(L"眼睛颜色 ")+colors[i],ROLE_SYSTEM_RADIOBUTTON,config.iris==i?STATE_SYSTEM_CHECKED:0);
            if(config.iris==i)a.ring(x,439,13.5f,a.high?a.ink:graphite,1.7f);
            a.disk(x,439,10,irises[i]);a.ring(x,439,9.75f,tint(irises[i],graphite,.14f));
            if(hover==Eyes1+i)a.disk(x,439,2.45f,graphite);
        }
    }
    void actions(Painter& a,const Settings& config){
        for(int j=0;j<16;j++){
            int i=tracks[j];
            Box box{311.f+j%4*109.f,78.f+j/4*44.f,98,35};
            button(a,Clip1+i,box,i==Call&&isCat(config.pet)?L"喵喵叫":clipNames[i],clip==i,14);
        }
        line(a,260);
        a.label(L"朝向",{309,272,75,32},14);
        for(int j=0;j<8;j++){
            float rad=(j-3)*pi*.25f;
            float x=399.f+45.1f*j,y=289;
            int id=Dir1+j;
            bool on=std::abs(angleDiff(rad,angle))<.08f;
            const wchar_t* headings[]={L"左上",L"左",L"左下",L"下",L"右下",L"右",L"右上",L"上"};
            link(id,{x-17,y-17,34,34},std::wstring(L"朝向 ")+headings[j],ROLE_SYSTEM_RADIOBUTTON,on?STATE_SYSTEM_CHECKED:0);
            if(a.high){
                if(on)a.disk(x,y,16.5f,a.ink);
                else a.ring(x,y,16.5f,a.ink,hover==id?2.5f:1.2f);
            }else a.disk(x,y,16.5f,on?amber:hover==id?0xe9e6e0:0xf5f4f1);
            Color arrow=a.high?(on?a.page:a.ink):graphite;
            auto pt=[&](float k){return V{x,y}+forward(rad+k)*6.1f;};
            V from=pt(pi),to=pt(0);
            a.line(from.x,from.y,to.x,to.y,arrow,1.83f);
            for(int side:{-1,1}){
                V end=to+forward(rad+side*2.41f)*6.35f;
                a.line(end.x,end.y,to.x,to.y,arrow,1.83f);
            }
        }
        a.label(L"速度",{309,318,74,36},14);
        const wchar_t* ss[]={L"0.25×",L"0.5×",L"1×"};
        for(int i=0;i<3;i++)button(a,Slow1+i,{383.f+121*i,319,111,34},ss[i],speed==float(1<<i)*.25f);
        toggle(a,Bones,{309,363,425,37},L"在预览中显示骨架",bones);
        button(a,Clip1+Drag,{311,410,98,35},L"拖拽",clip==Drag,14);
        a.label(L"可拖动左侧进度条逐帧查看。速度仅影响预览。",{420,410,317,35},13,quiet,false,1);
    }
    void shortcutPanel(Painter& a,const Settings& config){
        toggle(a,KeyFx,{309,74,200,32},L"桌面快捷键动画",config.keyFx);
        toggle(a,SleepEyes,{548,74,186,32},L"熟睡时睁眼回应",config.sleepLook);
        a.label(presenting?L"演示期间桌面动画已暂停，仍可点选预览。":
                config.precise()?L"精细操作已隐藏桌面动画，仍可点选预览。":
                L"点选预览，右边开关单独控制。重做也支持 Ctrl + Shift + Z。",{309,108,428,28},13,quiet);
        for(unsigned i=0;i<shortcuts.size();++i){
            const auto& item=shortcuts[i];
            Box tile{310.f+(i%2)*218.f,144.f+(i/2)*56.f,206,47};
            int id=Shortcut1+int(i);
            bool selected=selectedKey==int(i);
            link(id,{tile.x,tile.y,tile.w-47,tile.h},std::wstring(L"预览 ")+item.name+L" "+item.label,
                 ROLE_SYSTEM_RADIOBUTTON,selected?STATE_SYSTEM_CHECKED:0);
            Color fill=selected?0xffedc6:hover==id?0xf0eee9:0xf6f5f2;
            if(a.high)a.fill(tile,a.page,11,a.ink,selected?3.f:hover==id?2.f:1.f);
            else a.fill(tile,down==id?0xffdf98:fill,11,selected?0xf4ae31:0,1.5f);
            a.label(item.name,{tile.x+10,tile.y,46,tile.h},14,graphite,selected);
            Box cap{tile.x+56,tile.y+9,98,29};
            if(a.high)a.contrastButton(cap,selected,false);
            else a.fill(cap,0xffffff,6,selected?0xe4c177:0xdedbd4,.95f);
            a.label(item.label,cap,13,selected?0x774b0d:0x59544b,true,1,selected);
            int enable=KeyToggle1+int(i);
            bool on=config.allows(item.action);
            link(enable,{tile.x+159,tile.y,47,tile.h},std::wstring(item.name)+L"动画",ROLE_SYSTEM_CHECKBUTTON,on?STATE_SYSTEM_CHECKED:0);
            float x=tile.x+166,y=tile.cy();
            if(a.high)a.contrastButton({x,y-8,31,16},on,hover==enable);
            else a.fill({x,y-8,31,16},on?(hover==enable?0xbe7615:0xe39b21):(hover==enable?0x999993:0xc3c2bf),8);
            a.disk(x+(on?23:8),y,6,a.high?(on?a.page:a.ink):0xffffff);
        }
        a.label(config.sleepLook?L"点「查找」，预览小猫睡着时抬头看一眼放大镜。":
                L"复制后马上粘贴，小猫会把刚才那张纸贴下去。",{310,365,425,24},13,quiet);
        a.label(L"只识别这些组合键，不读取剪贴板或保存输入内容。",{310,388,425,25},13,quiet);
        a.label(L"预览速度",{310,420,92,33},14,graphite);
        const wchar_t* speeds[]={L"0.25×",L"0.5×",L"1×"};
        for(int i=0;i<3;i++)button(a,Slow1+i,{414.f+109.f*i,420,102,32},speeds[i],speed==float(1<<i)*.25f,13);
    }
    void preferences(Painter& a,const Settings& config){
        wchar_t info[72]{};
        swprintf(info,72,L"当前屏幕约 %d Hz",refresh);
        a.label(L"活动帧率上限",{309,68,197,26},15,graphite,true);
        a.label(info,{497,68,240,26},13,quiet,false,2);
        for(int i=0;i<8;i++){
            wchar_t rate[10]{};
            swprintf(rate,10,L"%d",rates[i]);
            button(a,Rate1+i,{311+53.95f*i,96,48,29},i?rate:L"自动",rates[i]==config.rate,13);
        }
        a.label(L"跟随手感",{309,132,114,30},14,graphite,true);
        for(int i=0;i<int(std::size(responseNames));++i)
            button(a,Feel1+i,{424.f+106*i,132,98,30},responseNames[i],config.response==i,13);
        a.label(L"最高速度",{309,161,86,22},14,graphite,true);
        wchar_t limitText[24]{};
        swprintf(limitText,24,L"约 %d 像素/秒",config.actualSpeed());
        a.label(limitText,{309,182,109,19},11,quiet);
        button(a,Slower,{424,168,34,30},L"−",false,17);
        for(int i=0;i<int(std::size(speedLimits));i++)
            button(a,Speed1+i,{464.f+79.f*i,168,73,30},speedNames[i],config.maxSpeed==speedLimits[i],13);
        button(a,Faster,{701,168,33,30},L"+",false,17);
        a.label(L"闲置多久后入睡",{309,200,200,26},14);
        const wchar_t* sleepNames[]={L"2 秒",L"6 秒",L"12 秒",L"30 秒",L"60 秒",L"从不"};
        static_assert(std::size(sleepNames)==std::size(sleeps));
        for(int i=0;i<int(std::size(sleeps));i++)
            button(a,Rest1+i,{311+72.f*i,228,65,29},sleepNames[i],sleeps[i]==config.rest,13);
        toggle(a,AvoidText,{309,261,200,30},L"编辑时让开文字",config.avoidText);
        toggle(a,FadeText,{548,261,186,30},L"让开时先变淡",config.fadeText);
        if constexpr(hasPetSounds)
            toggle(a,Sounds,{309,291,425,30},config.precise()?L"宠物音效（精细操作时静音）":L"宠物音效",config.sound);
        else a.label(L"此版本不含音效，音量变化仅触发动作。",{309,291,425,30},13,quiet);
        toggle(a,VolumeIt,{309,321,425,30},volumeFailed&&config.volume?L"调音量时回应（未检测到输出设备）":L"调节系统音量时回应",config.volume);
        toggle(a,ShakeIt,{309,351,230,30},L"轻摇冒爱心，重摇摔倒",config.shake);
        toggle(a,RollIt,{565,351,169,30},L"滚动时翻身",config.roll);
        a.label(L"暂停快捷键",{309,382,99,34},14);
        button(a,Key1,{408,384,52,31},keyNames[0],!config.hotkey,13);
        button(a,Key1+1,{468,384,106,31},keyNames[1],config.hotkey==1,13);
        button(a,Key1+2,{582,384,153,31},keyNames[2],config.hotkey==2,13);
        link(Reset,{306,422,108,33},L"恢复默认设置");a.label(L"恢复默认设置",{308,422,135,32},13,hover==Reset?graphite:0x82612c);
        if(hotkeyFailed||keyRejected)a.label(keyRejected&&!hotkeyFailed?L"冲突，已保留原设置":L"热键不可用",{417,422,123,32},12,0x995421,false,1);
        button(a,Rules,{544,421,191,32},L"应用规则与辅助功能  ›",false,13);
    }
    void playgroundBase(Painter& a,const Settings& config,bool paused){
        a.label(L"墨爪",{22,13,65,38},23,graphite,true);
        a.label(L"InkPaw",{79,20,99,29},15,0x765833,true);
        if(!a.high)a.fill({152,19,107,27},0xffefce,12);
        a.label(paused?L"桌面已暂停":petNames[config.pet],{152,19,107,27},13,0x7b5728,true,1);
        if(a.high)a.frame({1,61,W-2,322});
        else a.fill({0,61,W,322},0xf3f2f0);
        a.label(L"拖动毛线球，或点右上角的 meow.txt 试试菜单。",{19,76,486,24},13,0x797572);
        a.fill({695,89,33,42},a.high?a.page:0xffffff,3,a.high?a.ink:0xd0cbc6);
        for(int i=0;i<3;i++)a.fill({701,101+5.f*i,i==2?15.f:20.f,1.3f},a.high?a.ink:0xd5d2cc);
        a.label(L"TXT",{695,113,33,15},9,0x96918a,true,1);
        a.label(L"meow.txt",{669,132,85,22},12,graphite,false,1);
        link(Field,{0,62,W,321},L"试玩场，按 Tab 选择动作",ROLE_SYSTEM_GRAPHIC);
        for(int i=0;i<Playground::count;i++){
            Box tile{12+67.5f*i,388,64,72};
            int id=Play1+i;
            bool current=game.liveClip()==i;
            link(id,tile,Playground::names[i],ROLE_SYSTEM_PUSHBUTTON,current?STATE_SYSTEM_PRESSED:0);
            if(a.high)a.fill(tile,a.page,10,a.ink,current?3.f:hover==id?2.f:1.f);
            else if(hover==id||current)a.fill(tile,current?0xffe6ab:0xf0eeeb,10);
            if(!current&&thumb.resize(152,141)){
                auto act=Playground::acts[i];
                auto pose=sample(act,Playground::fractions[i]*lengths[act],-.66f);
                auto tileView=tileFrame(config.pet,act,false);
                iconArtist.paint(thumb.pixels,152,141,tileView.x,{76,tileView.y},pose,config.style());
                a.picture(thumb,{tile.cx()-30,tile.y-1,60,55.66f});
            }
            a.label(Playground::names[i],{tile.x,tile.y+49,tile.w,21},12,graphite,current,1);
        }
    }
    void playgroundPaint(const Settings& config){
        auto& pg=game;
        int d=rnd((pg.size*2.45f+15)*dpi)+8;
        // The pet eases between sizes. Keep one DIB and composite the active
        // square at the original scale, without reallocating on every frame.
        int extent=std::max(d,rnd((149.f*2.45f+15)*dpi)+8);
        if(!preview.resize(extent,extent))return;
        // Preserve subpixel support positions after GDI rounds the blit.
        V pos=pg.position*dpi;
        POINT corner=point(pos-V{d*.5f,d*.514f});
        V mid=pos-vec(corner);
        mini.paint(preview.pixels,preview.width,d,pg.size*dpi,mid,pg.pose,config.style());
        const auto& cue=pg.cue;
        BLENDFUNCTION blend{AC_SRC_OVER,0,255,AC_SRC_ALPHA};
        int state=SaveDC(buffer.dc);
        IntersectClipRect(buffer.dc,0,rnd(62*dpi),rnd(W*dpi),rnd(383*dpi));
        auto drawPet=[&](){
            GdiAlphaBlend(buffer.dc,corner.x,corner.y,d,d,
                      preview.dc,0,0,d,d,blend);
        };
        if(!pg.popup)drawPet();
        int tw=rnd(92*dpi),th=rnd(54*dpi);
        bool newToy=toy.width!=tw||toy.height!=th;
        if(toy.resize(tw,th)){
            if(newToy||toyDpi!=dpi||toyAngle!=pg.yarnTurn||toyThread!=pg.thread){
                toyDpi=dpi;toyAngle=pg.yarnTurn;toyThread=pg.thread;
                toyCanvas.begin(toy.pixels,tw,th,dpi,{46*dpi,26*dpi});
                pg.yarnArt(toyCanvas);
            }
            GdiAlphaBlend(buffer.dc,rnd((pg.yarn.x-46)*dpi),rnd((pg.yarn.y-26)*dpi),tw,th,toy.dc,0,0,tw,th,blend);
        }
        if(pg.popup){
            Painter a(buffer.dc,dpi,config.contrast,systemContrast);
            if(!a.high)a.fill({557,159,181,150},0xe6e3dc,12);
            a.fill({555,156,181,150},a.high?a.page:paper,12,a.high?a.ink:0xdedbd6);
            const wchar_t* labels[]={L"叫一声",L"轻摇 · 冒爱心",L"打个滚",L"趴下休息"};
            int row=pg.option(pg.mouse);
            for(int i=0;i<4;i++){
                Box q{561,163+34.f*i,169,34};
                if(row==i)a.fill(q,a.high?a.ink:0xffe3ad,7);
                a.label(labels[i],{572,q.y,145,34},14,graphite,row==i,0,row==i);
            }
        }
        if(pg.popup)drawPet();
        if(pg.over){
            if(pg.fileHover){Painter a(buffer.dc,dpi);a.fill({673,155,79,1.5f},0x916731);}
            MarkerStyle look=config.marker(cue.mode);
            int n=Marker::diameter(dpi,look);
            if((cue.mode||cue.pulse>0)&&mark.resize(n,n)){
                Marker::raster(markerCanvas,mark.pixels,n,dpi,cue.mode,cue.down,rnd(cue.alpha*255),cue.pulse,look);
                GdiAlphaBlend(buffer.dc,rnd(pg.mouse.x*dpi)-n/2,rnd(pg.mouse.y*dpi)-n/2,n,n,mark.dc,0,0,n,n,blend);
            }
        }
        RestoreDC(buffer.dc,state);
        int current=pg.liveClip();
        if(current>=0&&thumb.resize(152,141)){
            // Only the active tile needs a fresh pose at the current frame.
            auto tileView=tileFrame(config.pet,Playground::acts[current],true);
            iconArtist.paint(thumb.pixels,152,141,tileView.x,{76,tileView.y},pg.pose,config.style());
            GdiAlphaBlend(buffer.dc,rnd((14+67.5f*current)*dpi),rnd(386*dpi),rnd(60*dpi),rnd(55.66f*dpi),
                          thumb.dc,0,0,152,141,blend);
        }
    }
    void guide(Painter& a,const Settings& cfg){
        a.label(cfg.pointerMode()?L"认识你的桌面伙伴":L"从系统指针开始",{310,78,333,36},22,graphite,true);
        a.label(L"1.19.0",{637,82,98,28},13,quiet,false,2);
        a.label(restore.state!=PointerFeedback::None?restore.text():
                L"在试玩场试用新指针，选择「应用到桌面」后才会切换。",
                {311,115,430,26},14,restore.pending()?0x9b521b:quiet);
        button(a,TryDot,{310,154,133,40},L"试试圆点");
        button(a,TryPaw,{453,154,133,40},L"试试爪印");
        button(a,RestoreArrow,{596,154,139,40},restore.action(),cfg.mode==0&&!restore.pending());
        if(a.high)a.frame({310,212,426,103});
        else a.fill({310,212,426,103},0xfff5df,13);
        a.label(L"关闭窗口会收起到托盘",{325,219,385,28},15,graphite,true);
        a.label(L"右键托盘图标可暂停、恢复指针或退出。",{325,247,405,24},14,graphite);
        if(hotkeyFailed){
            a.label(keyRejected?L"切换失败，请用底栏暂停。":L"暂停热键不可用，可切换。",{325,272,184,32},13,0xab4618);
            std::wstring choice=std::wstring(L"切换到 ")+keyNames[cfg.hotkey==1?2:1];
            button(a,AlternateKey,{508,272,212,32},choice.c_str(),false,13);
        }else if(keyConfirmed&&cfg.hotkey){
            std::wstring active=std::wstring(L"暂停快捷键已切换为 ")+keyNames[cfg.hotkey];
            a.label(active.c_str(),{325,272,405,26},13,graphite);
        }else a.label(L"按 Tab 选择，Enter 确认，F1 返回这里。",{325,272,405,26},13,quiet);
        button(a,Privacy,{310,332,129,34},L"隐私与兼容性",false,13);
        button(a,Report,{451,332,132,34},L"预览诊断报告",false,13);
        button(a,Feedback,{595,332,141,34},L"去 GitHub 反馈",false,13);
        button(a,License,{310,391,91,40},L"开源许可",false,13);
        button(a,Credits,{410,391,91,40},L"致谢",false,13);
        button(a,Continue,{565,391,171,40},L"继续使用当前指针",true);
    }
    void background(const Settings& config,bool paused){
        int page=tab+8*editingMarker+32*trial+128*int(outfit.active());
        size_t oldCount=hits.size();
        auto prior=findHit(focus);
        LONG priorState=prior?prior->state:0;
        std::wstring priorName=prior?prior->name:L"";
        hits.clear();
        Painter a(base.dc,dpi,config.contrast,systemContrast);
        a.g.Clear(Painter::rgb(a.high?a.page:paper));
        if(tab!=3)leftPanel(a,config,paused);
        const wchar_t* labels[]={L"外观",L"动作",L"偏好设置",L"试玩场",L"快捷键"};
        constexpr float x[]={300,368,438,546,655},width[]={60,60,96,98,84};
        line(a,60);
        for(int i=0;i<5;i++){
            Box item{x[i],15.f,width[i],40.f};
            if(i==3&&!a.high){a.fill({item.x,18,item.w,33},hover==Tab4?0xffdc91:0xffedc6,16);a.spark(item.x+17,34.5f,6,0xc97e18);}
            link(Tab1+i,item,labels[i],ROLE_SYSTEM_PAGETAB,STATE_SYSTEM_SELECTABLE|(tab==i?STATE_SYSTEM_SELECTED:0));
            if(a.high)a.contrastButton(item,tab==i,hover==Tab1+i);
            a.label(labels[i],i==3&&!a.high?Box{item.x+9,15,item.w-8,39}:item,i==3?14:16,
                    i==3||tab==i||hover==Tab1+i?graphite:quiet,tab==i||i==3,1,tab==i);
            if(tab==i&&!a.high)a.fill({item.x+9,58,item.w-18,3.5f},0xeeaa2e,1.5f);
        }
        if(tab==0)appearance(a,config);
        else if(tab==1)actions(a,config);
        else if(tab==2)preferences(a,config);
        else if(keyPage())shortcutPanel(a,config);
        else if(tab==5)guide(a,config);
        else playgroundBase(a,config,paused);
        line(a,466);
        if(tab==3&&trial){
            button(a,Guide,{13,481,98,39},L"返回");
            button(a,ApplyTrial,{121,481,156,39},trial==1?L"应用圆点到桌面":L"应用爪印到桌面",true);
        }else if(tab==3)a.label(game.loading?L"加载中，移动鼠标试试。再点「加载」可关闭。":
                         L"试试「音量」动作，不会改变系统音量。",{19,480,283,40},12,quiet);
        link(Exit,{307,480,89,40},L"退出程序");
        a.label(L"退出程序",{308,480,90,40},14,hover==Exit?0xad472a:quiet);
        bool warning=saveFailed||saveReadOnly;
        if(warning){
            a.label(saveReadOnly?L"当前设置只读":L"设置尚未保存",{395,478,100,21},12,0xac4221,false,1);
            if(tab==5)a.label(saveReadOnly?L"配置暂不可读或来自更高版本。当前改动仅本次生效。":
                    L"请检查设置目录是否可写。退出前将再尝试保存一次。",{310,434,430,27},12,0xac4221);
        }
        if(tab!=5&&!trial){
            link(Guide,{395,480,100,40},warning?(saveReadOnly?L"帮助与隐私，当前设置只读":L"帮助与隐私，设置尚未保存"):L"帮助与隐私");
            a.label(L"帮助与隐私",warning?Box{395,500,100,21}:Box{395,480,100,40},13,hover==Guide?graphite:quiet,false,1);
        }
        button(a,Pause,{501,481,103,39},autoHidden?L"临时显示":presenting?L"结束演示":paused?L"继续跟随":L"暂停跟随");
        link(Hide,{616,481,119,39},L"收起到托盘");
        a.fill({616,481,119,39},a.high?a.ink:hover==Hide?0x47423c:graphite,10);
        a.label(L"收起到托盘",{616,481,119,39},14,0xffffff,true,1,true);
        auto current=findHit(focus);
        if(current){
            auto r=current->box;
            a.frame({r.x+1,r.y+1,r.w-2,r.h-2},true);
        }
        dirty=false;
        // Notify only after all child indices and labels are current.
        // Animation-only paints never rebuild or announce the tree.
        if(isOpen()){
            bool changed=announcedPage!=page||oldCount!=hits.size();
            LONG child=current?LONG(current-hits.data()+1):0;
            DWORD event=0;
            if(current&&GetFocus()==window){
                if(changed||announcedFocus!=focus)event=EVENT_OBJECT_FOCUS;
                else if(priorState!=current->state)event=EVENT_OBJECT_STATECHANGE;
                else if(priorName!=current->name)event=EVENT_OBJECT_NAMECHANGE;
            }
            announcedPage=page;announcedFocus=focus;
            if(changed)NotifyWinEvent(EVENT_OBJECT_REORDER,window,OBJID_CLIENT,CHILDID_SELF);
            if(event)NotifyWinEvent(event,window,OBJID_CLIENT,child);
        }
    }
    // Size and optical centre within a 152 x 141 preview. Leave room
    // under the paws for a hit, and above the ears for the voice bubble.
    static V tileFrame(int pet,Clip act,bool active){
        if(act==Call)return {69,81};
        if(isCat(pet)){
            if(act==Left||act==Right||act==Both)return {74,74};
            if(act==Walk&&active)return {74,81};
            return {76,81};
        }
        return {active?(act==Dizzy?80.f:87.f):88.f,81};
    }
    void overlayBones(const Rig& r){
        auto& cv=mini.canvas;
        auto segment=[&](V a,V z){
            cv.stroke(a,z,.74f,0x1a2932,.58f);
            cv.stroke(a,z,.376f,0x8ce5e5);
            cv.dot(z,1.f,0x137e89);cv.dot(z,.66f,0xffdf67);
        };
        for(auto& foot:r.feet){
            V root=foot.front?r.breast:r.hip;
            segment(root,r.screen(foot.root));segment(r.screen(foot.root),r.screen(foot.knee));
            segment(r.screen(foot.knee),r.screen(foot.pad));
        }
        segment(r.hip,r.breast);segment(r.breast,r.head);
        if(!r.ham&&!r.rab)for(int i=0;i<Rig::NT-1;i+=4)segment(r.tail[i],r.tail[i+4]);
    }
    void paint(HDC dc,const Settings& cfg,bool paused,const RECT& invalid){
        int w=rnd(W*dpi),h=rnd(H*dpi),edge=rnd(leftW*dpi);
        if(!buffer.resize(w,h)||!base.resize(w,h)||(tab!=3&&!preview.resize(edge,rnd(253*dpi))))return;
        if(dirty)background(cfg,paused);
        BitBlt(buffer.dc,invalid.left,invalid.top,invalid.right-invalid.left,invalid.bottom-invalid.top,
               base.dc,invalid.left,invalid.top,SRCCOPY);
        if(tab==3){
            playgroundPaint(cfg);
            BitBlt(dc,invalid.left,invalid.top,invalid.right-invalid.left,invalid.bottom-invalid.top,
                   buffer.dc,invalid.left,invalid.top,SRCCOPY);
            return;
        }
        Shortcut key=shortcuts[previewKey()].action;
        Pose pose=keyPreview()?previewShortcut(key,keySeconds,-1.06f,cfg.sleepLook&&key==Shortcut::Find)
                           :sample(clip,seconds,angle);
        if(!keyPreview()&&clip==Run)Gallop::preview(pose,Pet(cfg.pet),RunningGait::pace(cfg.maxSpeed,float(cfg.size)));
        float size=(keyPreview()?135.f:clip==Call?116.f:clip==Run&&cfg.pet==Doxie?121.f:
                    isCat(cfg.pet)&&(clip==Left||clip==Right||clip==Both)?126.f:136.f)*dpi;
        mini.paint(preview.pixels,preview.width,preview.height,size,{edge*.5f,138*dpi},pose,displayStyle(cfg));
        if(bones&&tab==1)overlayBones(Rig(pose,Pet(cfg.pet)));
        BLENDFUNCTION blend{AC_SRC_OVER,0,255,AC_SRC_ALPHA};
        GdiAlphaBlend(buffer.dc,0,rnd(60*dpi),edge,preview.height,preview.dc,0,0,edge,preview.height,blend);
        {
            Painter a(buffer.dc,dpi,cfg.contrast,systemContrast);
            float u=playhead()/duration();
            if(!playing)u=std::min(1.f,std::floor(u*frameCount()+.0001f)/(frameCount()-1));
            a.fill({33,391,218,4},a.high?a.ink:0xe5c995,2);
            if(u>.001f)a.fill({33,391,218*u,4},a.high?a.accent:0x413421,2);
            a.disk(33+218*u,393,hover==Timeline?7.25f:5.65f,a.high?a.ink:graphite);
        }
        BitBlt(dc,invalid.left,invalid.top,invalid.right-invalid.left,invalid.bottom-invalid.top,
               buffer.dc,invalid.left,invalid.top,SRCCOPY);
    }
};
} // namespace ink
#include "panel-access.hpp"
