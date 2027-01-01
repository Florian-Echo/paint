#include "hp13.hpp"

namespace paint {
namespace {
constexpr double pi=3.14159265358979323846;
struct XY {double x,y;};
XY curve(XY a,XY b,XY c,XY d,double t){
    double u=1-t;
    return {u*u*u*a.x+3*u*u*t*b.x+3*u*t*t*c.x+t*t*t*d.x,
            u*u*u*a.y+3*u*u*t*b.y+3*u*t*t*c.y+t*t*t*d.y};
}
void line(SDL_Renderer* r,SDL_Point a,SDL_Point b,int thickness){
    // Compact, rounded stroke at 1200x720 logical coordinates.
    for(int i=-thickness;i<=thickness;++i){
        SDL_RenderDrawLine(r,a.x+i,a.y,b.x+i,b.y);
        SDL_RenderDrawLine(r,a.x,a.y+i,b.x,b.y+i);
    }
}
}
// Original six-loop emblem inspired by the assistant's knot mark; procedural,
// no image asset, no GL dependencies. A draws the loops, B breathes, C flows.
void drawLoader(SDL_Renderer* r,Uint32 elapsed,int variant,bool dark){
    auto millis=double(elapsed);
    double progress=clamp(millis/620.0,0.0,1.0);
    double after=max(0.0,millis-620.0);
    double phase=after/1150.0*2*pi;
    double scale=variant==0&&progress>=1?1.0+0.045*sin(phase):1.0;
    SDL_RenderSetClipRect(r,nullptr);
    SDL_SetRenderDrawColor(r,dark?17:242,dark?25:246,dark?40:252,255);
    SDL_RenderClear(r);
    const XY curves[4][4]={
        {{0,-31},{-40,-55},{-47,-105},{-9,-122}},
        {{-9,-122},{24,-137},{63,-105},{49,-68}},
        {{49,-68},{36,-38},{13,-14},{-13,-9}},
        {{-13,-9},{-28,-8},{-13,-18},{0,-31}}
    };
    constexpr int pieces=4,steps=18,total=pieces*steps;
    int visible=int(progress*6*total);
    for(int lobe=0;lobe<6;lobe++){
        double a=lobe*pi/3,cs=cos(a),sn=sin(a);
        auto screen=[&](XY p){return SDL_Point{600+int(scale*(cs*p.x-sn*p.y)),340+int(scale*(sn*p.x+cs*p.y))};};
        for(int j=0;j<total;j++){
            if(lobe*total+j>=visible)break;
            int k=j/steps,index=j%steps;
            auto& c=curves[k];
            auto p=screen(curve(c[0],c[1],c[2],c[3],double(index)/steps));
            auto q=screen(curve(c[0],c[1],c[2],c[3],double(index+1)/steps));
            double wave=variant==1&&progress>=1?pow(max(0.0,cos(phase-a-j*0.035)),7.0):0;
            double breath=variant==0&&progress>=1?0.5+0.5*sin(phase):0.45;
            int base=dark?155:78;
            int v=int(clamp(base+30*breath+65*wave,0.0,255.0));
            SDL_SetRenderDrawColor(r,Uint8(v*0.65),Uint8(min(255,v+42)),Uint8(min(255,v+30)),255);
            line(r,p,q,3);
        }
    }
}
}
