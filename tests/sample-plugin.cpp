// Test fixture only. Exercise the native renderer boundary without
// distributing artwork or depending on the user's optional plugins.
#include "../src/animal.hpp"
using namespace ink;

static void paint(Canvas& canvas,const Rig& rig,Color eyes,bool outline){
    Animal(canvas,rig,Style{Ink,outline,false,eyes}).paint();
}
extern "C" __declspec(dllexport) const PetRenderer* InkPawPetV1(){
    static const PetRenderer pet=[]{
        PetRenderer p;
        std::copy_n(L"测试伙伴",5,p.name);
        p.draw=paint;
        return p;
    }();
    return &pet;
}
