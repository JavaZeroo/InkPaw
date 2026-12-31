#pragma once
// This runs only on editor-session's private desktop. Never capture a user's
// screen. Verify only properties on our own layered windows.
static int checkCaptureWindows(App& a){
    using namespace ink;
    VERIFY(a.test&&a.isolated&&!a.config.excludePet&&a.pet.window);
    a.setPetCapture(true);
    if(!WindowsCapture::supported()){
        VERIFY(!a.config.excludePet&&a.capture.state==PetCapture::Unavailable);
        std::puts("Capture: desktop composition or Windows build unavailable, checked normal fallback.");
        return 0;
    }
    if(!a.config.excludePet){
        VERIFY(a.capture.state==PetCapture::Failed||a.capture.state==PetCapture::Unknown);
        std::puts("Capture: display affinity not accepted on this desktop, checked warning and unchanged preference.");
        return 0;
    }
    VERIFY(a.capture.state==PetCapture::Excluded);
    auto exact=[](HWND window,DWORD wanted){
        DWORD value=0;
        return GetWindowDisplayAffinity(window,&value)&&value==wanted;
    };
    int checked=0;
    for(int mode=0;mode<pointerModes;++mode)for(float size:{84.f,168.f,416.f}){
        a.config.mode=mode;
        a.setPetCapture(true);
        VERIFY(a.mark.draw({500,420},2,size/84,false));
        VERIFY(a.paintPet({320,360},size,sample(Run,.3f)));
        VERIFY(exact(a.pet.window,WindowsCapture::exclude));
        VERIFY(exact(a.mark.layer.window,WDA_NONE));
        a.mainMessage(a.ctrl,WM_DISPLAYCHANGE,0,0);
        VERIFY(a.config.excludePet&&exact(a.pet.window,WindowsCapture::exclude));
        a.systemPause(App::DisplayOff,true);a.systemPause(App::DisplayOff,false);
        VERIFY(exact(a.pet.window,WindowsCapture::exclude)&&a.config.mode==mode);
        a.setPetCapture(false);
        VERIFY(!a.config.excludePet&&exact(a.pet.window,WDA_NONE)&&exact(a.mark.layer.window,WDA_NONE));
        VERIFY(a.config.mode==mode&&!a.guard.data&&!a.writePending);
        ++checked;
    }
    a.setPetCapture(true);
    a.doPanel(Panel::Reset);
    VERIFY(!a.config.excludePet&&exact(a.pet.window,WDA_NONE));
    a.hideLayers();
    std::printf("PASS: %d private pet-layer affinity cycles, marker unchanged, display reset, wake and preference reset.\n",checked);
    return 0;
}
