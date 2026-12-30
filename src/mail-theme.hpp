#pragma once
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <string>

namespace ink {
// One ASCII line, with an optional LF or CRLF. Only the three RGB values
// survive import. Neither source bytes nor paths are needed by the renderer.
struct MailTheme {
    bool custom=false;
    uint32_t leather=0xb9552b,trim=0xffbe56,flap=0xdf7634;

    static MailTheme read(const std::wstring& file){
        if(!regular(file,false))return {};
        HANDLE f=CreateFileW(file.c_str(),GENERIC_READ,FILE_SHARE_READ|FILE_SHARE_DELETE,nullptr,
                             OPEN_EXISTING,FILE_FLAG_OPEN_REPARSE_POINT,nullptr);
        if(f==INVALID_HANDLE_VALUE)return {};
        constexpr char header[]="InkPaw-Mail 1";
        constexpr DWORD prefix=sizeof(header)-1,length=prefix+3*8;
        char text[length+2];
        DWORD bytes=0;
        BY_HANDLE_FILE_INFORMATION info{};
        bool ok=GetFileType(f)==FILE_TYPE_DISK&&GetFileInformationByHandle(f,&info)&&
            !(info.dwFileAttributes&(FILE_ATTRIBUTE_DIRECTORY|FILE_ATTRIBUTE_REPARSE_POINT))&&
            !info.nFileSizeHigh&&info.nFileSizeLow>=length&&info.nFileSizeLow<=sizeof(text)&&
            ReadFile(f,text,sizeof(text),&bytes,nullptr)&&bytes==info.nFileSizeLow;
        CloseHandle(f);
        if(!ok||std::memcmp(text,header,prefix)!=0)return {};
        if(bytes==length+2&&(text[length]!='\r'||text[length+1]!='\n'))return {};
        if(bytes==length+1&&text[length]!='\n')return {};
        MailTheme colors;
        const char* p=text+prefix;
        for(auto channel:{&colors.leather,&colors.trim,&colors.flap}){
            if(*p++!=' '||*p++!='#')return {};
            uint32_t rgb=0;
            for(int i=0;i<6;++i){
                char c=*p++;
                int digit=c>='0'&&c<='9'?c-'0':c>='A'&&c<='F'?c-'A'+10:c>='a'&&c<='f'?c-'a'+10:-1;
                if(digit<0)return {};
                rgb=rgb*16+uint32_t(digit);
            }
            *channel=rgb;
        }
        colors.custom=true;
        return colors;
    }

    // The host supplies only its own fixed installation path. A sibling
    // file allows an atomic replacement without editing the live copy.
    bool install(const std::wstring& dedicated)const{
        if(!custom||(leather|trim|flap)>0xffffff||!regular(dedicated,true))return false;
        char text[48];
        int n=std::snprintf(text,sizeof(text),"InkPaw-Mail 1 #%06X #%06X #%06X\n",
                            unsigned(leather),unsigned(trim),unsigned(flap));
        if(n<=0||size_t(n)>=sizeof(text))return false;
        auto temp=dedicated+L"."+std::to_wstring(GetCurrentProcessId())+L"."+
                  std::to_wstring(GetTickCount64())+L".tmp";
        HANDLE f=CreateFileW(temp.c_str(),GENERIC_WRITE,0,nullptr,CREATE_NEW,FILE_ATTRIBUTE_NORMAL,nullptr);
        if(f==INVALID_HANDLE_VALUE)return false;
        DWORD wrote=0;
        bool ok=WriteFile(f,text,DWORD(n),&wrote,nullptr)&&wrote==DWORD(n)&&FlushFileBuffers(f);
        if(!CloseHandle(f))ok=false;
        if(ok&&MoveFileExW(temp.c_str(),dedicated.c_str(),MOVEFILE_REPLACE_EXISTING|MOVEFILE_WRITE_THROUGH))
            return true;
        DeleteFileW(temp.c_str());
        return false;
    }

    static bool removeInstalled(const std::wstring& dedicated){
        if(!regular(dedicated,true))return false;
        if(DeleteFileW(dedicated.c_str()))return true;
        DWORD error=GetLastError();
        return error==ERROR_FILE_NOT_FOUND||error==ERROR_PATH_NOT_FOUND;
    }
private:
    static bool regular(const std::wstring& path,bool allowMissing){
        if(path.empty()||path.find(L'\0')!=std::wstring::npos)return false;
        DWORD attrs=GetFileAttributesW(path.c_str());
        if(attrs!=INVALID_FILE_ATTRIBUTES)return !(attrs&(FILE_ATTRIBUTE_DIRECTORY|FILE_ATTRIBUTE_REPARSE_POINT));
        DWORD error=GetLastError();
        return allowMissing&&(error==ERROR_FILE_NOT_FOUND||error==ERROR_PATH_NOT_FOUND);
    }
};
} // namespace ink
