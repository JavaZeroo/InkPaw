#pragma once

static int testPaperHandoff(){
    Artist artist;
    constexpr int w=256;
    std::vector<Color> before(w*w),after(w*w);
    int count=0;
    for(float side:{-1.f,1.f})for(Pet kind:petOrder)
    for(int outfit=0;outfit<=int(kind==Ink||kind==Tabby);++outfit)
    for(double t:{.033,.16,.27,.31,.37,.52,.71,.92,1.91,2.64,2.75}){
        Style style{kind};style.mail=outfit!=0;
        ShortcutPlayer player;
        player.play(Shortcut::Copy,0,side);
        Pose pose;pose.yaw=-.63f*side;
        pose.keys=player.frame(t);
        auto from=pose.keys.current;
        REQUIRE(from.action==Shortcut::Copy&&from.paper.opacity>0);
        REQUIRE(player.animating(t)==(t<.72||t>2.56));
        artist.paint(before.data(),w,w,120,{128,132},pose,style);
        player.play(Shortcut::Paste,t,-side);
        pose.keys=player.frame(t);
        auto to=pose.keys.current;
        REQUIRE(to.paper.origin==from.u&&to.paper.opacity==from.paper.opacity);
        REQUIRE(to.side==side&&!to.quick&&pose.keys.previous.paper.opacity==0);
        artist.paint(after.data(),w,w,120,{128,132},pose,style);
        REQUIRE(before==after); // no jump or duplicate paper even for a mid-lift paste
        for(int i=1;i<90;++i){
            auto f=player.frame(t+i/120.);
            REQUIRE(f.current.paper.opacity+f.previous.paper.opacity<=1.00001f);
        }
        REQUIRE(!player.frame(t+.73).visible());
        player.play(Shortcut::Paste,t+.29,-side);
        auto next=player.frame(t+.30);
        REQUIRE(next.current.quick&&next.current.side==side&&next.current.paper.origin<0);
        REQUIRE(!player.active(t+.75)&&!player.frame(t+.75).visible());
        ++count;
    }
    for(bool interrupt:{false,true}){
        ShortcutPlayer player;
        player.play(Shortcut::Copy,0,-1);
        REQUIRE(!player.active(2.81)&&!player.frame(2.81).visible());
        if(interrupt)player.play(Shortcut::Find,.22,-1);
        double at=interrupt?.42:3.2;
        player.play(Shortcut::Paste,at,1);
        REQUIRE(player.handoff.origin<0&&!player.quick&&player.side==1);
    }
    std::printf("PASS: %d pixel-identical paper handoffs, repeat, expiry and interruption.\n",count);
    return 0;
}
int testShortcuts(){
    REQUIRE(!testPaperHandoff());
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
