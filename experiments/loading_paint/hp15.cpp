#include "hp13.hpp"
#include "hp16.hpp"
#include <utility>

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
bool renderFrame(SDL_Renderer* r,Uint32 elapsed,int variant,bool dark,bool geometry){
    SDL_RenderSetClipRect(r,nullptr);
    SDL_SetRenderDrawColor(r,dark?17:27,dark?20:34,dark?24:41,255);SDL_RenderClear(r);
    SDL_SetRenderDrawBlendMode(r,SDL_BLENDMODE_BLEND);
    const auto& d=loader::design();auto f=loader::frame(elapsed,variant);
    if(f.drawProgress<=0)return true;
    auto base=d.draw.slice(0,f.drawProgress);
    // The completed knot stays readable at the user's exact 65% baseline in C.
    if(!drawStroke(r,base,f.scale,1.55,baseColor(f.base),geometry,false,variant==1&&f.drawProgress>=1))return false;
    if(variant==0||f.effect<=0)return true;
    // Continuous per-vertex opacity (or merged span levels), no separate
    // capsule caps at tail bands. All six heads rotate one path, not time.
    auto tail=d.loop.slice(f.head-f.tail,f.head);
    if(!drawStroke(r,tail,1,2.9,{211,229,255,channel(31*f.effect)},geometry,true))return false;
    if(!drawStroke(r,tail,1,1.48,{255,255,255,channel(225*f.effect)},geometry,true))return false;
    // A tight head and restrained glow avoid washing out the silver knot.
    Poly head{d.loop.at(f.head)};
    if(!drawStroke(r,head,1,2.6,{216,232,255,channel(39*f.effect)},geometry))return false;
    return drawStroke(r,head,1,1.4,{255,255,255,channel(255*f.effect)},geometry);
}
}
string drawLoader(SDL_Renderer* r,Uint32 elapsed,int variant,bool dark,bool forceFallback){
    SDL_RendererInfo info{};
    if(SDL_GetRendererInfo(r,&info)!=0)info={};
    SDL_BlendMode previous=SDL_BLENDMODE_NONE;
    SDL_GetRenderDrawBlendMode(r,&previous);
    bool meshUsed=false;
#if SDL_VERSION_ATLEAST(2,0,18)
    if(!forceFallback)meshUsed=renderFrame(r,elapsed,variant,dark,true);
#else
    (void)forceFallback;
#endif
    bool ok=meshUsed||renderFrame(r,elapsed,variant,dark,false);
    SDL_SetRenderDrawBlendMode(r,previous);
    string backend=meshUsed?"SDL mesh":"SDL span fallback";
    if(!ok)backend+=" (draw failed)";
    backend+=" / ";backend+=info.name?info.name:"unknown";
    backend+=(info.flags&SDL_RENDERER_ACCELERATED)?" / accelerated":" / software or unknown";
    return backend;
}
}
