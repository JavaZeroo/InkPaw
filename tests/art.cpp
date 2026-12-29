#include "../src/render.hpp"
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <chrono>
#include <vector>
using namespace ink;
int main(int argc,char** argv){
    if(argc<2)return 1;
    Artist art;
    if(!std::strcmp(argv[1],"bench")){
        for(int size:{40,68,96,144,208,280,432}){
            int side=size*2,count=std::max(48,12000000/(size*size));
            std::vector<Color> rgba(side*side);
            double sum=0,worst=0;std::vector<double> times;
            for(int i=0;i<count;++i){
                auto pose=sample(Clip(i%ClipCount),i*.033f,i*1.23f);
                auto t=std::chrono::steady_clock::now();
                art.paint(rgba.data(),side,side,float(size),{side*.5f,side*.5f},pose,Style{Pet(i%PetCount)});
                double ms=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-t).count();
                times.push_back(ms);
                sum+=ms;worst=std::max(worst,ms);
            }
            std::sort(times.begin(),times.end());
            std::printf("%3dpx  n=%d  avg %.4f ms  p95 %.4f ms  max %.3f ms\n",size,count,sum/count,times[int(.95*count)],worst);
        }
        return 0;
    }
    if(argc<4)return 1;
    int dim=std::atoi(argv[2]);float size=float(std::atof(argv[3]));
    FILE* fp=std::fopen(argv[1],"wb");if(!fp)return 2;
    std::vector<Color> rgba(dim*dim);
    int pet,clip;float u,yaw;
    while(std::scanf("%d %d %f %f",&pet,&clip,&u,&yaw)==4){
        Pose pose=sample(Clip(clip),u*lengths[clip],yaw);
        art.paint(rgba.data(),dim,dim,size,{dim*.5f,dim*.5f},pose,Style{Pet(pet)});
        if(std::fwrite(rgba.data(),sizeof(Color),rgba.size(),fp)!=rgba.size())return 3;
    }
    std::fclose(fp);
    return 0;
}
