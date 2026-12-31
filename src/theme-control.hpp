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
// Try-on choices live entirely in the preview. Only the palette and
// outfit can be committed. Changing the model never writes Settings::pet.
struct OutfitTrial {
    ThemePreview palette;
    int model=-1,reaction=-1;
    bool active()const{return model>=0;}
    void start(const Settings& cfg){
        palette.begin(cfg.theme);model=cfg.pet;reaction=-1;
    }
    void cancel(){*this={};}
    int index()const{
        for(int i=0;i<petCatalog.size();++i)if(petCatalog[i]==model)return i;
        return 0;
    }
    void cycle(int direction){
        if(active())model=petCatalog[(index()+direction+petCatalog.size())%petCatalog.size()];
    }
    Style style(const Settings& cfg)const{
        if(!active())return cfg.style();
        auto result=cfg.style(palette.colors);
        result.pet=petCatalog.resolve(model);
        result.mail=true;result.reduced=false;
        return result;
    }
};
} // namespace ink
