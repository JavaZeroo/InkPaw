// Manual Windows integration fixture. Only the focused test window handles these
// keys. No SendInput, hooks, keyboard polling, settings file or tray icon.
#include "../src/application.hpp"
using namespace ink;
struct TypingFixture {
    App app;
    HWND window=nullptr;
    int enter=0,shift=0,both=0,hiddenFrames=0,missing=0,dotsLost=0,attempts=0;
    bool lowered=false,shiftHeld=false,done=false;
    double restoreAt=0,refreshAt=0;
    bool over()const{
        POINT pt=mousePoint();RECT r{};
        GetClientRect(window,&r);
        return WindowFromPoint(pt)==window&&ScreenToClient(window,&pt)&&PtInRect(&r,pt);
    }
    void restore(){
        if(!restoreAt)return;
        restoreAt=0;
        if(lowered){ShowCursor(TRUE);lowered=false;}
        if(over())SetCursor(app.arrow);
        refreshAt=0;
    }
    void press(WPARAM vk){
        if(vk==VK_SHIFT)shiftHeld=true;
        const bool combo=shiftHeld&&vk==VK_RETURN;
        if(combo)both++;
        else if(vk==VK_RETURN)enter++;
        else if(vk==VK_SHIFT)shift++;
        else return;
        if(!over())return;
        restore();
        restoreAt=now()+(combo?.9:.30);
        if(vk==VK_SHIFT){ShowCursor(FALSE);lowered=true;}
        else SetCursor(nullptr);
        refreshAt=0;
    }
    static LRESULT CALLBACK proc(HWND w,UINT msg,WPARAM a,LPARAM b){
        auto self=reinterpret_cast<TypingFixture*>(GetWindowLongPtrW(w,GWLP_USERDATA));
        if(!self)return DefWindowProcW(w,msg,a,b);
        switch(msg){
        case WM_CLOSE:self->done=true;return 0;
        case WM_SETCURSOR:
            if(LOWORD(b)==HTCLIENT&&self->restoreAt&&!self->lowered){SetCursor(nullptr);return TRUE;}
            break;
        case WM_KEYDOWN:
            if(!(b&(1ll<<30)))self->press(a);
            return 0;
        case WM_KEYUP:if(a==VK_SHIFT)self->shiftHeld=false;return 0;
        case WM_KILLFOCUS:self->shiftHeld=false;self->restore();break;
        case WM_ERASEBKGND:return TRUE;
        case WM_PAINT:{
            PAINTSTRUCT ps{};HDC dc=BeginPaint(w,&ps);RECT r{};GetClientRect(w,&r);
            FillRect(dc,&r,GetSysColorBrush(COLOR_WINDOW));
            SetBkMode(dc,TRANSPARENT);
            auto font=CreateFontW(-18,0,0,0,FW_NORMAL,0,0,0,DEFAULT_CHARSET,OUT_DEFAULT_PRECIS,
                                 CLIP_DEFAULT_PRECIS,CLEARTYPE_QUALITY,DEFAULT_PITCH,L"Microsoft YaHei UI");
            auto old=SelectObject(dc,font);
            wchar_t stats[512];
            swprintf(stats,std::size(stats),
                L"点击空白区域，依次按 Enter、Shift 和 Shift + Enter。\n\n"
                L"Enter  %d       Shift  %d       Shift + Enter  %d\n\n"
                L"指针隐藏  %d 帧        宠物缺失  %d 帧        圆点缺失  %d 帧",
                self->enter,self->shift,self->both,self->hiddenFrames,self->missing,self->dotsLost);
            r.left+=20;r.top+=19;
            DrawTextW(dc,stats,-1,&r,DT_TOP|DT_LEFT|DT_NOPREFIX);
            SelectObject(dc,old);DeleteObject(font);EndPaint(w,&ps);return 0;}
        }
        return DefWindowProcW(w,msg,a,b);
    }
    int run(){
        app.test=true;
        if(!app.init(false))return 2;
        WNDCLASSW wc{};
        wc.hCursor=app.arrow;wc.hInstance=module();wc.lpszClassName=L"InkPaw.Test.Keyboard";
        wc.lpfnWndProc=proc;
        if(!RegisterClassW(&wc))return 3;
        RECT r=app.monitor.work;
        window=CreateWindowExW(WS_EX_APPWINDOW,wc.lpszClassName,L"InkPaw · 按键回归测试",
                WS_OVERLAPPED|WS_CAPTION|WS_SYSMENU,(r.right+r.left)/2-310,(r.top+r.bottom)/2-168,
                620,336,nullptr,nullptr,module(),nullptr);
        if(!window)return 4;
        SetWindowLongPtrW(window,GWLP_USERDATA,LONG_PTR(this));
        ShowWindow(window,SW_SHOW);UpdateWindow(window);
        double start=now(),next=0;Timer timer;
        while(!done&&now()-start<150){
            MSG m;
            while(PeekMessageW(&m,nullptr,0,0,PM_REMOVE)){
                TranslateMessage(&m);DispatchMessageW(&m);
            }
            double t=now();
            if(restoreAt&&t>=restoreAt)restore();
            if(t<next){timer.restUntil(next);continue;}
            if(over()){
                const auto s=CursorSample::read();
                app.renderFrame(t,s,app.cursor.needsCheck(t,s)&&exclusivePointer(s.at));
                if(restoreAt){
                    attempts++;
                    if(!s.shown())hiddenFrames++;
                    if(!app.pet.visible||!IsWindowVisible(app.pet.window)||!app.follow.started)missing++;
                    if(!app.mark.layer.visible||!IsWindowVisible(app.mark.layer.window))dotsLost++;
                }
            }else{
                restore();
                if(app.pet.visible)app.hideLayers();
            }
            if(t>=refreshAt){
                InvalidateRect(window,nullptr,FALSE);refreshAt=t+.12;
            }
            FrameClock::advance(next,t,120);
            timer.restUntil(next);
        }
        restore();app.hideLayers();DestroyWindow(window);
        std::printf("Enter=%d Shift=%d Shift+Enter=%d observed=%d hidden=%d catMissing=%d markerMissing=%d\n",
            enter,shift,both,attempts,hiddenFrames,missing,dotsLost);
        return enter&&shift&&both&&hiddenFrames&&!missing&&!dotsLost?0:1;
    }
};
int wmain(int argc,wchar_t** argv){
    if(argc==5&&!wcscmp(argv[1],L"--pointer-guard")){
        auto from=[](wchar_t* s){return reinterpret_cast<HANDLE>(std::wcstoull(s,nullptr,10));};
        return watchCursor(from(argv[2]),from(argv[3]),from(argv[4]));
    }
    SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
    HRESULT hr=CoInitializeEx(nullptr,COINIT_APARTMENTTHREADED);
    int result=TypingFixture{}.run();
    if(SUCCEEDED(hr))CoUninitialize();
    return result;
}
