#include "../src/canvas.hpp"
#include <cstdio>
using namespace ink;
// Build an uncompressed multiresolution Windows icon. Each level uses vector geometry.
int main(){
    int dims[]={16,20,24,32,40,48,64,128,256};
    FILE* fp=std::fopen("assets/inkpaw.ico","wb");if(!fp)return 1;
    auto u16=[&](uint16_t x){std::fwrite(&x,2,1,fp);};
    auto u32=[&](uint32_t x){std::fwrite(&x,4,1,fp);};
    u16(0);u16(1);u16(std::size(dims));
    int offset=6+16*std::size(dims);
    for(int n:dims){
        std::fputc(n%256,fp);std::fputc(n%256,fp);u16(0);u16(1);u16(32);
        int span=40+4*n*n+((n+31)/32)*4*n;u32(span);u32(offset);offset+=span;
    }
    Canvas b;
    for(int n:dims){
        std::vector<Color> pix(n*n);b.begin(pix.data(),n,n,n/64.f,{n*.5f,n*.5f});
        Color honey=0xffc554,ink=0x14131b;
        for(int y=0;y<n;y++)for(int x=0;x<n;x++){
            float dx=std::max(std::abs((x+.5f)-n*.5f)-16*b.scale,0.f);
            float dy=std::max(std::abs((y+.5f)-n*.5f)-16*b.scale,0.f);
            over(pix[y*n+x],tint(0xffda77,0xffb73a,float(y)/n),.5f+15*b.scale-std::sqrt(dx*dx+dy*dy));
        }
        b.bone({-13,-2},{-16.5f,-21},8.65f,1.43f,1);
        b.bone({10,-4},{15.2f,-18.6f},8.6f,1.45f,1);
        b.egg({-1,3.5f},21,17.7f,.036f,3.75f);
        b.bone({8,12},{15,18},5.f,3.7f,3.2f);
        b.bone({15,18},{22.5f,15.5f},3.7f,2.62f,1.5f);
        b.flush(ink);b.finish(false);
        for(int s:{-1,1}){
            V p={-2.7f+s*7.94f,4.64f+s*.47f};
            b.dot(p,5.56f,honey);b.dot(p,n>=28?3.33f:2.55f,ink);
        }
        for(int i=0;i<4;i++)b.line({21.6f,-16.7f},V{21.6f,-16.7f}+rot({5.43f,0},i*pi*.5f+.1f),2.24f,.36f,0xfffbde);
        u32(40);u32(n);u32(n*2);u16(1);u16(32);u32(0);u32(n*n*4);
        for(int i=0;i<4;i++)u32(0);
        for(int y=n-1;y>=0;y--)for(int x=0;x<n;x++){
            Color c=pix[y*n+x],a=c>>24;
            if(a&&a<255){Color v=a<<24;for(int i:{0,8,16})v|=std::min(255u,((c>>i&255)*255+a/2)/a)<<i;c=v;}
            u32(c);
        }
        for(int i=0;i<((n+31)/32)*n;i++)u32(0);
    }
    std::fclose(fp);return 0;
}
