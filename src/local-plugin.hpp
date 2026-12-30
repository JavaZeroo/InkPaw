#pragma once
#include "platform.hpp"
#include "pet-plugin.hpp"

namespace ink {
// One explicit, process-lifetime native extension. No directory scanning,
// saved DLL paths or late replacement of code in a running instance.
class LocalPlugin {
    HMODULE library=nullptr;
    static bool hasPortrait(){
        constexpr int w=168,h=182;
        std::vector<Color> pixels(w*h);
        Canvas canvas;canvas.begin(pixels.data(),w,h,1.5f,{84,113});
        auto pose=sample(Sit,.14f,0);
        Rig rig(pose,LocalPet);
        localRenderer->draw(canvas,rig,irises[0],false);
        return canvas.bodyDrawn&&
               std::count_if(pixels.begin(),pixels.end(),[](Color p){return (p>>24)>128;})>64;
    }
public:
    LocalPlugin()=default;
    LocalPlugin(const LocalPlugin&)=delete;
    LocalPlugin& operator=(const LocalPlugin&)=delete;
    ~LocalPlugin(){
        if(library){clearRenderer();FreeLibrary(library);}
    }
    static bool localFile(const std::wstring& path){
        if(path.size()<8||path[1]!=L':'||path[2]!=L'\\'||_wcsicmp(path.c_str()+path.size()-4,L".dll"))return false;
        auto root=path.substr(0,3);
        if(GetDriveTypeW(root.c_str())!=DRIVE_FIXED)return false;
        auto attr=GetFileAttributesW(path.c_str());
        return attr!=INVALID_FILE_ATTRIBUTES&&!(attr&(FILE_ATTRIBUTE_DIRECTORY|FILE_ATTRIBUTE_REPARSE_POINT));
    }
    // The caller must obtain consent first. Checking ABI data does not
    // sandbox native code. Only load files built and trusted by the user.
    bool openTrusted(const std::wstring& path){
        if(library||!localFile(path))return false;
        auto handle=LoadLibraryExW(path.c_str(),nullptr,LOAD_LIBRARY_SEARCH_SYSTEM32);
        if(!handle)return false;
        FARPROC symbol=GetProcAddress(handle,"InkPawPetV1");
        QueryPet query=nullptr;
        static_assert(sizeof(query)==sizeof(symbol));
        std::memcpy(&query,&symbol,sizeof(query));
        if(query&&installRenderer(query())){
            if(hasPortrait()){library=handle;return true;}
            clearRenderer();
        }
        FreeLibrary(handle);
        return false;
    }
    bool request(const std::wstring& path){
        if(localFile(path)){
            auto msg=L"仅本次加载此本机插件？\n\n"+path+
                L"\n\n原生插件将以当前用户权限运行。仅在你了解并信任其来源时继续。";
            if(MessageBoxW(nullptr,msg.c_str(),APP_NAME,MB_ICONWARNING|MB_YESNO|MB_DEFBUTTON2)!=IDYES)return false;
            if(openTrusted(path))return true;
        }
        MessageBoxW(nullptr,L"无法加载插件。请检查本地完整路径、文件和版本。本次使用内置宠物。",APP_NAME,MB_OK|MB_ICONWARNING);
        return false;
    }
};
} // namespace ink
