#pragma once
#include "instance.hpp"

namespace ink {
// Look only at our per-user link. Reading a shortcut must never resolve it,
// launch its target, search for a moved executable or rewrite its contents.
struct LoginShortcut {
    std::wstring link,exe;
    LoginShortcut(){
        wchar_t file[32768]{};
        DWORD n=GetModuleFileNameW(nullptr,file,DWORD(std::size(file)));
        PWSTR dir=nullptr;
        if(n&&n<std::size(file)&&SUCCEEDED(SHGetKnownFolderPath(FOLDERID_Startup,0,nullptr,&dir))){
            exe.assign(file,n);link=std::wstring(dir)+L"\\InkPaw.lnk";CoTaskMemFree(dir);
        }
    }
    enum State{Missing,Enabled,Moved,Conflict};
    struct Entry {
        State state=Conflict;
        std::wstring target;
        FILETIME modified{};
        bool same(const Entry& b)const{
            return state==b.state&&target==b.target&&!CompareFileTime(&modified,&b.modified);
        }
    };
    static bool previous(const std::wstring& path){
        // Older releases marked the shortcut with an exact description and
        // arguments. Recognize the original local filename only after checking
        // both. If a file still exists, also require its InkPaw version info.
        if(path.size()<4||path[1]!=L':'||path[2]!=L'\\'||
           !RuleBook::same(path.substr(path.find_last_of(L'\\')+1),L"InkPaw.exe"))return false;
        auto drive=GetDriveTypeW(path.substr(0,3).c_str());
        if(drive!=DRIVE_FIXED&&drive!=DRIVE_REMOVABLE)return false;
        DWORD attr=GetFileAttributesW(path.c_str());
        if(attr==INVALID_FILE_ATTRIBUTES){
            auto error=GetLastError();
            return error==ERROR_FILE_NOT_FOUND||error==ERROR_PATH_NOT_FOUND;
        }
        if(attr&(FILE_ATTRIBUTE_DIRECTORY|FILE_ATTRIBUTE_REPARSE_POINT))return false;
        auto id=BuildIdentity::fromPath(path.c_str());
        return !id.version.empty()&&id.filename==L"InkPaw.exe";
    }
    Entry inspect()const{
        if(link.empty()||exe.empty())return {};
        WIN32_FILE_ATTRIBUTE_DATA attr{};
        if(!GetFileAttributesExW(link.c_str(),GetFileExInfoStandard,&attr))
            return GetLastError()==ERROR_FILE_NOT_FOUND?Entry{Missing}:Entry{};
        if(attr.dwFileAttributes&(FILE_ATTRIBUTE_REPARSE_POINT|FILE_ATTRIBUTE_DIRECTORY))return {};
        IShellLinkW* s=nullptr;IPersistFile* f=nullptr;
        if(FAILED(CoCreateInstance(CLSID_ShellLink,nullptr,CLSCTX_INPROC_SERVER,IID_PPV_ARGS(&s))))return {};
        wchar_t file[32768]{},args[1024]{},description[512]{};
        bool ok=SUCCEEDED(s->QueryInterface(IID_PPV_ARGS(&f)))&&SUCCEEDED(f->Load(link.c_str(),STGM_READ))&&
                s->GetPath(file,int(std::size(file)),nullptr,SLGP_RAWPATH)==S_OK&&file[0]&&
                SUCCEEDED(s->GetArguments(args,int(std::size(args))))&&!wcscmp(args,L"--quiet")&&
                SUCCEEDED(s->GetDescription(description,int(std::size(description))))&&!wcscmp(description,L"墨爪 InkPaw");
        if(f)f->Release();
        s->Release();
        if(!ok)return {};
        State state=RuleBook::same(file,exe)?Enabled:previous(file)?Moved:Conflict;
        return {state,file,attr.ftLastWriteTime};
    }
    State read()const{return inspect().state;}
    bool write(const Entry& expected)const{
        auto slash=link.find_last_of(L'\\');
        if(slash==std::wstring::npos)return false;
        wchar_t temp[MAX_PATH]{};
        if(!GetTempFileNameW(link.substr(0,slash).c_str(),L"ipw",0,temp))return false;
        IShellLinkW* s=nullptr;IPersistFile* f=nullptr;
        bool ok=SUCCEEDED(CoCreateInstance(CLSID_ShellLink,nullptr,CLSCTX_INPROC_SERVER,IID_PPV_ARGS(&s)))&&
                SUCCEEDED(s->SetPath(exe.c_str()))&&SUCCEEDED(s->SetArguments(L"--quiet"))&&
                SUCCEEDED(s->SetDescription(L"墨爪 InkPaw"))&&SUCCEEDED(s->QueryInterface(IID_PPV_ARGS(&f)))&&
                SUCCEEDED(f->Save(temp,TRUE));
        if(f)f->Release();
        if(s)s->Release();
        // Do not replace a shortcut that appeared or changed during the dialog.
        DWORD flags=MOVEFILE_WRITE_THROUGH|(expected.state==Moved?MOVEFILE_REPLACE_EXISTING:0);
        if(ok&&expected.same(inspect())&&MoveFileExW(temp,link.c_str(),flags))return true;
        DeleteFileW(temp);return false;
    }
    bool change(bool on)const{
        Entry e=inspect();
        if(e.state==Moved||e.state==Conflict)return false;
        if(on==(e.state==Enabled))return true;
        return on?write(e):DeleteFileW(link.c_str())!=FALSE;
    }
    template<class Confirm>
    bool review(const Entry& original,bool repair,Confirm confirm)const{
        if(original.state!=Moved||!confirm(original.target,exe))return false;
        if(!original.same(inspect()))return false;
        return repair?write(original):DeleteFileW(link.c_str())!=FALSE;
    }
};
} // namespace ink
