// Compare final premultiplied pixels, including reused transparent borders.
// Only this standalone verifier can force the generic implementation.
#define INKPAW_COMPARE_CANVAS
#include "../src/render.hpp"
#include <chrono>
#include <cstdio>
#include <cstring>
using namespace ink;

int main(){
    using Clock=std::chrono::steady_clock;
    const bool wide=Canvas::supportsWide();
    Artist baseline,dispatched;
    int checked=0;
    for(int px:{84,168,416}){
        int half=int(std::ceil(px*57.f/56))+5,up=int(std::ceil(px*70.f/56))+4;
        int w=half*2,h=up+int(std::ceil(px*58.f/56))+34;
        std::vector<Color> a(w*h),b(w*h);
        int samples=0;
        double elapsed[2]{};
        for(int view=0;view<8;++view)for(int pet=0;pet<PetCount;++pet)
        for(int clip=0;clip<ClipCount+int(shortcuts.size());++clip){
            int seed=checked*31+pet*13+view;
            float phase=(seed%103+.5f)/103.f;
            float yaw=pi*(view-4)/4+.08f*std::sin(float(seed));
            Pose pose=clip<ClipCount?sample(Clip(clip),phase*lengths[clip],yaw):
                previewShortcut(shortcuts[clip-ClipCount].action,phase*.63f,yaw);
            Style style;style.pet=Pet(pet);style.outline=view&1;style.shadow=view&2;
            style.mail=view&4;style.eyes=irises[seed%std::size(irises)];
            V origin{half+.48f*std::sin(1.3f*seed),up+.48f*std::cos(.9f*seed)};
            float size=px*(1.f-.067f*(seed%4));
            for(int j=0;j<2;++j){
                const int path=j^(checked&1);
                Canvas::forceBaseline=path==0;
                auto start=Clock::now();
                (path?dispatched:baseline).paint(path?b.data():a.data(),w,h,size,origin,pose,style,true,true);
                elapsed[path]+=std::chrono::duration<double,std::milli>(Clock::now()-start).count();
            }
            if(std::memcmp(a.data(),b.data(),a.size()*sizeof(Color))){
                auto p=std::mismatch(a.begin(),a.end(),b.begin());
                std::fprintf(stderr,"Pixel mismatch: %d px pet %d view %d clip %d at %zu, %08x / %08x\n",
                    px,pet,view,clip,size_t(p.first-a.begin()),unsigned(*p.first),unsigned(*p.second));
                return 1;
            }
            ++checked;++samples;
        }
        std::printf("Canvas %d px: %d frame pairs, mean generic %.4f / selected %.4f ms, 0 changed pixels.\n",
                    px,samples,elapsed[0]/samples,elapsed[1]/samples);
        std::fflush(stdout);
    }
    std::printf("PASS: %d pixel-identical pairs, CPU path %s, all pets, poses and shortcut props.\n",
                checked,wide?"AVX2":"generic (AVX2 unavailable)");
    return 0;
}
