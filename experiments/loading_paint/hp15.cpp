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

// Older SDL2: rasterize bounded round strokes as merged horizontal spans,
// submitted in a single batched draw. No full-screen pixel buffer or texture.
bool spans(SDL_Renderer* r,const std::array<Poly,6>& p,double radius,SDL_Color c){
    if(c.a==0)return true;
    int top=720,bottom=-1;
    for(auto& path:p)for(auto v:path){
        top=std::min(top,int(std::floor(v.y-radius)));
        bottom=std::max(bottom,int(std::ceil(v.y+radius)));
    }
    top=std::max(top,0);bottom=std::min(bottom,719);
    if(bottom<top)return true;
    std::vector<std::vector<std::pair<int,int>>> rows(size_t(bottom-top+1));
    auto disk=[&](Vec v){
        int y0=std::max(top,int(std::ceil(v.y-radius)));
        int y1=std::min(bottom,int(std::floor(v.y+radius)));
        for(int y=y0;y<=y1;++y){
            double dy=y-v.y;
            double dx=std::sqrt(std::max(0.0,radius*radius-dy*dy));
            int l=std::max(0,int(std::ceil(v.x-dx))),rr=std::min(1199,int(std::floor(v.x+dx)));
            if(l<=rr)rows[y-top].push_back({l,rr});
        }
    };
    for(auto& path:p){
        if(path.empty())continue;
        disk(path.front());
        for(size_t i=1;i<path.size();++i){
            Vec a=path[i-1],b=path[i];
            int n=std::max(1,int(std::ceil(std::hypot(b.x-a.x,b.y-a.y)/1.5)));
            for(int j=1;j<=n;++j)disk({a.x+(b.x-a.x)*j/n,a.y+(b.y-a.y)*j/n});
        }
    }
    std::vector<SDL_Rect> rects;
    for(int y=top;y<=bottom;++y){
        auto& row=rows[y-top];if(row.empty())continue;
        std::sort(row.begin(),row.end());
        int l=row[0].first,rr=row[0].second;
        for(size_t i=1;i<row.size();++i){
            if(row[i].first<=rr+1)rr=std::max(rr,row[i].second);
            else {rects.push_back({l,y,rr-l+1,1});l=row[i].first;rr=row[i].second;}
        }
        rects.push_back({l,y,rr-l+1,1});
    }
    SDL_SetRenderDrawColor(r,c.r,c.g,c.b,c.a);
    return rects.empty()||SDL_RenderFillRects(r,rects.data(),int(rects.size()))==0;
}
// The tail's opacity changes continuously along one shared path. For old
// SDL, merge overlapping brush spans by maximum opacity (not additive caps).
// This avoids bright seams at every discretized segment, without a pixel loop.
bool gradientSpans(SDL_Renderer* r,const std::array<Poly,6>& p,double radius,SDL_Color c){
    if(c.a==0)return true;
    constexpr int levels=63;
    struct Event {int x,delta;};
    int top=720,bottom=-1;
    for(auto& path:p)for(auto v:path){
        top=std::min(top,int(std::floor(v.y-radius)));
        bottom=std::max(bottom,int(std::ceil(v.y+radius)));
    }
    top=std::max(top,0);bottom=std::min(bottom,719);
    if(bottom<top)return true;
    std::vector<std::vector<Event>> rows(size_t(bottom-top+1));
    auto disk=[&](Vec v,double t){
        int level=int(std::lround(levels*std::pow(t,1.8)));
        if(level==0)return;
        int y0=std::max(top,int(std::ceil(v.y-radius))),y1=std::min(bottom,int(std::floor(v.y+radius)));
        for(int y=y0;y<=y1;++y){
            double dy=y-v.y,dx=std::sqrt(std::max(0.0,radius*radius-dy*dy));
            int l=std::max(0,int(std::ceil(v.x-dx))),rr=std::min(1199,int(std::floor(v.x+dx)));
            if(l<=rr){ rows[y-top].push_back({l,level});rows[y-top].push_back({rr+1,-level}); }
        }
    };
    for(auto& path:p){
        if(path.size()<2)continue;
        for(size_t i=1;i<path.size();++i){
            Vec a=path[i-1],b=path[i];
            int n=std::max(1,int(std::ceil(std::hypot(b.x-a.x,b.y-a.y)/1.5)));
            for(int j=1;j<=n;++j)
                disk({a.x+(b.x-a.x)*j/n,a.y+(b.y-a.y)*j/n},(i-1+double(j)/n)/(path.size()-1));
        }
    }
    std::array<std::vector<SDL_Rect>,levels+1> groups;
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
    for(int i=1;i<=levels;++i)if(!groups[i].empty()){
        SDL_SetRenderDrawColor(r,c.r,c.g,c.b,Uint8(std::lround(c.a*double(i)/levels)));
        if(SDL_RenderFillRects(r,groups[i].data(),int(groups[i].size()))!=0)return false;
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
    auto vtx=[&](Vec p,double progress){
        SDL_Color color=c;
        if(gradient)color.a=Uint8(std::lround(c.a*std::pow(progress,1.8)));
        vertices.push_back({{float(p.x),float(p.y)},color,{0,0}});
        return int(vertices.size())-1;
    };
    auto cap=[&](Vec center,double direction,bool full,double progress){
        int i=vtx(center,progress),last=-1;
        int sides=full?24:12;
        for(int j=0;j<=sides;++j){
            double a=direction+(full?2*pi:pi)*j/sides;
            int k=vtx({center.x+radius*std::cos(a),center.y+radius*std::sin(a)},progress);
            if(j!=0) {indices.push_back(i);indices.push_back(last);indices.push_back(k);}
            last=k;
        }
    };
    for(auto& input:paths){
        Poly p; p.reserve(input.size());
        for(auto q:input)
            if(p.empty()||std::hypot(q.x-p.back().x,q.y-p.back().y)>1e-6)p.push_back(q);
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
            vtx({p[i].x+radius*normal.x,p[i].y+radius*normal.y},progress);
            vtx({p[i].x-radius*normal.x,p[i].y-radius*normal.y},progress);
            if(i){
                int a=start+int(2*i)-2,b=a+1,d=a+2,e=a+3;
                indices.insert(indices.end(),{a,b,d,b,e,d});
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
bool drawStroke(SDL_Renderer* r,const Poly& points,double scale,double width,SDL_Color color,bool geometry,bool gradient=false){
    if(points.empty()||color.a==0)return true;
    auto paths=rotated(points,scale);
    double radius=width*units*scale/2;
#if SDL_VERSION_ATLEAST(2,0,18)
    if(geometry)return mesh(r,paths,radius,color,gradient);
#else
    (void)geometry;
#endif
    return gradient?gradientSpans(r,paths,radius,color):spans(r,paths,radius,color);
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
    if(!drawStroke(r,base,f.scale,1.68,baseColor(f.base,80),geometry))return false;
    if(!drawStroke(r,base,f.scale,1.48,baseColor(f.base),geometry))return false;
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
