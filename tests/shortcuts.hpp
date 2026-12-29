#pragma once

int testShortcuts(){
    int bindings=0,interruptions=0,poses=0;
    ShortcutKeys keys;
    int reads=0;
    auto event=[&](bool ctrl,int key=0,bool shift=false,bool blocked=false,int other=0){
        return keys.update(ctrl,shift,blocked,[&](int k){++reads;return k==key||k==other;});
    };
    REQUIRE(event(false,'C')==Shortcut::None&&reads==0);
    for(const auto& binding:shortcuts){
        int key=binding.key;
        REQUIRE(event(true,key)==binding.action);
        for(int repeat=0;repeat<60;++repeat)REQUIRE(event(true,key)==Shortcut::None);
        REQUIRE(event(true)==Shortcut::None);
        REQUIRE(event(true,key,false,true)==Shortcut::None);
        REQUIRE(event(true,key)==Shortcut::None);
        REQUIRE(event(false)==Shortcut::None);
        REQUIRE(event(true,key,true)==(key=='Z'?Shortcut::Redo:Shortcut::None));
        REQUIRE(event(true,key)==Shortcut::None);
        event(false);++bindings;
    }
    REQUIRE(event(true,'C',false,false,'V')==Shortcut::None);
    REQUIRE(event(true,'V')==Shortcut::None);
    event(false);
    REQUIRE(event(true,'C')==Shortcut::Copy);
    REQUIRE(event(true,'C',false,false,'V')==Shortcut::Paste);
    REQUIRE(event(true,'V')==Shortcut::None);
    REQUIRE(event(true,'P')==Shortcut::None);
    for(int hz:{30,60,90,120,144,165,240,360,540}){
        ShortcutPlayer playback;
        for(int i=0;i<8;++i){
            double t=.132*i;
            auto old=playback.frame(t);
            playback.play(shortcuts[i].action,t,-1.f);
            auto start=playback.frame(t);
            REQUIRE(start.current.action==shortcuts[i].action&&start.current.weight==0);
            REQUIRE(old.current.action==start.previous.action);
            REQUIRE(old.current.weight==start.previous.weight);
            for(int k=1;k<=hz/8;k++){
                auto f=playback.frame(t+k/double(hz));
                REQUIRE(f.current.weight+f.previous.weight<=1.0001f);
                REQUIRE(f.current.side==-1.f&&f.current.weight>0);
            }
            REQUIRE(playback.frame(t+.11).previous.weight==0);
            ++interruptions;
        }
        REQUIRE(!playback.active(1.8)&&playback.frame(1.8).current.weight==0);
    }

    // A reaction remains local to a pose. Neither a lateral click nor a
    // held grip may let go when an editing shortcut overlaps the gesture.
    for(int dir=-8;dir<=8;++dir)for(const auto& b:shortcuts){
        float yaw=dir*pi/8;
        for(auto clip:{Idle,Sit,Sleep,Walk,Left,Right,Both,Drag})for(float u:{.1f,.34f,.51f,.82f}){
            Pose p=sample(clip,lengths[clip]*.43f,yaw);
            Rig original(p,Ink);
            p.keys.current=ShortcutPlayer::sample(b.action,u*ShortcutPlayer::duration,std::sin(yaw)<0?-1.f:1.f);
            Rig r(p,Ink);
            REQUIRE(r.yaw==original.yaw&&r.face==original.face);
            REQUIRE((r.hip-original.hip).len()<.0001f&&(r.breast-original.breast).len()<.0001f);
            if(clip!=Idle&&clip!=Sit)for(int i=0;i<4;i++){
                REQUIRE((r.screen(r.feet[i].pad)-original.screen(original.feet[i].pad)).len()<.0001f);
            }
            ++poses;
        }
    }
    // Verify that the props are distinct and that each finishes cleanly.
    constexpr int dim=196;
    std::vector<Color> px(dim*dim);
    std::set<std::uint64_t> drawings;
    Artist artist;
    for(const auto& binding:shortcuts){
        std::uint64_t hash=0;
        for(float seconds:{.145f,.32f,.46f}){
            auto p=previewShortcut(binding.action,seconds);
            artist.paint(px.data(),dim,dim,90,{98,108},p);
            for(int i=0;i<dim*dim;++i){
                unsigned c=px[i],alpha=c>>24;
                REQUIRE((c&255)<=alpha&&((c>>8)&255)<=alpha&&((c>>16)&255)<=alpha);
                REQUIRE(!alpha||(i>=dim&&i<dim*(dim-1)&&i%dim&&i%dim!=dim-1));
                hash=hash*257+c;
            }
        }
        REQUIRE(drawings.insert(hash).second);
        auto p=previewShortcut(binding.action,.86f);
        REQUIRE(p.keys.current.weight==0);
        artist.paint(px.data(),dim,dim,90,{98,108},p);
        auto quiet=px;
        p.keys={};artist.paint(px.data(),dim,dim,90,{98,108},p);
        REQUIRE(quiet==px);
    }
    std::printf("PASS: %d shortcut reactions, repeat and modifier filtering, %d transitions, %d simultaneous poses, clean fade.\n",
                bindings,interruptions,poses);
    return 0;
}
