#include "hp13.hpp"
#include "hp16.hpp"
#include <utility>
#if __has_include(<SDL2/SDL.h>)
#include <SDL2/SDL.h>
#else
#include <SDL.h>
#endif

namespace paint {
namespace {
using loader::Vec;
using Poly = std::vector<Vec>;
constexpr double pi=3.14159265358979323846;
constexpr double units=12;
constexpr int centerX=600,centerY=314;
Vec onScreen(Vec p,int index,double scale){
    p=loader::rotate(p,index);
    return {centerX+(p.x-12)*units*scale,centerY+(p.y-12)*units*scale};
}
std::array<Poly,6> rotated(const Poly& p,double scale){
    std::array<Poly,6> paths;
    for(int i=0;i<6;++i){
        paths[i].reserve(p.size());
        for(auto v:p)paths[i].push_back(onScreen(v,i,scale));
    }
    return paths;
}

// Old SDL2: round strokes use a four-level subpixel feather. A row sweep
// takes the maximum coverage/opacity of overlapping discs, not additive
// overdraw. This keeps the silhouette and glowing tail smoother without
// scanning a complete image or allocating a supersampled screen texture.
constexpr int levels=63;
using SpanGroups=std::array<std::vector<SDL_Rect>,levels+1>;
SpanGroups buildCoverage(const std::array<Poly,6>& paths,double radius,bool gradient){
    struct Event {int x,delta;};
    constexpr double offsets[]={.80,.35,-.10,-.55};
    constexpr double cover[]={.20,.45,.75,1.0};
    int top=720,bottom=-1;
    for(auto& path:paths)for(auto v:path){
        top=std::min(top,int(std::floor(v.y-radius-.8)));
        bottom=std::max(bottom,int(std::ceil(v.y+radius+.8)));
    }
    top=std::max(top,0);bottom=std::min(bottom,719);
    SpanGroups groups;
    if(bottom<top)return groups;
    std::vector<std::vector<Event>> rows(size_t(bottom-top+1));
    auto disk=[&](Vec v,double t){
        const double opacity=gradient?std::pow(t,1.8):1;
        for(int k=0;k<4;++k){
            int level=int(std::lround(levels*opacity*cover[k]));
            if(level==0)continue;
            double r=std::max(.1,radius+offsets[k]);
            int y0=std::max(top,int(std::ceil(v.y-r))),y1=std::min(bottom,int(std::floor(v.y+r)));
            for(int y=y0;y<=y1;++y){
                double dy=y-v.y,dx=std::sqrt(std::max(0.0,r*r-dy*dy));
                int l=std::max(0,int(std::ceil(v.x-dx))),rr=std::min(1199,int(std::floor(v.x+dx)));
                if(l<=rr){rows[y-top].push_back({l,level});rows[y-top].push_back({rr+1,-level});}
            }
        }
    };
    for(auto& path:paths){
        if(path.empty())continue;
        disk(path.front(),gradient?0:1);
        for(size_t i=1;i<path.size();++i){
            Vec a=path[i-1],b=path[i];
            int n=std::max(1,int(std::ceil(std::hypot(b.x-a.x,b.y-a.y)/1.8)));
            for(int j=1;j<=n;++j)
                disk({a.x+(b.x-a.x)*j/n,a.y+(b.y-a.y)*j/n},(i-1+double(j)/n)/(path.size()-1));
        }
    }
    for(int y=top;y<=bottom;++y){
        auto& row=rows[y-top];if(row.empty())continue;
        std::sort(row.begin(),row.end(),[](Event a,Event b){return a.x<b.x;});
        std::array<int,levels+1> count{};int active=0,last=row.front().x;
        size_t i=0;
        while(i<row.size()){
            int x=row[i].x;
            if(active>0&&x>last)groups[active].push_back({last,y,x-last,1});
            while(i<row.size()&&row[i].x==x){
                const int k=std::abs(row[i].delta);count[k]+=row[i].delta>0?1:-1;
                if(count[k]>0)active=std::max(active,k);
                ++i;
            }
            while(active>0&&!count[active])--active;
            last=x;
        }
    }
    return groups;
}
bool coverageSpans(SDL_Renderer* r,const std::array<Poly,6>& p,double radius,SDL_Color c,bool gradient,bool cacheBase){
    if(c.a==0)return true;
    // C's completed base has identical coordinates every frame. Cache ONLY
    // those immutable screen spans, not a texture or renderer-owned resource.
    static SpanGroups completedBase;
    static bool cached=false;
    SpanGroups current;
    const SpanGroups* groups=&current;
    if(cacheBase){
        if(!cached){completedBase=buildCoverage(p,radius,false);cached=true;}
        groups=&completedBase;
    }else current=buildCoverage(p,radius,gradient);
    for(int i=1;i<=levels;++i)if(!(*groups)[i].empty()){
        SDL_SetRenderDrawColor(r,c.r,c.g,c.b,Uint8(std::lround(c.a*double(i)/levels)));
        if(SDL_RenderFillRects(r,(*groups)[i].data(),int((*groups)[i].size()))!=0)return false;
    }
    return true;
}
#if SDL_VERSION_ATLEAST(2,0,18)
// Public SDL API only. SDL submits these triangle meshes through its own
// selected backend (including opengles2); never bind a second GL context.
bool mesh(SDL_Renderer* r,const std::array<Poly,6>& paths,double radius,SDL_Color c,bool gradient){
    if(c.a==0)return true;
    std::vector<SDL_Vertex> vertices;
    std::vector<int> indices;
    const double inside=std::max(.1,radius-.55),outside=radius+.85;
    auto vtx=[&](Vec p,double progress,double coverage){
        SDL_Color color=c;
        color.a=Uint8(std::lround(c.a*coverage*(gradient?std::pow(progress,1.8):1)));
        vertices.push_back({{float(p.x),float(p.y)},color,{0,0}});
        return int(vertices.size())-1;
    };
    auto tri=[&](int a,int b,int c){indices.insert(indices.end(),{a,b,c});};
    auto quad=[&](int a,int b,int c,int d){tri(a,b,c);tri(b,d,c);};
    auto cap=[&](Vec center,double direction,bool full,double progress){
        int middle=vtx(center,progress,1),lastInner=-1,lastOuter=-1;
        int sides=full?40:20;
        for(int j=0;j<=sides;++j){
            double a=direction+(full?2*pi:pi)*j/sides;
            Vec normal{std::cos(a),std::sin(a)};
            int in=vtx({center.x+inside*normal.x,center.y+inside*normal.y},progress,1);
            int out=vtx({center.x+outside*normal.x,center.y+outside*normal.y},progress,0);
            if(j){tri(middle,lastInner,in);quad(lastInner,lastOuter,in,out);}
            lastInner=in;lastOuter=out;
        }
    };
    for(auto& input:paths){
        Poly p;p.reserve(input.size());
        for(auto q:input)if(p.empty()||std::hypot(q.x-p.back().x,q.y-p.back().y)>1e-6)p.push_back(q);
        if(p.empty())continue;
        if(p.size()==1){cap(p.front(),0,true,1);continue;}
        std::vector<Vec> normals;normals.reserve(p.size()-1);
        for(size_t i=1;i<p.size();++i){
            double dx=p[i].x-p[i-1].x,dy=p[i].y-p[i-1].y,len=std::hypot(dx,dy);
            normals.push_back({-dy/len,dx/len});
        }
        int start=int(vertices.size());
        for(size_t i=0;i<p.size();++i){
            Vec normal=i==0?normals.front():i+1==p.size()?normals.back():normals[i];
            if(i&&i+1<p.size()){
                Vec a=normals[i-1],b=normals[i];
                double nl=std::hypot(a.x+b.x,a.y+b.y);
                if(nl>1e-6){
                    Vec m{(a.x+b.x)/nl,(a.y+b.y)/nl};
                    double factor=1/std::max(.65,m.x*b.x+m.y*b.y);
                    normal={m.x*factor,m.y*factor};
                }
            }
            double progress=double(i)/(p.size()-1);
            vtx({p[i].x+outside*normal.x,p[i].y+outside*normal.y},progress,0);
            vtx({p[i].x+inside*normal.x,p[i].y+inside*normal.y},progress,1);
            vtx({p[i].x-inside*normal.x,p[i].y-inside*normal.y},progress,1);
            vtx({p[i].x-outside*normal.x,p[i].y-outside*normal.y},progress,0);
            if(i){
                int previous=start+int(4*i)-4,next=previous+4;
                for(int j=0;j<3;++j)quad(previous+j,previous+j+1,next+j,next+j+1);
            }
        }
        double a=std::atan2(p[1].y-p[0].y,p[1].x-p[0].x);
        double b=std::atan2(p.back().y-p[p.size()-2].y,p.back().x-p[p.size()-2].x);
        cap(p.front(),a+pi/2,false,0);
        cap(p.back(),b-pi/2,false,1);
    }
    return vertices.empty()||SDL_RenderGeometry(r,nullptr,vertices.data(),int(vertices.size()),indices.data(),int(indices.size()))==0;
}
#endif
bool drawStroke(SDL_Renderer* r,const Poly& points,double scale,double width,SDL_Color color,bool geometry,bool gradient=false,bool cacheBase=false){
    if(points.empty()||color.a==0)return true;
    auto paths=rotated(points,scale);
    double radius=width*units*scale/2;
#if SDL_VERSION_ATLEAST(2,0,18)
    if(geometry)return mesh(r,paths,radius,color,gradient);
#else
    (void)geometry;
#endif
    return coverageSpans(r,paths,radius,color,gradient,cacheBase);
}
Uint8 channel(double v){return Uint8(std::clamp(int(std::lround(v)),0,255));}
SDL_Color baseColor(double b,Uint8 alpha=255){
    return {channel(255*b),channel(255*b+3),channel(255*b+8),alpha};
}
// The fallback previously sorted thousands of scanline events on every C
// frame. Cache the fixed six-fold contour and distances to the closed route,
// then only evaluate bounded opacity samples in a small streaming texture.
// No full-screen texture, GL context changes, worker renderer calls, or
// precomputed frames; the original clock drives every animated sample.
struct FlowCache {
    static constexpr int side=320,x0=centerX-side/2,y0=centerY-side/2;
    static constexpr int count=side*side;
    struct Sample {uint16_t phase=0;Uint8 core=0,glow=0;};
    struct Pixel {Uint8 base=0,n=0;std::array<Sample,6> samples{};};
    struct Near {float d2=1e10f;uint16_t phase=0;};
    std::vector<Pixel> map;
    std::vector<int> active;
    std::vector<uint32_t> pixels;
    std::vector<Uint8> headCore,headGlow;
    SDL_Renderer* owner=nullptr;
    SDL_Texture* texture=nullptr;
    bool failed=false;

