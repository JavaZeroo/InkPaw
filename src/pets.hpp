#pragma once
#include <array>

namespace ink {
// IDs 0..7 are stable settings values. The next ID is session-only.
// A plain launch must never require a renderer from a previous session.
enum Pet : int {
    Ink=0,Tabby=1,Brown=2,Pug=3,Doxie=4,Golden=5,Hamster=6,Rabbit=7,
    PetCount,LocalPet=PetCount
};
constexpr Pet defaultPet=Ink;
#ifdef INKPAW_ORIGINAL
constexpr bool originalEdition=true;
#else
constexpr bool originalEdition=false;
#endif
constexpr bool hasPetSounds=!originalEdition;
constexpr Pet petOrder[]={Ink,Tabby,Brown,Pug,Doxie,Golden,Hamster,Rabbit};
inline const wchar_t* petNames[]={
    L"黑猫",L"橘猫",L"小棕狗",L"巴哥",L"腊肠犬",L"金毛",L"仓鼠",L"灰兔",L""
};
static_assert(std::size(petOrder)==PetCount && std::size(petNames)==PetCount+1);
constexpr Pet releasePet(int id){return id>=0&&id<PetCount?Pet(id):defaultPet;}
constexpr bool isCat(int pet){return pet==Ink||pet==Tabby||pet==LocalPet;}

struct PetCatalog {
    bool extended=false,wide=false;
    int size()const{return PetCount+int(extended);}
    Pet operator[](int index)const{
        if(index==PetCount&&extended)return LocalPet;
        return index>=0&&index<PetCount?petOrder[index]:defaultPet;
    }
    Pet resolve(int id)const{return extended&&id==LocalPet?LocalPet:releasePet(id);}
};
inline PetCatalog petCatalog;
inline bool wideFace(int id){return id==LocalPet&&petCatalog.wide;}
} // namespace ink
