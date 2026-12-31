#pragma once
#include "platform.hpp"
#include <winver.h>

namespace ink {
struct BuildIdentity {
    std::wstring version,filename;
    static BuildIdentity read(HANDLE process){
        wchar_t path[32768];DWORD n=std::size(path);
        if(!QueryFullProcessImageNameW(process,0,path,&n))return {};
        return fromPath(path);
    }
    static BuildIdentity fromPath(const wchar_t* path){
        BuildIdentity result;
        DWORD dummy=0,bytes=GetFileVersionInfoSizeW(path,&dummy);
        if(!bytes)return {};
        std::vector<BYTE> block(bytes);
        if(!GetFileVersionInfoW(path,0,bytes,block.data()))return {};
        UINT length=0;void* field=nullptr;
        if(!VerQueryValueW(block.data(),L"\\",&field,&length)||length<sizeof(VS_FIXEDFILEINFO))return {};
        const auto& v=*static_cast<const VS_FIXEDFILEINFO*>(field);
        if(v.dwSignature!=VS_FFI_SIGNATURE)return {};
        wchar_t text[60];
        swprintf(text,std::size(text),L"%u.%u.%u",unsigned(HIWORD(v.dwFileVersionMS)),
                 unsigned(LOWORD(v.dwFileVersionMS)),unsigned(HIWORD(v.dwFileVersionLS)));
        result.version=text;
        if(VerQueryValueW(block.data(),L"\\StringFileInfo\\080404B0\\OriginalFilename",&field,&length)&&length)
            result.filename=static_cast<const wchar_t*>(field);
        return result;
    }
    std::wstring label()const{
        return version.empty()?L"未知版本":version+(filename==L"InkPaw-Original.exe"?L"（原创版）":L"");
    }
    bool same(const BuildIdentity& b)const{
        return !version.empty()&&version==b.version&&!filename.empty()&&filename==b.filename;
    }
};

struct Instance {
    HANDLE mutex=nullptr;
    bool switched=false;
    ~Instance(){if(mutex)CloseHandle(mutex);}
    enum Result { Owned, Reopened, Declined, Busy, Failed };
    // Release this process's reference before waiting. Only an exclusive
    // re-create after orderly shutdown permits the next settings writer.
    Result obtain(const wchar_t* name){
        mutex=CreateMutexW(nullptr,FALSE,name);
        if(!mutex)return Failed;
        if(GetLastError()!=ERROR_ALREADY_EXISTS)return Owned;
        CloseHandle(mutex);mutex=nullptr;
        return Busy;
    }
    template<class Confirm>
    Result handover(const wchar_t* name,HWND other,HANDLE process,WPARAM action,Confirm confirm){
        auto current=BuildIdentity::read(process);
        auto target=BuildIdentity::read(GetCurrentProcess());
        DWORD pid=GetProcessId(process),actual=0;
        if(!pid)return Failed;
        bool same=current.same(target);
        if(!same&&!confirm(current,target))return Declined;
        GetWindowThreadProcessId(other,&actual);
        if(actual!=pid||WaitForSingleObject(process,0)!=WAIT_TIMEOUT)return Failed;
        if(same){
            AllowSetForegroundWindow(pid);
            return PostMessageW(other,WM_REOPEN,action,0)?Reopened:Failed;
        }
        if(!PostMessageW(other,WM_QUIT_INK,0,0)||WaitForSingleObject(process,4500)!=WAIT_OBJECT_0)return Failed;
        Result result=obtain(name);
        switched=result==Owned;
        return result;
    }
    Result enter(WPARAM action,bool quiet){
        auto result=obtain(MUTEX_NAME);
        if(result!=Busy)return result;
        HWND other=FindWindowW(CTRL_CLASS,APP_NAME);
        DWORD pid=0;GetWindowThreadProcessId(other,&pid);
        if(!pid)return Failed;
        HANDLE process=OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION|SYNCHRONIZE,FALSE,pid);
        if(!process)return Failed;
        result=handover(MUTEX_NAME,other,process,action,[quiet](const BuildIdentity& from,const BuildIdentity& to){
            if(quiet)return false;
            auto msg=L"当前正在运行墨爪 "+from.label()+L"。\n要退出它并切换到 "+to.label()+
                     L" 吗？\n\n退出时会恢复指针。切换后可重新打开旧版 EXE 回退。选择「否」会保留当前版本。";
            return MessageBoxW(nullptr,msg.c_str(),APP_NAME,MB_YESNO|MB_ICONQUESTION|MB_DEFBUTTON2)==IDYES;
        });
        CloseHandle(process);
        return result;
    }
};
} // namespace ink
