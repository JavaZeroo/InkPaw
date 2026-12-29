#include "render.hpp"
#include <cstdio>
#include <cstdlib>
using namespace ink;
int main(int argc,char** argv){
    if(argc<2)return 1;
    FILE* out=std::fopen(argv[1],"wb");
    if(!out)return 2;
    int pet=argc>2?std::atoi(argv[2]):0;
    float angle=argc>3?float(std::atof(argv[3])):-1.06f;
    Artist artist;
    constexpr int dim=280;
    std::vector<Color> image(dim*dim);
    for(auto shortcut:shortcuts)for(int i=0;i<60;i++){
        auto p=previewShortcut(shortcut.action,i/60.f,angle);
        artist.paint(image.data(),dim,dim,144,{140,164},p,Style{Pet(pet)});
        if(std::fwrite(image.data(),4,image.size(),out)!=image.size())return 4;
    }
    return std::fclose(out)!=0;
}
