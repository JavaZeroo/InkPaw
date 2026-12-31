#include "../src/application.hpp"
#include "../src/local-plugin.hpp"
using namespace ink;
#define CHECK(ok) do{if(!(ok)){std::fprintf(stderr,"%s:%d failed: %s\n",__FILE__,__LINE__,#ok);return 1;}}while(false)
#include "traction.hpp"
#include "desktop-trace.hpp"

static int layout(int& views,int& hits){
    Settings cfg=Settings::firstUse();cfg.mail=true;cfg.iris=2;
    for(float dpi:{1.f,1.25f,1.5f,2.f,3.f})for(bool high:{true,false}){
        Panel p;
        p.dpi=dpi;cfg.contrast=high;
        CHECK(p.base.resize(rnd(Panel::W*dpi),rnd(Panel::H*dpi)));
        std::vector<Panel::Hit> expected;
        for(int i=0;i<petCatalog.size();++i){
            cfg.pet=petCatalog[i];p.background(cfg,false);
            if(!i)expected=p.hits;
            CHECK(p.hits.size()==expected.size());
            for(size_t j=0;j<p.hits.size();++j){
                const auto& hit=p.hits[j];const auto& ref=expected[j];
                CHECK(hit.id==ref.id&&hit.name==ref.name&&hit.role==ref.role);
                CHECK(hit.box.x==ref.box.x&&hit.box.y==ref.box.y&&hit.box.w==ref.box.w&&hit.box.h==ref.box.h);
                CHECK(p.at({hit.box.cx(),hit.box.cy()})==hit.id);
                ++hits;
            }
            auto card=p.findHit(Panel::Pet1+cfg.pet);
            CHECK(card&&card->name==petNames[cfg.pet]&&card->state==STATE_SYSTEM_CHECKED);
            CHECK(p.findHit(Panel::MailTry)&&p.findHit(Panel::Outline)&&p.findHit(Panel::Shadow));
            for(int c=0;c<int(std::size(irises));++c)CHECK(p.findHit(Panel::Eyes1+c));
            ++views;
        }
        p.outfit.start(cfg);
        p.rule={L"规则 · Paint",L"自动 · Paint.exe · 默认日常",L"临时用日常"};
        for(int i=0;i<petCatalog.size();++i){
            p.outfit.model=petCatalog[i];
            p.outfit.reaction=i%2;
            p.background(cfg,false);
            for(int id:{Panel::MailPrev,Panel::MailNext,Panel::MailWalk,Panel::MailSit,
                        Panel::MailCopy,Panel::MailPaste,Panel::ToggleRule,Panel::MailApply,Panel::MailBack}){
                auto h=p.findHit(id);CHECK(h&&h->role==ROLE_SYSTEM_PUSHBUTTON);
                CHECK(p.at({h->box.cx(),h->box.cy()})==id);
                if(id==Panel::MailPrev||id==Panel::MailNext)
                    CHECK(h->name.find(petNames[p.outfit.model])!=std::wstring::npos);
                if(id==Panel::ToggleRule)CHECK(h->name.find(L"Paint.exe")!=std::wstring::npos);
                ++hits;
            }
            CHECK(p.findHit(p.outfit.reaction?Panel::MailPaste:Panel::MailCopy)->state&STATE_SYSTEM_PRESSED);
            ++views;
        }
        p.outfit.cancel();
        p.tab=5;p.hotkeyFailed=true;p.background(cfg,false);
        CHECK(!p.findHit(Panel::ToggleRule));
        CHECK(p.findHit(Panel::AlternateKey)&&p.findHit(Panel::Pause));
    }
    return 0;
}
// Match appearance against actual output, not just the saved selection.
// A color swap must never change the silhouette or the hotspot.
static int outfits(){
    TractionMeter contact;
    int checks=0;
    for(int i=0;i<petCatalog.size();++i){
        Pet id=petCatalog[i];
        Settings cfg=Settings::firstUse();cfg.pet=id;cfg.mail=true;
        Artist art;
        auto image=[&](float yaw){
            std::vector<Color> out(280*288);
            art.paint(out.data(),280,288,128,{140,164},sample(Sit,.13f,yaw),cfg.style());
            return out;
        };
        std::vector<std::vector<Color>> eyes;
        for(int e=0;e<int(std::size(irises));++e){
            cfg.iris=e;
            auto picture=image(0);
            CHECK(std::find(eyes.begin(),eyes.end(),picture)==eyes.end());
            eyes.push_back(std::move(picture));
        }
        for(float yaw:{-.97f,.97f,0.f}){
            cfg.theme={};auto base=image(yaw);
            cfg.theme={true,0x156d89,0x78e0cc,0x36aac1};
            auto custom=image(yaw);
            CHECK(custom!=base);
            for(size_t px=0;px<base.size();++px)CHECK((base[px]>>24)==(custom[px]>>24));
            ++checks;
        }
        for(int hz:{30,120,240})for(float dpi:{1.f,1.5f,2.f}){
            DesktopTrace plain({280,300},pi/2,84,dpi,id),colored({280,300},pi/2,84,dpi,id);
            plain.app.config.mail=colored.app.config.mail=true;
            colored.app.config.theme=cfg.theme;
            contact.start();
            for(int frame=0;frame<3*hz;++frame){
                double t=double(frame)/hz;
                plain.at=colored.at=vec(point({280+dpi*(175*sm(.25f,1.3f,t)-170*sm(1.4f,2.5f,t)),300}));
                if(frame==hz/4||frame==hz*2){
                    bool down=frame==hz/4;
                    plain.press(t,down);colored.press(t,down);
                }
                plain.frame(t);colored.frame(t,{},false,&contact);
                CHECK(plain.center.x==colored.center.x&&plain.center.y==colored.center.y&&plain.px==colored.px);
            }
        }
    }
    std::printf("PASS: %d pets, 5 distinct eye colors each, %d palette silhouette checks.\n",petCatalog.size(),checks);
    return contact.report("Outfit replay");
}
static int exercise(const wchar_t* file){
    int views=0,hits=0;
    CHECK(layout(views,hits)==0);
    {
        LocalPlugin plugin;
        CHECK(!plugin.openTrusted(L"missing.dll")&&petCatalog.size()==PetCount);
        CHECK(plugin.openTrusted(file)&&!plugin.openTrusted(file));
        CHECK(petCatalog.extended&&petCatalog.size()==PetCount+1);
        CHECK(layout(views,hits)==0);
        CHECK(outfits()==0);
        Settings cfg=Settings::firstUse();
        cfg.pet=LocalPet;
        auto picture=[&]{
            Artist art;
            std::vector<Color> pix(304*320);
            art.paint(pix.data(),304,320,152,{152,188},sample(Sit,.13f,0),cfg.style());
            return pix;
        };
        auto original=picture();
        for(int i=1;i<int(std::size(irises));++i){cfg.iris=i;CHECK(picture()!=original);}
        cfg.iris=0;cfg.mail=true;CHECK(picture()!=original);
        auto amber=picture();cfg.theme={true,0x156d89,0x78e0cc,0x36aac1};
        CHECK(picture()!=amber);cfg.theme={};
        Artist reused;
        std::vector<Color> buffer(304*320);
        for(Pet id:{LocalPet,Ink,LocalPet,Golden}){
            cfg.pet=id;
            reused.paint(buffer.data(),304,320,152,{152,188},sample(Sit,.13f,0),cfg.style(),true,true);
            CHECK(buffer==picture());
        }
        cfg.pet=LocalPet;
        cfg.mail=false;cfg.shadow=false;CHECK(picture()!=original);
        cfg.shadow=true;cfg.outline=false;CHECK(picture()!=original);
        wchar_t path[MAX_PATH]{},full[MAX_PATH]{};
        CHECK(GetTempFileNameW(L"build",L"ink",0,path));
        DWORD n=GetFullPathNameW(path,MAX_PATH,full,nullptr);CHECK(n&&n<MAX_PATH);
        cfg.lastBuiltin=Golden;cfg.mail=true;CHECK(cfg.save(full));
        Settings saved;saved.load(full);DeleteFileW(full);
        CHECK(saved.pet==Golden&&saved.mail);
        // Migrate a previous profile even when a plugin occupies the same
        // number this session. The exact earlier profile remains recoverable.
        CHECK(WritePrivateProfileStringW(L"InkPaw",L"SchemaVersion",L"2",full));
        CHECK(WritePrivateProfileStringW(L"InkPaw",L"Pet",L"8",full));
        CHECK(WritePrivateProfileStringW(L"InkPaw",L"Eyes",L"3",full));
        Settings migrated;
        CHECK(migrated.startup(full)==Settings::Load::Migrate&&migrated.pet==Ink&&migrated.iris==3);
        CHECK(migrated.save(full)&&Settings::version(full)==Settings::schema);
        auto backup=Settings::snapshot(full);
        CHECK(Settings::version(backup)==2&&GetPrivateProfileIntW(L"InkPaw",L"Pet",0,backup.c_str())==8);
        CHECK(DeleteFileW(backup.c_str())&&DeleteFileW(full));
        TractionMeter meter;
        for(int hz:{30,60,120,240,540})for(float dpi:{1.f,1.5f,2.f}){
            DesktopTrace d({200,200},pi/2,84,dpi,LocalPet);
            d.app.config.mail=true;meter.start();
            for(int frame=-hz/2;frame<hz*4;++frame){
                double t=.5+double(frame)/hz;
                d.at=vec(point({200+dpi*(175*sm(.5f,1.94f,t)-145*sm(2,3.5f,t)),200}));
                if(frame==0||frame==hz*3)d.press(t,true);
                if(frame==hz*2+hz/2||frame==hz*3+hz/10)d.press(t,false);
                d.frame(t,{},false,&meter);
            }
        }
        CHECK(meter.report("Local renderer")==0);
    }
    CHECK(!localRenderer&&petCatalog.size()==PetCount&&petCatalog.resolve(LocalPet)==Ink);
    std::printf("PASS: %d layouts, %d hit targets, appearance, motion and fallback.\n",views,hits);
    return 0;
}
int wmain(int argc,wchar_t** argv){
    if(argc!=2)return 2;
    ULONG_PTR token=0;gd::GdiplusStartupInput init;
    if(gd::GdiplusStartup(&token,&init,nullptr)!=gd::Ok)return 3;
    int result=exercise(argv[1]);
    gd::GdiplusShutdown(token);
    return result;
}