    static Uint8 coverage(double radius,double d){
        // Smooth sub-pixel feather, equivalent to the span/mesh edge width.
        return channel(255*std::clamp((radius+.8-d)/1.35,0.0,1.0));
    }
    static void nearPath(const loader::Path& path,int rotation,double maxR,std::vector<Near>& near){
        for(size_t i=1;i<path.points.size();++i){
            Vec a=onScreen(path.points[i-1],rotation,1),b=onScreen(path.points[i],rotation,1);
            a.x-=x0;a.y-=y0;b.x-=x0;b.y-=y0;
            float dx=float(b.x-a.x),dy=float(b.y-a.y),len2=dx*dx+dy*dy;
            if(len2<1e-8f)continue;
            int l=std::max(0,int(std::floor(std::min(a.x,b.x)-maxR)));
            int r=std::min(side-1,int(std::ceil(std::max(a.x,b.x)+maxR)));
            int t=std::max(0,int(std::floor(std::min(a.y,b.y)-maxR)));
            int bot=std::min(side-1,int(std::ceil(std::max(a.y,b.y)+maxR)));
            const double start=path.length[i-1]/path.total,span=(path.length[i]-path.length[i-1])/path.total;
            const float ax=float(a.x),ay=float(a.y),inv=1/len2;
            for(int y=t;y<=bot;++y)for(int x=l;x<=r;++x){
                float ux=x+.5f-ax,uy=y+.5f-ay;
                float q=std::clamp((ux*dx+uy*dy)*inv,0.f,1.f);
                float px=ux-q*dx,py=uy-q*dy,dd=px*px+py*py;
                auto& v=near[size_t(y)*side+x];
                if(dd<v.d2){
                    v.d2=dd;v.phase=uint16_t(std::lround((start+span*q)*65536));
                }
            }
        }
    }
    void prepare(){
        const auto& d=loader::design();
        map.assign(count,Pixel{});pixels.assign(count,0);
        headCore.assign(count,0);headGlow.assign(count,0);
        active.clear();active.reserve(count/2);
        // Reuse exactly the same AA span silhouette as the completed A frame.
        // The mask is prepared once; it costs no hundreds of rectangles per C frame.
        auto base=buildCoverage(rotated(d.draw.slice(0,1),1),1.55*units/2,false);
        for(int level=1;level<=levels;++level)for(auto rr:base[level]){
            int y=rr.y-y0,l=std::max(0,rr.x-x0),right=std::min(side,rr.x+rr.w-x0);
            if(y>=0&&y<side)for(int x=l;x<right;++x)
                map[size_t(y)*side+x].base=Uint8(std::lround(255.0*level/levels));
        }
        std::vector<Near> near(count); // one temporary lobe at a time
        constexpr double coreR=1.48*units/2,glowR=2.9*units/2;
        for(int i=0;i<6;++i){
            std::fill(near.begin(),near.end(),Near{});
            nearPath(d.loop,i,glowR+.8,near);
            for(int j=0;j<count;++j){
                if(near[j].d2>(glowR+.8)*(glowR+.8))continue;
                double distance=std::sqrt(near[j].d2);
                auto& p=map[j];
                auto g=coverage(glowR,distance);
                if(g)p.samples[p.n++]={near[j].phase,coverage(coreR,distance),g};
            }
        }
        for(int i=0;i<count;++i)if(map[i].base||map[i].n)active.push_back(i);
    }
    // Composite straight-alpha colors over the original 65% base. Retain the
    // same glow/flow palette and the six identical round heads.
    static uint32_t over(uint32_t dst,unsigned r,unsigned g,unsigned b,unsigned a){
        if(!a)return dst;
        unsigned da=dst>>24,keep=(da*(255-a)+127)/255,alpha=a+keep;
        return alpha<<24|((r*a+((dst>>16)&255)*keep+alpha/2)/alpha)<<16|
            ((g*a+((dst>>8)&255)*keep+alpha/2)/alpha)<<8|
            ((b*a+(dst&255)*keep+alpha/2)/alpha);
    }
    void reset(SDL_Renderer* r){
        if(owner==r){if(texture)SDL_DestroyTexture(texture);texture=nullptr;owner=nullptr;failed=false;}
    }
    bool render(SDL_Renderer* r,const loader::Frame& f){
        if(owner!=r){owner=r;texture=nullptr;failed=false;}
        if(failed)return false;
        try{
            if(map.empty()){
                auto start=SDL_GetTicks();prepare();
                SDL_Log("PAINT_FLOW_CACHE %u ms, %u active pixels, %dx%d texture",
                    SDL_GetTicks()-start,unsigned(active.size()),side,side);
            }
            if(!texture){
                texture=SDL_CreateTexture(r,SDL_PIXELFORMAT_ARGB8888,SDL_TEXTUREACCESS_STREAMING,side,side);
                if(!texture||SDL_SetTextureBlendMode(texture,SDL_BLENDMODE_BLEND)!=0){
                    if(texture)SDL_DestroyTexture(texture);
                    texture=nullptr;failed=true;return false;
                }
#if SDL_VERSION_ATLEAST(2,0,12)
                SDL_SetTextureScaleMode(texture,SDL_ScaleModeLinear);
#endif
            }
            // 1024-value opacity tables; no pow per pixel or segment.
            std::array<Uint8,1025> coreLut{},glowLut{};
            for(int q=0;q<=1024;++q){
                double amount=f.effect*std::pow(1-double(q)/1024,1.8);
                coreLut[q]=channel(225*amount);glowLut[q]=channel(31*amount);
            }
            unsigned head=uint16_t(std::lround(f.head*65536));
            unsigned tail=std::max(1u,unsigned(std::lround(f.tail*65536)));
            // Only six very small head discs. Compute max coverage so
            // intersections don't create extra additive bright spots.
            std::fill(headCore.begin(),headCore.end(),0);
            std::fill(headGlow.begin(),headGlow.end(),0);
            constexpr double hCore=1.4*units/2,hGlow=2.6*units/2;
            for(int rotation=0;rotation<6;++rotation){
                Vec h=onScreen(loader::design().loop.at(f.head),rotation,1);
                h.x-=x0;h.y-=y0;
                int l=std::max(0,int(std::floor(h.x-hGlow-.8)));
                int right=std::min(side-1,int(std::ceil(h.x+hGlow+.8)));
                int t=std::max(0,int(std::floor(h.y-hGlow-.8)));
                int bot=std::min(side-1,int(std::ceil(h.y+hGlow+.8)));
                for(int y=t;y<=bot;++y)for(int x=l;x<=right;++x){
                    double dist=std::hypot(x+.5-h.x,y+.5-h.y);
                    int i=y*side+x;
                    headGlow[i]=std::max(headGlow[i],channel(39*f.effect*coverage(hGlow,dist)/255));
                    headCore[i]=std::max(headCore[i],channel(f.effect*coverage(hCore,dist)));
                }
            }
            for(int i:active){
                auto& p=map[i];unsigned core=0,glow=0;
                for(int j=0;j<p.n;++j){
                    auto v=p.samples[j];
                    unsigned delta=(head-unsigned(v.phase))&65535u;
                    if(delta>tail)continue;
                    unsigned q=delta*1024/tail;
                    core=std::max(core,(unsigned(v.core)*coreLut[q]+127)/255);
                    glow=std::max(glow,(unsigned(v.glow)*glowLut[q]+127)/255);
                }
                uint32_t value=uint32_t(p.base)<<24|0x00a6a9aeu;
                value=over(value,211,229,255,glow);
                value=over(value,255,255,255,core);
                value=over(value,216,232,255,headGlow[i]);
                pixels[i]=over(value,255,255,255,headCore[i]);
            }
            if(SDL_UpdateTexture(texture,nullptr,pixels.data(),side*4)!=0){
                SDL_DestroyTexture(texture);texture=nullptr;failed=true;return false;
            }
            SDL_Rect dest{x0,y0,side,side};
            if(SDL_RenderCopy(r,texture,nullptr,&dest)!=0){
                SDL_DestroyTexture(texture);texture=nullptr;failed=true;return false;
            }
            return true;
        }catch(const std::bad_alloc&){map.clear();pixels.clear();active.clear();headCore.clear();headGlow.clear();failed=true;return false;}
    }
};
FlowCache flowCache;
bool renderFrame(SDL_Renderer* r,Uint32 elapsed,int variant,bool dark,bool geometry,bool& cachedC){
    SDL_RenderSetClipRect(r,nullptr);
    SDL_SetRenderDrawColor(r,dark?17:27,dark?20:34,dark?24:41,255);SDL_RenderClear(r);
    SDL_SetRenderDrawBlendMode(r,SDL_BLENDMODE_BLEND);
    const auto& d=loader::design();auto f=loader::frame(elapsed,variant);
    if(f.drawProgress<=0)return true;
    if(!geometry&&variant==1&&f.drawProgress>=1&&f.effect>0&&flowCache.render(r,f)){
        cachedC=true;return true;
    }
    auto base=d.draw.slice(0,f.drawProgress);
    // The completed knot stays readable at the user's exact 65% baseline in C.
    if(!drawStroke(r,base,f.scale,1.55,baseColor(f.base),geometry,false,variant==1&&f.drawProgress>=1))return false;
    if(variant==0||f.effect<=0)return true;
    // Mesh or emergency span route, if the optimized texture cannot be created.
    auto tail=d.loop.slice(f.head-f.tail,f.head);
    if(!drawStroke(r,tail,1,2.9,{211,229,255,channel(31*f.effect)},geometry,true))return false;
    if(!drawStroke(r,tail,1,1.48,{255,255,255,channel(225*f.effect)},geometry,true))return false;
    // A tight head and restrained glow avoid washing out the silver knot.
    Poly head{d.loop.at(f.head)};
    if(!drawStroke(r,head,1,2.6,{216,232,255,channel(39*f.effect)},geometry))return false;
    return drawStroke(r,head,1,1.4,{255,255,255,channel(255*f.effect)},geometry);
}
}
// Called before SDL destroys/recreates renderer resources. CPU path data is
// immutable and may be reused after a device reset.
void resetLoaderTexture(SDL_Renderer* renderer){flowCache.reset(renderer);}
string drawLoader(SDL_Renderer* r,Uint32 elapsed,int variant,bool dark,bool forceFallback){
    SDL_RendererInfo info{};
    if(SDL_GetRendererInfo(r,&info)!=0)info={};
    SDL_BlendMode previous=SDL_BLENDMODE_NONE;
    SDL_GetRenderDrawBlendMode(r,&previous);
    bool meshUsed=false,cachedC=false;
#if SDL_VERSION_ATLEAST(2,0,18)
    if(!forceFallback)meshUsed=renderFrame(r,elapsed,variant,dark,true,cachedC);
#else
    (void)forceFallback;
#endif
    bool ok=meshUsed||renderFrame(r,elapsed,variant,dark,false,cachedC);
    SDL_SetRenderDrawBlendMode(r,previous);
    string backend=meshUsed?"SDL mesh":"SDL span fallback";
    if(cachedC)backend+=" + cached C";
    if(!ok)backend+=" (draw failed)";
    backend+=" / ";backend+=info.name?info.name:"unknown";
    backend+=(info.flags&SDL_RENDERER_ACCELERATED)?" / accelerated":" / software or unknown";
    return backend;
}
}
