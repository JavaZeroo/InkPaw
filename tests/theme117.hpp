#pragma once
#include "../src/mail-theme.hpp"

static int testTheme117(){
    CHECK(CreateDirectoryW(L"build",nullptr)||GetLastError()==ERROR_ALREADY_EXISTS);
    auto dir=L"build\\mail-theme-"+std::to_wstring(GetCurrentProcessId())+L"-"+std::to_wstring(GetTickCount64());
    CHECK(CreateDirectoryW(dir.c_str(),nullptr));
    const auto source=dir+L"\\sea.inkpaw",dest=dir+L"\\installed.inkpaw";
    auto put=[](const std::wstring& file,const std::string& text){
        HANDLE f=CreateFileW(file.c_str(),GENERIC_WRITE,0,nullptr,CREATE_ALWAYS,FILE_ATTRIBUTE_NORMAL,nullptr);
        if(f==INVALID_HANDLE_VALUE)return false;
        DWORD n=0;
        bool ok=WriteFile(f,text.data(),DWORD(text.size()),&n,nullptr)&&n==text.size();
        return CloseHandle(f)&&ok;
    };
    auto fallback=[](const MailTheme& t){
        return !t.custom&&t.leather==0xb9552b&&t.trim==0xffbe56&&t.flap==0xdf7634;
    };
    auto sea=[](const MailTheme& t){
        return t.custom&&t.leather==0x156d89&&t.trim==0x78e0cc&&t.flap==0x36aac1;
    };
    CHECK(fallback(MailTheme::read(dest))&&fallback(MailTheme::read(dir)));
    CHECK(!MailTheme{}.install(dest)&&!MailTheme::removeInstalled(dir));
    const std::string row="InkPaw-Mail 1 #156d89 #78E0cC #36AAC1";
    for(const char* end:{"","\n","\r\n"}){
        CHECK(put(source,row+end));
        CHECK(sea(MailTheme::read(source)));
    }
    MailTheme pack=MailTheme::read(source);
    CHECK(pack.install(dest)&&sea(MailTheme::read(dest)));
    for(const auto& bad:{std::string(),std::string("InkPaw-Mail 2 #156D89 #78E0CC #36AAC1"),
            std::string("InkPaw-Mail 1 #156D89 #78E0CC #36AAC!"),row.substr(0,row.size()-1),
            row+"\r",row+"\n\n",row+std::string("\0",1),row+"\nfile=other.png",
            std::string("InkPaw-Mail 1 #156D89 https://example.invalid/"),row+std::string(65536,'X')}){
        CHECK(put(source,bad));
        auto rejected=MailTheme::read(source);
        CHECK(fallback(rejected)&&!rejected.install(dest)&&sea(MailTheme::read(dest)));
    }
    MailTheme oversized=pack;oversized.trim=0x1000000;
    CHECK(!oversized.install(dest)&&sea(MailTheme::read(dest)));
    CHECK(put(source,"InkPaw-Mail 1 #000000 #FFFFFF #010203\n"));
    MailTheme next=MailTheme::read(source);
    CHECK(next.custom&&next.leather==0&&next.trim==0xffffff&&next.flap==0x010203);
    HANDLE lock=CreateFileW(dest.c_str(),GENERIC_READ,FILE_SHARE_READ,nullptr,OPEN_EXISTING,0,nullptr);
    CHECK(lock!=INVALID_HANDLE_VALUE);
    bool replaced=next.install(dest),removed=MailTheme::removeInstalled(dest);
    CHECK(CloseHandle(lock));
    CHECK(!replaced&&!removed&&sea(MailTheme::read(dest)));
    CHECK(next.install(dest));
    MailTheme loaded=MailTheme::read(dest);
    CHECK(loaded.custom&&loaded.leather==0&&loaded.trim==0xffffff&&loaded.flap==0x010203);
    CHECK(MailTheme::removeInstalled(dest)&&MailTheme::removeInstalled(dest));
    CHECK(fallback(MailTheme::read(dest))&&MailTheme::read(source).custom);
    CHECK(put(dest,"InkPaw-Mail 9 #000000 #FFFFFF #010203\n")&&fallback(MailTheme::read(dest)));
    CHECK(MailTheme::removeInstalled(dest));
    CHECK(DeleteFileW(source.c_str())&&RemoveDirectoryW(dir.c_str()));
    std::printf("PASS: local mail colors, strict parsing, interrupted replacement, removal and fallback.\n");
    return 0;
}
