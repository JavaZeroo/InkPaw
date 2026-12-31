// Optional integration check for the native Windows capture API. See
// docs/validation-1.20.md. This is a standalone test, never linked into InkPaw.
// Use our own two non-activating, off-screen HWNDs only. No desktop or monitor
// capture, no input, no user profile. Report counts and discard the textures.
#include "application.hpp"
#include <cstdio>
#include <d3d11.h>
#include <winstring.h>
#include <roapi.h>
#include <wrl/client.h>
// MinGW-w64 defines boolean and BYTE as the same type. Skip its duplicate
// IReference specialization. This probe uses neither of those interfaces.
#ifdef __MINGW32__
#define ____FIReference_1_boolean_INTERFACE_DEFINED__
#endif
#include <windows.graphics.capture.h>
#include <windows.graphics.capture.interop.h>
#include <windows.graphics.directx.direct3d11.h>

using namespace ink;
namespace CAP=ABI::Windows::Graphics::Capture;
using Microsoft::WRL::ComPtr;

template<class T> HRESULT factory(const wchar_t* name,T** x){
    HSTRING str{};
    auto result=WindowsCreateString(name,UINT(wcslen(name)),&str);
    if(SUCCEEDED(result))result=RoGetActivationFactory(str,__uuidof(T),(void**)x);
    WindowsDeleteString(str);
    return result;
}

// MinGW lacks the Direct3D11 WinRT interop header.
extern "C" HRESULT WINAPI CreateDirect3D11DeviceFromDXGIDevice(IDXGIDevice*,IInspectable**);
namespace GX=ABI::Windows::Graphics::DirectX;
namespace D11=ABI::Windows::Graphics::DirectX::Direct3D11;
struct SurfaceAccess: IUnknown{
    virtual HRESULT STDMETHODCALLTYPE GetInterface(REFIID,void**)=0;
};
constexpr GUID accessIID{0xa9b3d012,0x3df2,0x4ee3,{0xb8,0xd1,0x86,0x95,0xf4,0x57,0xd3,0xc1}};
#define SAFE(X) do{HRESULT r=(X);if(FAILED(r)){printf("line=%d hr=%lx\n",__LINE__,r);return -1;}}while(false)
template<class T> void done(ComPtr<T>& v){
    ComPtr<ABI::Windows::Foundation::IClosable> clos;
    if(v&&SUCCEEDED(v.As(&clos)))clos->Close();
    v.Reset();
}
int countPixels(CAP::IGraphicsCaptureItem* item,ABI::Windows::Graphics::SizeInt32 sz){
    ComPtr<ID3D11Device> d3;
    ComPtr<ID3D11DeviceContext> dc;
    HRESULT r0=D3D11CreateDevice(nullptr,D3D_DRIVER_TYPE_HARDWARE,nullptr,D3D11_CREATE_DEVICE_BGRA_SUPPORT,nullptr,0,D3D11_SDK_VERSION,&d3,nullptr,&dc);
    if(FAILED(r0))SAFE(D3D11CreateDevice(nullptr,D3D_DRIVER_TYPE_WARP,nullptr,D3D11_CREATE_DEVICE_BGRA_SUPPORT,nullptr,0,D3D11_SDK_VERSION,&d3,nullptr,&dc));
    ComPtr<IDXGIDevice> dx;
    SAFE(d3.As(&dx));
    ComPtr<IInspectable> raw;
    SAFE(CreateDirect3D11DeviceFromDXGIDevice(dx.Get(),&raw));
    ComPtr<D11::IDirect3DDevice> device;SAFE(raw.As(&device));
    ComPtr<CAP::IDirect3D11CaptureFramePoolStatics2> statics;
    SAFE(factory(L"Windows.Graphics.Capture.Direct3D11CaptureFramePool",statics.GetAddressOf()));
    ComPtr<CAP::IDirect3D11CaptureFramePool> pool;
    SAFE(statics->CreateFreeThreaded(device.Get(),GX::DirectXPixelFormat(87),2,sz,&pool));
    ComPtr<CAP::IGraphicsCaptureSession> session;
    SAFE(pool->CreateCaptureSession(item,&session));
    ComPtr<CAP::IGraphicsCaptureSession2> s2;
    if(SUCCEEDED(session.As(&s2)))s2->put_IsCursorCaptureEnabled(false);
    SAFE(session->StartCapture());
    ComPtr<CAP::IDirect3D11CaptureFrame> f;
    for(int i=0;i<100&&!f;i++){
        MSG msg;
        while(PeekMessageW(&msg,nullptr,0,0,PM_REMOVE)){TranslateMessage(&msg);DispatchMessageW(&msg);}
        ::Sleep(10);
        SAFE(pool->TryGetNextFrame(&f));
    }
    int colored=0,opaque=0,all=0;
    if(f){
        ComPtr<D11::IDirect3DSurface> surf;SAFE(f->get_Surface(&surf));
        ComPtr<SurfaceAccess> acc;SAFE(surf->QueryInterface(accessIID,(void**)acc.GetAddressOf()));
        ComPtr<ID3D11Texture2D> tex;SAFE(acc->GetInterface(IID_PPV_ARGS(tex.GetAddressOf())));
        D3D11_TEXTURE2D_DESC desc{};tex->GetDesc(&desc);desc.Usage=D3D11_USAGE_STAGING;
        desc.BindFlags=desc.MiscFlags=0;desc.CPUAccessFlags=D3D11_CPU_ACCESS_READ;
        ComPtr<ID3D11Texture2D> cpu;SAFE(d3->CreateTexture2D(&desc,nullptr,&cpu));
        dc->CopyResource(cpu.Get(),tex.Get());
        D3D11_MAPPED_SUBRESOURCE pixels{};SAFE(dc->Map(cpu.Get(),0,D3D11_MAP_READ,0,&pixels));
        for(UINT row=0;row<desc.Height;++row)for(UINT x=0;x<desc.Width;++x){
            auto p=*(DWORD*)((BYTE*)pixels.pData+row*pixels.RowPitch+4*x);
            colored+=(p&0xffffff)>0;opaque+=(p>>24)>0;++all;
        }
        dc->Unmap(cpu.Get(),0);done(f);
    }
    done(session);done(pool);
    printf("all=%d colored=%d visible=%d\n",all,colored,opaque);
    // No frame and a black frame are different observations.
    return all?colored:-2;
}

