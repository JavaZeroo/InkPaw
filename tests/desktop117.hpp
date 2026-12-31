#pragma once
#include "../src/local-plugin.hpp"

// No real hotkeys or desktop input. In particular, a rejected replacement
// must not steal the one working way to pause the overlay.
static int testDesktop117(){
    PauseKey key;
    int active[3]{},blocked=1;
    auto acquire=[&](int slot,int combo){
        if(active[slot]||combo==blocked)return false;
        active[slot]=combo;
        return true;
    };
    auto release=[&](int slot){active[slot]=0;return true;};
    CHECK(!key.set(1,acquire,release)&&!key.key);
    CHECK(key.set(2,acquire,release)&&active[key.id]==2);
    int prior=key.id;
    CHECK(!key.set(1,acquire,release)&&key.id==prior&&active[prior]==2);
    blocked=0;
    CHECK(!key.set(1,acquire,[&](int slot){return slot!=prior&&release(slot);}));
    CHECK(active[prior]==2&&!active[3-prior]);
    CHECK(key.set(1,acquire,release)&&key.id!=prior&&active[key.id]==1&&!active[prior]);
    CHECK(key.set(0,acquire,release)&&!active[1]&&!active[2]);
    App a;a.test=true;a.config=Settings::firstUse();
    a.doPanel(Panel::Guide);a.panel.hotkeyFailed=true;
    a.doPanel(Panel::AlternateKey);
    CHECK(!a.panel.hotkeyFailed&&a.config.hotkey==2&&a.panel.focus==Panel::Continue);

    for(int hz:{30,60,120,144,240,540}){
        double next=0;
        for(int j=0;j<hz*4;++j){
            const double t=1.+double(j)/hz;
            FrameClock::advance(next,t,hz);
            CHECK(next>t&&std::abs(next-t-1./hz)<1.e-8);
        }
        FrameClock::advance(next,9,hz);
        CHECK(std::abs(next-9-1./hz)<1.e-8);
    }
    FrameClock clock;clock.include(false,0);clock.include(true,10.1);clock.include(true,10.5);
    CHECK(clock.wake==10.1);
    Playground game;game.reset(now());
    game.press({200,203},1);
    game.move({209,203});game.move({200,203});
    CHECK(game.engine.isDrag);
    game.release(1,{204,208});CHECK(!game.engine.buttons&&game.mouse.x==204&&game.mouse.y==208);
    Settings prefs;prefs.reduced=true;game.advance(now(),prefs);
    CHECK(!game.engine.allowShake&&!game.engine.allowRoll);

    // Incompatible or missing plugins leave the catalog and preferences
    // untouched. Test the optional slot without loading external code.
    CHECK(!LocalPlugin::localFile(L"relative.dll"));
    CHECK(!installRenderer(nullptr));
    PetRenderer fake;
    fake.name[0]=L'T';fake.draw=[](Canvas&,const Rig&,Color,bool){};
    ++fake.revision;CHECK(!installRenderer(&fake));--fake.revision;
    ++fake.rigBytes;CHECK(!installRenderer(&fake));--fake.rigBytes;
    CHECK(installRenderer(&fake)&&!installRenderer(&fake));
    CHECK(petCatalog.size()==9&&petCatalog[8]==LocalPet&&petNames[8][0]==L'T');
    a.doPanel(Panel::Tab1);
    for(int i=0;i<petCatalog.size();++i){
        a.doPanel(Panel::Pet1+petCatalog[i]);
        CHECK(a.config.pet==petCatalog[i]);
        a.doPanel(Panel::MailTry);CHECK(a.panel.outfit.active());
        a.doPanel(Panel::MailApply);CHECK(a.config.style().mail&&!a.panel.outfit.active());
        a.doPanel(Panel::Eyes1+3);CHECK(a.config.style().eyes==irises[3]);
    }
    CHECK(a.config.lastBuiltin==Rabbit);
    a.doPanel(Panel::MailTry);
    a.doPanel(Panel::MailNext);CHECK(a.panel.outfit.model==Ink&&a.config.pet==LocalPet);
    a.doPanel(Panel::MailPrev);CHECK(a.panel.outfit.model==LocalPet&&a.config.lastBuiltin==Rabbit);
    a.doPanel(Panel::MailSit);
    a.panel.outfit.palette.choose({true,0x156d89,0x78e0cc,0x36aac1});
    a.doPanel(Panel::Pet1+Golden);
    CHECK(a.panel.outfit.active()&&a.panel.clip==Sit&&a.panel.outfit.palette.pending);
    CHECK(a.panel.displayStyle(a.config).leather==0x156d89&&!a.config.theme.custom);
    a.doPanel(Panel::MailBack);
    CHECK(!a.panel.outfit.active()&&!a.config.theme.custom&&a.config.mail);
    // A plugin may produce valid geometry but forget to present a pose.
    fake.draw=[](Canvas& b,const Rig&,Color,bool){b.bead({},8);b.flush(0);};
    std::vector<Color> pixels(200*200);
    Artist artist;
    for(bool shadow:{true,false}){
        artist.paint(pixels.data(),200,200,84,{100,118},sample(Sit,0,0),{LocalPet,false,shadow});
        CHECK(artist.canvas.bodyDrawn);
        CHECK(std::count_if(pixels.begin(),pixels.end(),[](Color c){return (c>>24)>128;})>64);
    }
    clearRenderer();
    CHECK(!localRenderer&&petCatalog.size()==PetCount&&petCatalog.resolve(8)==Ink);
    std::puts("PASS: pause key conflict and rollback, frame deadlines, between-frame drag, unified catalog and plugin fallback.");
    return 0;
}
