#pragma once
#include "platform.hpp"
#include <commdlg.h>

namespace ink {
// The source file is never kept open. Selection is private to the preview
// until the user applies it. Uninstall affects only the managed copy.
struct ThemePreview {
    MailTheme colors;
    bool pending=false;
    void begin(const MailTheme& installed){colors=installed;pending=false;}
    void choose(MailTheme next){colors=next;pending=true;}
    static std::wstring path(bool create){
        auto ini=Settings::file(create);
        if(ini.empty())return {};
        return ini.substr(0,ini.find_last_of(L'\\')+1)+(originalEdition?L"mail-check.inkpaw":L"mail.inkpaw");
    }
    void browse(HWND owner){
        wchar_t name[MAX_PATH]{};
        OPENFILENAMEW open{sizeof(open)};open.hwndOwner=owner;
        open.lpstrTitle=L"选择邮差配色包";
        open.lpstrFilter=L"InkPaw 配色包 (*.inkpaw)\0*.inkpaw\0";
        open.lpstrFile=name;open.nMaxFile=std::size(name);
        open.Flags=OFN_FILEMUSTEXIST|OFN_PATHMUSTEXIST|OFN_NOCHANGEDIR|OFN_DONTADDTORECENT;
        if(!GetOpenFileNameW(&open))return;
        if(!_wcsicmp(name,path(false).c_str())){
            MessageBoxW(owner,L"这是已安装的副本。请选择另一份配色包。",APP_NAME,MB_ICONINFORMATION);
            return;
        }
        auto next=MailTheme::read(name);
        if(next.custom)choose(next);
        else MessageBoxW(owner,L"无法读取此配色包，或版本不兼容。原配色已保留。",APP_NAME,MB_ICONWARNING);
    }
    bool apply(MailTheme& installed,const std::wstring& target){
        if(!pending)return true;
        if(target.empty())return false;
        if(colors.custom?!colors.install(target):!MailTheme::removeInstalled(target))return false;
        installed=colors;pending=false;
        return true;
    }
};
} // namespace ink
