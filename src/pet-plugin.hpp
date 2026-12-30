#pragma once
#include "rig.hpp"

namespace ink {
// Native, in-process renderer for a trusted, locally compiled pet. This
// interface is tied to the host headers and WinLibs ABI. Change the revision
// for incompatible layout changes, including same-size field reordering.
constexpr uint32_t petApiVersion=0x01170002;
struct PetRenderer {
    uint32_t revision=petApiVersion;
    uint32_t bytes=sizeof(PetRenderer),canvasBytes=sizeof(Canvas),rigBytes=sizeof(Rig),poseBytes=sizeof(Pose);
    wchar_t name[9]{};
    bool wideFace=false;
    // Draw the pet into the prepared canvas and finish its opaque body. The
    // host owns the shadow, accessory, motion, input and hit targets.
    void (*draw)(Canvas&,const Rig&,Color eyes,bool outline)=nullptr;
    bool valid()const{
        if(revision!=petApiVersion||bytes!=sizeof(PetRenderer)||canvasBytes!=sizeof(Canvas)||
           rigBytes!=sizeof(Rig)||poseBytes!=sizeof(Pose)||!draw||!name[0]||name[8])return false;
        for(wchar_t c:name){
            if(!c)break;
            if(c<=32||c==L'&'||c==L'%'||c==127)return false;
        }
        return true;
    }
};
using QueryPet=const PetRenderer*(*)();
inline const PetRenderer* localRenderer=nullptr;
inline bool installRenderer(const PetRenderer* p){
    if(localRenderer||!p||!p->valid())return false;
    localRenderer=p;
    petNames[LocalPet]=p->name;
    petCatalog={true,p->wideFace};
    return true;
}
inline void clearRenderer(){
    petCatalog={};
    petNames[LocalPet]=L"";
    localRenderer=nullptr;
}
} // namespace ink
