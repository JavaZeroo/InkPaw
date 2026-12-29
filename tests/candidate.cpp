// Open the shipped PE as data and exercise only the in-process desktop model.
#include "../src/application.hpp"
using namespace ink;
#define CHECK(ok) do { if(!(ok)){std::fprintf(stderr,"%s:%d failed: %s\n",__FILE__,__LINE__,#ok);return 1;} } while(0)
#include "traction.hpp"
#include "desktop-trace.hpp"
#include "slow-pull.hpp"
#include "input115.hpp"
#include "support115.hpp"
#include "input116.hpp"
#include "reliable116.hpp"
#include "rules116.hpp"

static_assert(releasePet(-1)==Ink && releasePet(255)==Ink);
#ifdef INKPAW_ORIGINAL
static_assert(originalEdition && !hasPetSounds && PetCount==8 && catCount()==2);
static_assert(releasePet(8)==Ink && !isGuestCat(8) && !isCat(8));
#else
static_assert(!originalEdition && hasPetSounds && PetCount==9 && catCount()==3);
static_assert(releasePet(8)==XiaoHei && isGuestCat(8) && isCat(8));
#endif

template<typename T,size_t N>
static bool contains(const std::vector<unsigned char>& bytes,const T (&token)[N]){
    auto begin=reinterpret_cast<const unsigned char*>(token);
    return std::search(bytes.begin(),bytes.end(),begin,begin+sizeof(T)*(N-1))!=bytes.end();
}

static int verifyEdition(const wchar_t* path){
    HMODULE file=LoadLibraryExW(path,nullptr,LOAD_LIBRARY_AS_DATAFILE|LOAD_LIBRARY_AS_IMAGE_RESOURCE);
    CHECK(file);
    for(int id:{101,102,103,104,201,202}){
        HRSRC item=FindResourceW(file,MAKEINTRESOURCEW(id),RT_RCDATA);
        CHECK(bool(item)==(id>=201||hasPetSounds));
        if(item)CHECK(SizeofResource(file,item)>0);
    }
    FreeLibrary(file);
    FILE* input=_wfopen(path,L"rb");
    CHECK(input && !std::fseek(input,0,SEEK_END));
    long size=std::ftell(input);
    CHECK(size>0 && !std::fseek(input,0,SEEK_SET));
    std::vector<unsigned char> bytes(static_cast<size_t>(size));
    CHECK(std::fread(bytes.data(),1,bytes.size(),input)==bytes.size());
    std::fclose(input);
    CHECK(contains(bytes,L"黑猫") && contains(bytes,"MIT License"));
    CHECK(contains(bytes,L"罗小黑")==!originalEdition);
    CHECK(contains(bytes,u8"罗小黑")==!originalEdition);
    CHECK(contains(bytes,L"xiaohei")==!originalEdition);
    CHECK(contains(bytes,L"--xiaohei")==!originalEdition);
    if(originalEdition)CHECK(!contains(bytes,"xiaohei"));
    CHECK(contains(bytes,"PlaySoundW")==hasPetSounds);

    App app;app.isolated=true;app.config=Settings::firstUse();
    unsigned seen=0;
    for(Pet pet:petOrder){
        CHECK(releasePet(pet)==pet && pet>=Ink && pet<PetCount);
        app.doPanel(Panel::Pet1+pet);
        CHECK(app.config.pet==pet);
        seen|=1u<<pet;
    }
    CHECK(seen==(1u<<PetCount)-1);
    if(originalEdition){
        auto before=app.config.pet;
        app.doPanel(Panel::Pet1+8);
        CHECK(app.config.pet==before);
    }
    app.doPanel(Panel::Reset);
    CHECK(app.config.pet==Ink && app.config.mode==0);
    std::printf("PASS: actual PE notices, audio, command and %d pet selectors.\n",PetCount);
    return 0;
}

int wmain(int argc,wchar_t** argv){
    CHECK(argc==2 || (argc==3 && !std::wcscmp(argv[2],L"--full")));
    CHECK(verifyEdition(argv[1])==0);
    CHECK(testSupport115()==0);
    CHECK(testReliable116()==0);
    CHECK(testInput116()==0);
    CHECK(testRules116()==0);
    CHECK(testInput115()==0);
    if(argc==2)return testPullTransitions();
    CHECK(testSlowPull()==0);
    CHECK(testRasterTraction()==0);
    CHECK(testLandingAfterTap()==0);
    CHECK(testMixedTraction()==0);
    CHECK(testPlaygroundTraction()==0);
    return 0;
}
