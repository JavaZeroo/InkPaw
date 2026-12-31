#pragma once
#include "daily-ids.h"
#include <commdlg.h>
namespace ink {
// An opt-in, per-user Windows Startup shortcut. Never touch another
// application's shortcut or change login behavior merely by opening the UI.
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
    enum State{Missing,Enabled,Conflict};
    State read()const{
        if(link.empty())return Conflict;
        if(GetFileAttributesW(link.c_str())==INVALID_FILE_ATTRIBUTES)
            return GetLastError()==ERROR_FILE_NOT_FOUND?Missing:Conflict;
        IShellLinkW* s=nullptr;IPersistFile* f=nullptr;
        if(FAILED(CoCreateInstance(CLSID_ShellLink,nullptr,CLSCTX_INPROC_SERVER,IID_PPV_ARGS(&s))))return Conflict;
        wchar_t file[32768]{},args[1024]{},description[512]{};
        bool ok=SUCCEEDED(s->QueryInterface(IID_PPV_ARGS(&f)))&&SUCCEEDED(f->Load(link.c_str(),STGM_READ))&&
                s->GetPath(file,int(std::size(file)),nullptr,SLGP_RAWPATH)==S_OK&&RuleBook::same(file,exe)&&
                SUCCEEDED(s->GetArguments(args,int(std::size(args))))&&!wcscmp(args,L"--quiet")&&
                SUCCEEDED(s->GetDescription(description,int(std::size(description))))&&!wcscmp(description,L"墨爪 InkPaw");
        if(f)f->Release();
        s->Release();return ok?Enabled:Conflict;
    }
    bool change(bool on)const{
        State state=read();
        if(state==Conflict)return false;
        if(on==(state==Enabled))return true;
        if(!on)return DeleteFileW(link.c_str())!=FALSE;
        IShellLinkW* s=nullptr;IPersistFile* f=nullptr;
        if(FAILED(CoCreateInstance(CLSID_ShellLink,nullptr,CLSCTX_INPROC_SERVER,IID_PPV_ARGS(&s))))return false;
        bool ok=SUCCEEDED(s->SetPath(exe.c_str()))&&SUCCEEDED(s->SetArguments(L"--quiet"))&&
                SUCCEEDED(s->SetDescription(L"墨爪 InkPaw"))&&SUCCEEDED(s->QueryInterface(IID_PPV_ARGS(&f)))&&
                SUCCEEDED(f->Save(link.c_str(),TRUE));
        if(f)f->Release();
        s->Release();return ok;
    }
};
struct Daily {
    HWND window=nullptr;
    void pointerNotice(const PointerFeedback& result){
        if(!window)return;
        auto label=std::wstring(result.action())+L"(&W)";
        SetDlgItemTextW(window,IDC_RESTORE,label.c_str());
        SetDlgItemTextW(window,IDC_POINTER_NOTE,result.text());
        if(result.state!=PointerFeedback::None)
            NotifyWinEvent(EVENT_OBJECT_NAMECHANGE,GetDlgItem(window,IDC_POINTER_NOTE),OBJID_CLIENT,CHILDID_SELF);
    }
    void message(const wchar_t* text){SetDlgItemTextW(window,IDC_STATUS,text);}
    LRESULT item(int id,UINT what,WPARAM a=0,LPARAM b=0)const{return SendDlgItemMessageW(window,id,what,a,b);}
    bool checked(int id)const{return IsDlgButtonChecked(window,id)==BST_CHECKED;}
    void check(int id,bool on){CheckDlgButton(window,id,on?BST_CHECKED:BST_UNCHECKED);}
    void enable(int id,bool on){EnableWindow(GetDlgItem(window,id),on);}
    int choice(int id)const{return int(item(id,CB_GETCURSEL));}
    void select(int id,int n){item(id,CB_SETCURSEL,n);}
    int add(const std::wstring& name){
        if(!RuleBook::valid(name))return -1;
        int i=int(item(IDC_APPLICATION,CB_FINDSTRINGEXACT,-1,LPARAM(name.c_str())));
        if(i<0)i=int(item(IDC_APPLICATION,CB_ADDSTRING,0,LPARAM(name.c_str())));
        return i;
    }
    void selectApp(const std::wstring& name){select(IDC_APPLICATION,add(name));}
    std::wstring selected()const{
        wchar_t name[256]{};int i=choice(IDC_APPLICATION);
        if(i>=0&&item(IDC_APPLICATION,CB_GETLBTEXTLEN,i)<256)item(IDC_APPLICATION,CB_GETLBTEXT,i,LPARAM(name));
        return name;
    }
    void match(const RuleBook& rules){
        int i=rules.find(selected());
        item(IDC_RULES,LB_SETCURSEL,i);enable(IDC_DELETE_RULE,i>=0);
        if(i>=0)select(IDC_BEHAVIOR,int(rules.items[i].mode));
        enable(IDC_SAVE_RULE,choice(IDC_APPLICATION)>=0);
    }
    void list(const RuleBook& rules){
        item(IDC_RULES,LB_RESETCONTENT);
        for(auto& rule:rules.items){
            std::wstring row=rule.name+L"   ·   "+(rule.mode==WorkMode::Present?L"收起宠物":workNames[int(rule.mode)]);
            item(IDC_RULES,LB_ADDSTRING,0,LPARAM(row.c_str()));
        }
        match(rules);
    }
    void populate(bool live,const Settings& config){
        // Enumerate visible apps only when the user explicitly opens this page.
        if(live)EnumWindows([](HWND w,LPARAM ptr)->BOOL{
            if(IsWindowVisible(w)&&!GetWindow(w,GW_OWNER)&&!(GetWindowLongPtrW(w,GWL_EXSTYLE)&WS_EX_TOOLWINDOW)&&w!=GetShellWindow()){
                DWORD id=0;GetWindowThreadProcessId(w,&id);
                reinterpret_cast<Daily*>(ptr)->add(processName(id));
            }
            return TRUE;
        },LPARAM(this));
        for(auto& rule:config.rules.items)add(rule.name);
        select(IDC_APPLICATION,0);
        for(auto label:{L"日常",L"精细操作",L"收起宠物"})item(IDC_BEHAVIOR,CB_ADDSTRING,0,LPARAM(label));
        select(IDC_BEHAVIOR,1);
        for(int i=0;i<petCatalog.size();++i)item(IDC_PET_PICK,CB_ADDSTRING,0,LPARAM(petNames[petCatalog[i]]));
        list(config.rules);
        auto state=live?LoginShortcut{}.read():LoginShortcut::Conflict;
        check(IDC_AUTOSTART,state==LoginShortcut::Enabled);enable(IDC_AUTOSTART,state!=LoginShortcut::Conflict);
        if(live&&state==LoginShortcut::Conflict)message(L"启动快捷方式不可用或指向其他文件。请先在 Windows 启动文件夹检查。");
    }
    void sync(const Settings& config,const wchar_t* pause){
        if(!window)return;
        check(IDC_FULLSCREEN,config.rules.fullScreen);check(IDC_REDUCED,config.reduced);
        check(IDC_CONTRAST,config.contrast);
        for(int i=0;i<petCatalog.size();++i)if(petCatalog[i]==config.pet)select(IDC_PET_PICK,i);
        SetDlgItemTextW(window,IDC_TOGGLE_PAUSE,pause);
    }
    template<typename AppType>
    static INT_PTR CALLBACK dialog(HWND w,UINT msg,WPARAM wp,LPARAM lp){
        auto* target=reinterpret_cast<AppType*>(GetWindowLongPtrW(w,DWLP_USER));
        if(msg==WM_INITDIALOG){
            target=reinterpret_cast<AppType*>(lp);
            SetWindowLongPtrW(w,DWLP_USER,lp);
            auto& d=target->daily;d.window=w;
            d.populate(!target->isolated&&!target->test,target->config);
            d.sync(target->config,target->pauseLabel());
            d.pointerNotice(target->panel.restore);
            if(target->panel.saveReadOnly)d.message(L"配置只读，偏好更改仅在本次运行有效。");
            return TRUE;
        }
        if(!target)return FALSE;
        auto& app=*target;auto& d=app.daily;auto& cfg=app.config;
        if(msg==WM_NCDESTROY){d.window=nullptr;return FALSE;}
        if(msg==WM_CLOSE){DestroyWindow(w);return TRUE;}
        if(msg!=WM_COMMAND)return FALSE;
        switch(LOWORD(wp)){
        case IDOK:case IDCANCEL:DestroyWindow(w);break;
        case IDC_APPLICATION:if(HIWORD(wp)==CBN_SELCHANGE)d.match(cfg.rules);break;
        case IDC_BROWSE_APP:
            app.hideLayers();app.editing=true;d.browse(cfg.rules);app.editing=false;
            app.motion.resume(now(),vec(mousePoint()));app.nextFrame=0;break;
        case IDC_RULES:
            if(HIWORD(wp)==LBN_SELCHANGE){
                size_t i=size_t(d.item(IDC_RULES,LB_GETCURSEL));
                if(i<cfg.rules.items.size()){d.selectApp(cfg.rules.items[i].name);d.match(cfg.rules);}
            }
            break;
        case IDC_SAVE_RULE:
            if(!cfg.rules.set(d.selected(),d.choice(IDC_BEHAVIOR))){
                d.message(L"请先选择程序。最多可保存 32 条规则。");break;
            }
            d.list(cfg.rules);app.ruleChange();
            d.message(L"规则已应用。只保存文件名，同名应用共用规则。");break;
        case IDC_DELETE_RULE:{
            size_t i=size_t(d.item(IDC_RULES,LB_GETCURSEL));
            if(i>=cfg.rules.items.size())break;
            cfg.rules.items.erase(cfg.rules.items.begin()+i);
            d.list(cfg.rules);app.ruleChange();d.message(L"已移除规则。");break;
        }
        case IDC_FULLSCREEN:cfg.rules.fullScreen=d.checked(IDC_FULLSCREEN);app.ruleChange();break;
        case IDC_REDUCED:
            cfg.reduced=d.checked(IDC_REDUCED);app.checkAudio=0;
            if(cfg.reduced)app.panel.playing=false;
            app.changed();break;
        case IDC_CONTRAST:cfg.contrast=d.checked(IDC_CONTRAST);app.changed();break;
        case IDC_AUTOSTART:{
            if(app.test||app.isolated)break;
            LoginShortcut shortcut;
            if(!shortcut.change(d.checked(IDC_AUTOSTART)))d.message(L"未能更改登录启动，请检查启动文件夹的权限。");
            else d.message(L"移动或删除本程序前，请先关闭登录时启动。");
            d.check(IDC_AUTOSTART,shortcut.read()==LoginShortcut::Enabled);return TRUE;
        }
        case IDC_PET_PICK:{
            int index=d.choice(IDC_PET_PICK);
            if(HIWORD(wp)==CBN_SELCHANGE&&index>=0&&index<petCatalog.size())app.doPanel(Panel::Pet1+petCatalog[index]);
            break;
        }
        case IDC_TOGGLE_PAUSE:app.togglePause();break;
        case IDC_RESTORE:app.doPanel(Panel::RestoreArrow);break;
        case IDC_LEAVE:app.running=false;break;
        default:return FALSE;
        }
        if(app.panel.saveReadOnly)d.message(L"当前配置只读，偏好更改仅在本次运行有效。");
        return TRUE;
    }
    void browse(const RuleBook& rules){
        wchar_t file[4096]{};
        OPENFILENAMEW ofn{sizeof(ofn)};
        ofn.hwndOwner=window;ofn.lpstrFile=file;ofn.nMaxFile=DWORD(std::size(file));
        ofn.lpstrFilter=L"Windows 程序 (*.exe)\0*.exe\0\0";ofn.lpstrTitle=L"选择程序 · 仅记住文件名";
        ofn.Flags=OFN_FILEMUSTEXIST|OFN_NOCHANGEDIR|OFN_DONTADDTORECENT|OFN_EXPLORER;
        if(!GetOpenFileNameW(&ofn))return;
        std::wstring name=file+ofn.nFileOffset;
        if(!RuleBook::valid(name)){message(L"请选择有效的 EXE 文件。");return;}
        selectApp(name);match(rules);message(L"选择行为，然后按「添加或更新」保存规则。");
    }
};
} // namespace ink
