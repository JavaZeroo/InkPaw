#pragma once
#include "motion.hpp"
#include <vector>
#include <limits>

namespace ink {
using Color=std::uint32_t; // 0xRRGGBB for paints, premultiplied 0xAARRGGBB in the DIB.
inline Color tint(Color a,Color b,float f){
    unsigned k=unsigned(sat(f)*256+.5f),j=256-k;
    return (((a&0xff00ff)*j+(b&0xff00ff)*k)>>8&0xff00ff)
        | (((a&0x00ff00)*j+(b&0x00ff00)*k)>>8&0x00ff00);
}
constexpr void over(Color& dst, Color color, float alpha){
    if(alpha>=.998f){dst=color|0xff000000;return;}
    if(alpha<=.002f)return;
    unsigned a=unsigned(alpha*255+.5f);
    unsigned s=256-a-(a>>7),d=256-s;
    dst=((((255*d+(dst>>24)*s+128)>>8))<<24)
       |((((dst&0xff00ff)*s+(color&0xff00ff)*d+0x800080)>>8)&0xff00ff)
       |((((dst&0xff00)*s+(color&0xff00)*d+0x8000)>>8)&0xff00);
}
inline float join(float a,float b,float r){
    float h=std::max(0.f,r-std::abs(a-b));
    return std::min(a,b)-h*h*(.25f/r);
}
struct Rect {
    int l,t,r,b;
    void merge(const Rect& q){l=std::min(l,q.l);t=std::min(t,q.t);r=std::max(r,q.r);b=std::max(b,q.b);}
};

// A local distance field keeps the outer contour continuous when limbs overlap.
// Evaluate each primitive in a tight bounding box and only store the narrow band.
struct Canvas {
    struct Texel {float shape=1e4f;Color color=0;};
    std::vector<Texel> map;
    // Contiguous working distances let the compiler evaluate several
    // neighboring pixels per instruction without strided scatter stores.
    std::vector<float> part,distances;
    int w=0,h=0;
    V origin{};
    Color* pixel=nullptr;
    float scale=1,edge=2,pad=6;
    Rect dirty{},inked{},touched{},covered{};
    bool bodyDrawn=false;
    void begin(Color* pixels,int width,int height,float size,V center,bool reuse=false){
        // Clear every texel actually visited by distance calculations, including
        // the fringe outside the visible outline. The transparent border of a
        // large DIB does not need another full distance-map write every frame.
        bool same=w==width&&h==height;
        if(!same){
            map.assign(size_t(width)*height,Texel{});
            part.assign(map.size(),1e4f);
        }
        else if(touched.r>touched.l){
            for(int y=touched.t;y<touched.b;y++){
                std::fill(map.data()+y*w+touched.l,map.data()+y*w+touched.r,Texel{});
                std::fill(part.data()+y*w+touched.l,part.data()+y*w+touched.r,1e4f);
            }
        }
        // Only the live, privately owned DIB can carry pixels across
        // calls. Previews and caller-supplied buffers get a full clear.
        if(reuse&&same&&pixel==pixels){
            if(covered.l<covered.r)for(int y=covered.t;y<covered.b;y++)
                std::fill(pixel+y*w+covered.l,pixel+y*w+covered.r,0);
        }else std::fill(pixels,pixels+map.size(),0);
        pixel=pixels;w=width;h=height;origin=center;scale=size;
        edge=std::max(1.25f,1.94f*size);
        pad=edge+std::max(2.25f,size*3.35f);
        covered=dirty=inked=touched={w,h,0,0};
        bodyDrawn=false;
    }
    Rect bound(float x,float y,float dx,float dy)const{
        return {std::max(0,int(x-dx)),std::max(0,int(y-dy)),std::min(w,int(x+dx)+1),std::min(h,int(y+dy)+1)};
    }
    V pix(V p)const{return origin+p*scale;}
    template<bool writesMap=false,class F> void capsule(V a,V b,float ra,float rb,float border,F put){
        a=pix(a); b=pix(b);ra*=scale;rb*=scale;
        V ab=b-a;
        float len=ab.len(),outer=std::max(ra,rb)+border;
        bool sphere=len<=std::abs(rb-ra)+.0001f;
        if(sphere){
            if(rb>ra){a=b;ra=rb;}
            Rect box=bound(a.x,a.y,outer,outer);
            if constexpr(writesMap)touched.merge(box);else covered.merge(box);
            for(int y=box.t;y<box.b;++y){
                float dy=y+.5f-a.y;dy*=dy;
                for(int x=box.l;x<box.r;++x){
                    float dx=x+.5f-a.x;
                    put(y*w+x,std::sqrt(dx*dx+dy)-ra);
                }
            }
            return;
        }
        float midX=(a.x+b.x)*.5f,midY=(a.y+b.y)*.5f;
        Rect box=bound(midX,midY,outer+.5f*std::abs(ab.x),outer+.5f*std::abs(ab.y));
        if constexpr(writesMap)touched.merge(box);else covered.merge(box);
        V unit=ab/len;
        float slope=(rb-ra)/len,c=std::sqrt(std::max(.000001f,1-slope*slope)),k=slope/c;
        for(int y=box.t;y<box.b;++y){
            float dy=y+.5f-a.y;
            for(int x=box.l;x<box.r;++x){
                float dx=x+.5f-a.x;
                float u=dx*unit.x+dy*unit.y;
                float v=std::abs(dy*unit.x-dx*unit.y);
                float t=u+v*k;
                if constexpr(writesMap){
                    // Nearest sphere of the tapered capsule, including
                    // the two end caps, with no per-pixel branch.
                    float center=std::clamp(t,0.f,len);
                    float d=u-center;
                    put(y*w+x,std::sqrt(d*d+v*v)-(ra+slope*center));
                }else{
                    float sd=t<0?std::sqrt(u*u+v*v)-ra:(t>len?std::sqrt((u-len)*(u-len)+v*v)-rb:v*c-u*slope-ra);
                    put(y*w+x,sd);
                }
            }
        }
    }
    template<bool writesMap=false,class F>void oval(V pos,float rx,float ry,float angle,float border,F put){
        V a=pix(pos);rx=std::max(.035f,rx*scale);ry=std::max(.035f,ry*scale);
        float c=std::cos(angle),s=std::sin(angle);
        Rect box=bound(a.x,a.y,std::abs(c)*rx+std::abs(s)*ry+border,std::abs(s)*rx+std::abs(c)*ry+border);
        if constexpr(writesMap)touched.merge(box);else covered.merge(box);
        float ix=1/rx,iy=1/ry;
        for(int y=box.t;y<box.b;++y){
            float dy=y+.5f-a.y;
            for(int x=box.l;x<box.r;++x){
                float dx=x+.5f-a.x;
                float u=(dx*c+dy*s)*ix,v=(dy*c-dx*s)*iy;
                float sq=u*u+v*v;
                float dist=(sq<=1e-7f)?-std::min(rx,ry):
                    (sq-std::sqrt(sq))/std::sqrt(u*u*ix*ix+v*v*iy*iy);
                put(y*w+x,dist);
            }
        }
    }
    void mark(V p,float r){
        V a=pix(p);dirty.merge(bound(a.x,a.y,r*scale+pad,r*scale+pad));
    }
#ifdef INKPAW_COMPARE_CANVAS
    static inline bool forceBaseline=false;
#endif
    static bool supportsWide(){
#ifdef INKPAW_COMPARE_CANVAS
        if(forceBaseline)return false;
#endif
#if defined(__GNUC__) && defined(__x86_64__) && !defined(__clang__)
        return __builtin_cpu_supports("avx2");
#else
        return false;
#endif
    }
#if defined(__GNUC__) && defined(__x86_64__) && !defined(__clang__)
    // Win64 callers guarantee 16-byte stack alignment. Realign locally for
    // 256-bit spill slots. Keep FMA disabled to match the baseline rounding.
    __attribute__((target("avx2,no-fma"),noinline,force_align_arg_pointer))
    void wideBone(V a,V b,float ra,float rb,float k){
        capsule<true>(a,b,ra,rb,pad,[&](int i,float d){part[i]=join(part[i],d,k);});
    }
#endif
    void bone(V a,V b,float ra,float rb,float softness=1.8f){
        mark(a,ra);mark(b,rb);
        float k=std::max(.03f,softness*scale);
#if defined(__GNUC__) && defined(__x86_64__) && !defined(__clang__)
        if(supportsWide())return wideBone(a,b,ra,rb,k);
#endif
        capsule<true>(a,b,ra,rb,pad,[&](int i,float d){part[i]=join(part[i],d,k);});
    }
    void bead(V p,float r,float k=2){bone(p,p,r,r,k);}
    void egg(V p,float x,float y,float angle=0,float softness=2){
        mark(p,std::max(x,y)*1.42f);float k=softness*scale;
        oval<true>(p,x,y,angle,pad,[&](int i,float d){part[i]=join(part[i],d,k);});
    }
    void flush(Color color,float rim=0,float softness=2.4f,V root={},float fade=0){
        V base=pix(root);
        float radius2=fade*fade*scale*scale;
        float k=std::max(.12f,softness*scale);
        float fringe=std::max(.72f,scale*.46f);
        for(int y=dirty.t;y<dirty.b;++y)for(int x=dirty.l;x<dirty.r;++x){
            auto& t=map[y*w+x];float d=part[y*w+x];
            if(d>9900)continue;
            part[y*w+x]=1e4f;
            float before=t.shape;
            t.shape=join(before,d,k);
            if(before>0&&d<before)t.color=color;
            else if(d<.65f){
                t.color=d<=-.65f?color:tint(t.color,color,.5f-d*.78f);
            }
            if(rim!=0&&before<0&&std::abs(d)<fringe+.3f){
                float f=std::abs(rim)*sat((fringe+.3f-std::abs(d))/fringe)*sat(-before/(2.2f*scale));
                // Let a joint merge into the body at its attachment point.
                if(fade>0){
                    float dx=x+.5f-base.x,dy=y+.5f-base.y;
                    f*=sm(.09f*radius2,radius2,dx*dx+dy*dy);
                }
                t.color=tint(t.color,rim>0?0xfffdf8:0x241516,f);
            }
        }
        inked.merge(dirty);dirty={w,h,0,0};
    }
    void finish(bool outline,float alpha=1,float contour=0,Color strokeColor=0){
        covered.merge(inked);
        bool filled=false;
        for(int y=inked.t;y<inked.b;++y)for(int x=inked.l;x<inked.r;++x){
            int i=y*w+x;auto t=map[i];
            if(t.shape>edge+.7f)continue;
            if(contour>0&&t.shape>-.5f-contour&&t.shape<.55f)
                t.color=tint(t.color,strokeColor,sat(t.shape+.5f+contour));
            // A fully opaque fill will replace both shadow and outline.
            if(t.shape<-.55f&&alpha>=.998f){pixel[i]=t.color|0xff000000;filled=true;continue;}
            if(outline)over(pixel[i],0xfffdf6,sat(.59f+(edge-t.shape)*.93f)*.967f*alpha);
            over(pixel[i],t.color,sat(.5f-t.shape*.92f)*alpha);
        }
        bodyDrawn|=filled;
    }
    void shadow(V p,float rx,float ry,float opacity,float angle=0){
        if(opacity<=.002f||rx<=0||ry<=0)return;
        V a=pix(p);float c=std::cos(angle),s=std::sin(angle);
        rx*=scale;ry*=scale;
        Rect box=bound(a.x,a.y,std::abs(c)*rx+std::abs(s)*ry+1,std::abs(s)*rx+std::abs(c)*ry+1);
        covered.merge(box);
        // q^3 times opacity vanishes below the compositing cutoff. Use a
        // conservative bound and keep the original per-pixel formula at the edge.
        const float visible=1-std::cbrt(.00198f/opacity);
        static constexpr auto ramp=[](){
            std::array<Color,256> table{};
            for(unsigned i=0;i<table.size();++i)over(table[i],0x251928,float(i)/255);
            return table;
        }();
        for(int y=box.t;y<box.b;++y){
            int l=box.l,r=box.r;
            if(!angle){
                float dy=(y+.5f-a.y)/ry;
                if(dy*dy>visible)continue;
                float span=rx*std::sqrt(visible-dy*dy);
                l=std::max(l,int(a.x-span));
                r=std::min(r,int(a.x+span)+1);
            }
            for(int x=l;x<r;++x){
                float dx=x+.5f-a.x,dy=y+.5f-a.y;
                float u=(dx*c+dy*s)/rx,v=(dy*c-dx*s)/ry;
                float q=sat(1-u*u-v*v);
                float f=q*q*q*opacity;
                if(f<=.002f)continue;
                // Most of the first shadow lands on transparent pixels.
                // Keep normal blending over existing shadows and key props.
                auto& dst=pixel[y*w+x];
                if(!dst&&f<.998f)dst=ramp[unsigned(f*255+.5f)];
                else over(dst,0x251928,f);
            }
        }
    }
    void line(V a,V b,float ra,float rb,Color col,float opacity=1,bool clip=false){
        if(opacity<=0||std::max(ra,rb)<=0)return;
        capsule(a,b,ra,rb,1,[&](int i,float d){
            float f=sat(.5f-d)*opacity;
            if(clip)f*=sat(-map[i].shape);
            if(f>.002f)over(pixel[i],col,f);
        });
    }
    void stroke(V a,V b,float r,Color col,float opacity=1){line(a,b,r,r,col,opacity);}
    void dot(V p,float rad,Color col,float opacity=1){line(p,p,rad,rad,col,opacity);}
    void ellipse(V p,float rx,float ry,float angle,Color col,float opacity=1,bool clip=false){
        if(opacity<=0||rx<.001f||ry<.001f)return;
        oval(p,rx,ry,angle,1,[&](int i,float d){
            float f=sat(.5f-d)*opacity;
            if(clip)f*=sat(-map[i].shape);
            if(f>.002f)over(pixel[i],col,f);
        });
    }
    // Rotated rounded rectangle for the little paper props. Evaluate a
    // single exterior distance so translucent fades have no seams.
    void rounded(V center,float halfX,float halfY,float radius,float angle,Color col,float opacity){
        if(opacity<=0||halfX<=0||halfY<=0)return;
        V mid=pix(center);
        float c=std::cos(angle),s=std::sin(angle);
        halfX*=scale;halfY*=scale;radius=std::min({radius*scale,halfX,halfY});
        Rect box=bound(mid.x,mid.y,std::abs(c)*halfX+std::abs(s)*halfY+1,
                       std::abs(s)*halfX+std::abs(c)*halfY+1);
        covered.merge(box);
        for(int y=box.t;y<box.b;y++)for(int x=box.l;x<box.r;x++){
            float dx=x+.5f-mid.x,dy=y+.5f-mid.y;
            float u=std::abs(dx*c+dy*s)-halfX+radius;
            float v=std::abs(dy*c-dx*s)-halfY+radius;
            float d=u<=0||v<=0?std::max(u,v):std::sqrt(u*u+v*v);
            over(pixel[y*w+x],col,sat(.5f+radius-d)*opacity);
        }
    }
    void arc(V a,V b,V c,float ra,float rb,Color col,float alpha=1,int steps=7,bool clip=false){
        V last=a;float r=ra;
        for(int i=1;i<=steps;i++){
            float k=float(i)/steps;
            V p=mix(mix(a,b,k),mix(b,c,k),k);
            float nr=mix(ra,rb,k);
            line(last,p,r,nr,col,alpha,clip);last=p;r=nr;
        }
    }
};
} // namespace ink
