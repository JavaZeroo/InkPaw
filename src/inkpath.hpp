#pragma once
#include "canvas.hpp"

namespace ink {
// Closed cubic outlines for the line art in the supplied character sheet.
// A contiguous, reusable tile holds squared distances to the outline. Reduce
// overlapping segments before taking the square root once per boundary pixel.
struct InkPath {
    Canvas& b;
    V pts[208];
    int n=0;
    InkPath(Canvas& canvas,V a):b(canvas){pts[n++]=a;}
    InkPath& to(V v){if(n<int(std::size(pts)))pts[n++]=v;return *this;}
    InkPath& curve(V a,V m,V z){
        V o=pts[n-1];
        // The second differences bound the sagitta in display pixels.
        V u=o-a*2.f+m,v=a-m*2.f+z;
        float bend=std::max({std::abs(u.x),std::abs(u.y),std::abs(v.x),std::abs(v.y)});
        int count=std::clamp(int(std::ceil(std::sqrt(5.35f*b.scale*bend))),3,24);
        for(int i=1;i<count;++i){
            float t=float(i)/count,s=1-t;
            to(o*(s*s*s)+a*(3*s*s*t)+m*(3*s*t*t)+z*(t*t*t));
        }
        return to(z);
    }
    InkPath& quad(V m,V z){
        return curve(mix(pts[n-1],m,2.f/3),mix(z,m,2.f/3),z);
    }
    // A physical one-pixel line stays legible at desktop sizes. At high
    // resolution the stroke scales to the proportions of the model sheet.
    float pen(float width=1)const{return width*std::max(.46f,.20f*b.scale);}
    void fill(Color color,float width=1,float opacity=1,bool solid=true,Color trim=0x010101){
        raster(color,trim,pen(width),opacity,solid,true);
    }
    void detail(Color color,float opacity=1){fill(color,0,opacity,false);}
    void stroke(Color color,float width=1,float opacity=1){
        raster(color,color,pen(width),opacity,false,false);
    }
    void raster(Color fill,Color trim,float radius,float opacity,bool solid,bool closed){
        if(opacity<.002f||n<2)return;
        float halo=radius+(solid?b.edge+1.1f:1.1f);
        Rect box{b.w,b.h,0,0};
        for(int i=0;i<n;i++){
            V v=b.pix(pts[i]);
            box.merge(b.bound(v.x,v.y,halo,halo));
        }
        if(box.l>=box.r||box.t>=box.b)return;
        b.touched.merge(box);
        const int stride=box.r-box.l;
        const size_t count=size_t(stride)*(box.b-box.t);
        if(count>b.distances.size())b.distances.resize(std::max(count,b.distances.size()*2));
        auto* band=b.distances.data();
        std::fill_n(band,count,1e8f);
        for(int i=closed?0:1;i<n;++i){
            V a=b.pix(pts[i?i-1:n-1]),z=b.pix(pts[i]),ab=z-a;
            float len=ab.len();
            V axis=len>.0001f?ab/len:V{1,0};
            if(len<=.0001f)len=0;
            Rect area=b.bound((a.x+z.x)*.5f,(a.y+z.y)*.5f,
                              halo+std::abs(ab.x)*.5f,halo+std::abs(ab.y)*.5f);
            int left=std::max(area.l,box.l),right=std::min(area.r,box.r);
            for(int y=std::max(area.t,box.t);y<std::min(area.b,box.b);y++){
                float dy=y+.5f-a.y;
                auto* row=band+(y-box.t)*stride;
                for(int x=left;x<right;x++){
                    float dx=x+.5f-a.x;
                    float u=dx*axis.x+dy*axis.y,v=dy*axis.x-dx*axis.y;
                    float away=std::max(0.f,std::max(-u,u-len));
                    row[x-box.l]=std::min(row[x-box.l],away*away+v*v);
                }
            }
        }
        if(closed){
            // Use a half-open scan rule at vertices. A negative distance
            // flags the pixel immediately following a horizontal crossing.
            for(int i=0;i<n;++i){
                V a=b.pix(pts[i?i-1:n-1]),z=b.pix(pts[i]);
                if(a.y>z.y)std::swap(a,z);
                int y0=std::max(box.t,int(std::ceil(a.y-.5f)));
                int y1=std::min(box.b,int(std::ceil(z.y-.5f)));
                if(y1<=y0)continue;
                float step=(z.x-a.x)/(z.y-a.y);
                for(int y=y0;y<y1;++y){
                    int x=std::max(box.l,int(std::ceil(a.x+(y+.5f-a.y)*step-.5f)));
                    if(x>=box.r)continue;
                    auto& d=band[(y-box.t)*stride+x-box.l];
                    d=d==0?-1e-12f:-d;
                }
            }
        }
        for(int y=box.t;y<box.b;++y){
            bool inside=false;
            auto* row=band+(y-box.t)*stride;
            for(int x=box.l;x<box.r;++x){
                auto& texel=b.map[y*b.w+x];
                float square=row[x-box.l];
                if(square<0){inside=!inside;square=-square;}
                if(!inside&&square==1e8f)continue;
                float d=std::sqrt(square);
                if(inside)d=-d;
                float outer=d-radius;
                float prior=texel.shape;
                if(solid)texel.shape=std::min(prior,outer);
                else if(prior>.55f)continue;
                if(outer>.56f)continue;
                // The interior is fully covered beyond both antialias bands.
                if(d<=-.5f-radius&&opacity>.998f){texel.color=fill;continue;}
                float amount=opacity*sat(.5f-outer);
                Color surface=radius>0?tint(fill,trim,sat(.5f+radius+d)):fill;
                if(solid&&prior>.51f)texel.color=surface;
                else if(amount>.998f)texel.color=surface;
                else texel.color=tint(texel.color,surface,amount);
            }
        }
        if(solid)b.inked.merge(box);
    }
};
} // namespace ink
