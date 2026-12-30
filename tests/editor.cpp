// Local integration fixture. Measures the compositor's own alpha buffer
// against a real multiline EDIT, never a desktop capture or the user's text.
#include "../src/application.hpp"
using namespace ink;
struct EditorFixture {
    App app;
    HWND window=nullptr,edit=nullptr;
    HFONT font=nullptr;
    FieldProbe alternate;
    unsigned ticket=0;
    bool looked=false,native=false,accessible=false,left=false,back=false,done=false;
    int parked=0,covered=0,changed=0,missed=0;
    static LRESULT CALLBACK procedure(HWND w,UINT m,WPARAM a,LPARAM b){
        auto self=(EditorFixture*)GetWindowLongPtrW(w,GWLP_USERDATA);
        if(!self)return DefWindowProcW(w,m,a,b);
        switch(m){
        case WM_CLOSE:self->done=true;return 0;
        case WM_COMMAND:
            if(HIWORD(a)==EN_CHANGE&&HWND(b)==self->edit)self->changed++;
            return 0;
        case WM_ERASEBKGND:return TRUE;
        case WM_PAINT:{
            PAINTSTRUCT ps{};HDC dc=BeginPaint(w,&ps);
            FillRect(dc,&ps.rcPaint,GetSysColorBrush(COLOR_WINDOW));
            SetBkMode(dc,TRANSPARENT);
            auto old=SelectObject(dc,self->font);
            wchar_t stats[460]{};
            swprintf(stats,std::size(stats),L"点击下方的输入框，输入几个字，再点击这行文字。\n\n"
                L"系统插入点   %ls         输入框边界   %ls         返回跟随   %ls\n"
                L"已避让   %d 帧          遮挡   %d 帧           输入变化   %d 次",
                self->native?L"已定位":L"待定位",self->accessible?L"已定位":L"待定位",
                self->back?L"成功":L"待测试",self->parked,self->covered,self->changed);
            RECT box{24,20,724,180};
            DrawTextW(dc,stats,-1,&box,DT_LEFT|DT_NOPREFIX);
            SelectObject(dc,old);EndPaint(w,&ps);return 0;
        }
        }
        return DefWindowProcW(w,m,a,b);
    }
    bool overlapsInk(RECT area){
        RECT r{},overlap{};
        if(!GetWindowRect(app.pet.window,&r)||!IntersectRect(&overlap,&r,&area))return false;
        auto& surface=app.pet.frame;
        for(int y=overlap.top;y<overlap.bottom;++y)for(int x=overlap.left;x<overlap.right;++x)
            if(surface.pixels[(y-r.top)*surface.width+(x-r.left)]>>24)return true;
        return false;
    }
    int run(){
        app.test=true;
        if(!app.init(false))return 2;
        WNDCLASSW wc{};
        wc.hCursor=app.arrow;wc.hInstance=module();wc.lpszClassName=L"InkPaw.Test.Text";
        wc.lpfnWndProc=procedure;
        if(!RegisterClassW(&wc))return 3;
        RECT screen=app.monitor.work;
        window=CreateWindowExW(WS_EX_APPWINDOW,wc.lpszClassName,L"InkPaw · 输入避让测试",
             WS_OVERLAPPED|WS_CAPTION|WS_SYSMENU|WS_CLIPCHILDREN,
             (screen.left+screen.right)/2-360,(screen.top+screen.bottom)/2-216,
             724,432,nullptr,nullptr,module(),nullptr);
        if(!window)return 4;
        SetWindowLongPtrW(window,GWLP_USERDATA,LONG_PTR(this));
        font=CreateFontW(-18,0,0,0,FW_NORMAL,0,0,0,DEFAULT_CHARSET,OUT_DEFAULT_PRECIS,
                         CLIP_DEFAULT_PRECIS,CLEARTYPE_QUALITY,DEFAULT_PITCH,L"Microsoft YaHei UI");
        edit=CreateWindowExW(WS_EX_CLIENTEDGE,L"EDIT",L"",
             WS_CHILD|WS_VISIBLE|ES_MULTILINE|ES_WANTRETURN|ES_AUTOVSCROLL,24,241,664,118,
             window,(HMENU)100,module(),nullptr);
        if(!edit)return 5;
        SendMessageW(edit,WM_SETFONT,WPARAM(font),TRUE);
        ShowWindow(window,SW_SHOW);UpdateWindow(window);
        app.test=false;
        app.config.mode=0;app.config.size=84;app.config.rest=6;
        app.config.sound=app.config.volume=false;app.config.hotkey=0;
        RAWINPUTDEVICE mouse{1,2,0,app.ctrl};
        app.raw=RegisterRawInputDevices(&mouse,1,sizeof(mouse))!=FALSE;
        Timer timer;
        double start=now(),refresh=0;
        while(!done&&now()-start<100){
            MSG msg;
            while(PeekMessageW(&msg,nullptr,0,0,PM_REMOVE)){
                TranslateMessage(&msg);DispatchMessageW(&msg);
            }
            double t=now();
            if(t<app.nextFrame){timer.restUntil(app.nextFrame);continue;}
            if(window==GetForegroundWindow()&&GetAncestor(WindowFromPoint(mousePoint()),GA_ROOT)==window){
                RECT area{};GetWindowRect(edit,&area);
                if(GetFocus()==edit){
                    auto answer=nativeField();
                    native|=answer.hasCaret()&&answer.hasField();
                    if(!looked){looked=true;ticket=alternate.ask(window);}
                    FieldInfo result;
                    if(alternate.poll(ticket,result)){
                        ticket=0;
                        accessible=(result.edit||result.document)&&result.hasField()&&
                            std::abs(result.field.top-area.top)<6&&std::abs(result.field.right-area.right)<6;
                    }
                }
                app.graphics(t);
                if(app.space.stage==TextSpace::Leaving)left=true;
                if(app.space.stage==TextSpace::Parked){
                    ++parked;
                    if(!app.pet.visible)++missed;
                    if(overlapsInk(area))++covered;
                }
                if(parked&&app.space.stage==TextSpace::Following)back=true;
            }else{
                if(app.pet.visible)app.hideLayers();
                app.activeHz=24;
            }
            if(t>=refresh){
                RECT top{16,10,706,135};
                InvalidateRect(window,&top,FALSE);refresh=t+.15;
            }
            FrameClock::advance(app.nextFrame,t,app.activeHz);
            timer.restUntil(app.nextFrame);
        }
        app.hideLayers();alternate.close();app.test=true;app.shutdown();
        DestroyWindow(window);DeleteObject(font);
        printf("caret=%d field=%d entered=%d parked=%d overlap=%d lost=%d edits=%d followed=%d\n",
               native,accessible,left,parked,covered,missed,changed,back);
        return native&&accessible&&left&&parked&&!covered&&!missed&&changed&&back?0:1;
    }
};
int wmain(){
    SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
    HRESULT hr=CoInitializeEx(nullptr,COINIT_APARTMENTTHREADED);
    int result=EditorFixture{}.run();
    if(SUCCEEDED(hr))CoUninitialize();
    return result;
}