int sampleWindow(IGraphicsCaptureItemInterop* inter,HWND w){
    DWORD pid=0;GetWindowThreadProcessId(w,&pid);
    if(pid!=GetCurrentProcessId()||MonitorFromWindow(w,MONITOR_DEFAULTTONULL))return -1;
    ComPtr<CAP::IGraphicsCaptureItem> item;
    SAFE(inter->CreateForWindow(w,__uuidof(CAP::IGraphicsCaptureItem),(void**)item.GetAddressOf()));
    ABI::Windows::Graphics::SizeInt32 size{};
    SAFE(item->get_Size(&size));
    if(size.Width<=0||size.Height<=0)return -1;
    return countPixels(item.Get(),size);
}

int check(){
    if(!WindowsCapture::supported())return 77;
    LONG x=GetSystemMetrics(SM_XVIRTUALSCREEN)-1720;
    if(x<-32000)return 77;
    WNDCLASSEXW wc{sizeof(wc)};
    wc.hInstance=module();wc.lpfnWndProc=layerProc;wc.lpszClassName=LAYER_CLASS;
    if(!RegisterClassExW(&wc))return 2;
    ComPtr<IGraphicsCaptureItemInterop> inter;
    SAFE(factory(L"Windows.Graphics.Capture.GraphicsCaptureItem",inter.GetAddressOf()));
    Layer pet;Marker marker;Artist artist;PetCapture capture;
    if(!pet.create())return 3;
    for(int scale:{1,2}){
        int visible[3]{},paw[3]{};
        for(int stage=0;stage<3;stage++){
            if(!pet.frame.resize(182*scale,217*scale))return 4;
            artist.paint(pet.frame.pixels,pet.frame.width,pet.frame.height,84*scale,
                         {91.f*scale,110.f*scale},sample(Walk,.32f));
            if(!pet.present({x,225})||!marker.draw({x+450,329},2,float(scale),false))return 5;
            if(!capture.set(pet.window,stage==1))return 6;
            DwmFlush();
            std::printf("scale=%d stage=%d pet ",scale,stage);
            visible[stage]=sampleWindow(inter.Get(),pet.window);
            std::printf("scale=%d stage=%d paw ",scale,stage);
            paw[stage]=sampleWindow(inter.Get(),marker.layer.window);
        }
        if(visible[0]<=0||visible[1]!=-2||visible[2]!=visible[0]||
           paw[0]<=0||paw[1]!=paw[0]||paw[2]!=paw[0])return 7;
    }
    marker.layer.close();pet.close();
    std::puts("PASS: positive controls before and after exclusion, no pet frame during exclusion, paw unchanged.");
    return 0;
}

int main(){
    SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
    if(FAILED(RoInitialize(RO_INIT_MULTITHREADED)))return 77;
    int result=check();
    RoUninitialize();
    return result;
}
