#pragma once
// Model-space checks against the supplied front, profile and rear poses.
// These deliberately exclude the optional sticker border and desktop shadow.
static int testXiaoHei(){
    static_assert(Rabbit==7&&XiaoHei==8,"Do not reorder saved pet numbers");
    bool seen[PetCount]{};
    for(Pet pet:petOrder){
        CHECK(pet>=0&&pet<PetCount&&!seen[pet]);
        seen[pet]=true;
    }
    CHECK(isCat(XiaoHei)&&AudioCue::cue(XiaoHei,Call)==0&&AudioCue::cue(XiaoHei,Purr)==1);
    Artist artist;
    constexpr int w=740,h=540;
    std::vector<Color> pixels(w*h);
    int rotations=0;
    for(int angle=0;angle<360;angle+=3){
        Pose p=sample(Sit,0,-angle*pi/180);
        Rig rig(p,XiaoHei);
        V pivot{370,192};
        artist.paint(pixels.data(),w,h,56/.13f,pivot-rig.head/.13f,p,{XiaoHei,false,false});
        int white[2]{},green=0;
        int left=w,right=0,top=h,bottom=0;
        for(int y=0;y<h;++y)for(int x=0;x<w;++x){
            Color c=pixels[y*w+x];
            if((c>>24)<128)continue;
            left=std::min(left,x);right=std::max(right,x);
            top=std::min(top,y);bottom=std::max(bottom,y);
            if((c&0xff)!=0&&((c>>8)&255)>((c>>16)&255)+20)green++;
            if((c&0xffffff)>0xf6f6f6)white[x>=pivot.x]++;
        }
        CHECK(top>0&&bottom<h-1&&left>0&&right<w-1);
        if(angle==0||angle==90||angle==180||angle==270){
            CHECK(bottom-top>=462&&bottom-top<=485);
            CHECK(rig.tail.back().y>20&&rig.tail.back().y<26);
            auto pupil=[&](int offset){return (pixels[201*w+370+offset]&0xffffff)<0x080808;};
            if(angle==0){
                CHECK(white[0]>11900&&white[0]<13500&&white[1]>11900&&white[1]<13500);
                CHECK(pupil(-56)&&pupil(56)&&green>10400&&green<12300);
            }
            if(angle==90||angle==270){
                int n=angle==90?0:1;
                CHECK(white[n]>9250&&white[n]<10800&&!white[1-n]);
                CHECK(pupil(n?102:-102)&&green>5700&&green<7100);
            }
        }
        if(angle>=126&&angle<=234)CHECK(!white[0]&&!white[1]&&!green);
        ++rotations;
    }
    std::printf("PASS: XiaoHei %d headings, eyes and pupils, ear visibility, sitting proportions, tail and sound.\n",rotations);
    return 0;
}
