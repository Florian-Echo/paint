#include "../src/hp7.hpp"
#include <cassert>
#include <random>
using namespace paint;
int main(int,char**){
    // Sparse changes including right/bottom partial tiles and corners.
    DirtyTiles d;d.clear();
    d.mark(0,0);d.mark(32,0);d.mark(0,32);d.mark(32,32);d.mark(69,97);
    auto rs=d.regions(70,98);
    assert(rs.size()==2&&rs[0].l==0&&rs[0].t==0&&rs[0].r==63&&rs[0].b==63);
    assert(rs[1].l==64&&rs[1].t==96&&rs[1].r==69&&rs[1].b==97);

    std::mt19937 gen(2026);
    for(int iter=0;iter<500;iter++){
        int w=1+gen()%257,h=1+gen()%257;
        d.clear();
        vector<bool> coverage(w*h,false),expected(w*h,false);
        for(int j=0;j<20;j++){
            int x=gen()%w,y=gen()%h;
            d.mark(x,y);
            for(int i=y/side*side;i<min(h,(y/side+1)*side);i++)
                for(int k=x/side*side;k<min(w,(x/side+1)*side);k++)expected[i*w+k]=true;
        }
        for(auto r:d.regions(w,h)){
            assert(r.l>=0&&r.t>=0&&r.r<w&&r.b<h);
            for(int y=r.t;y<=r.b;y++)for(int x=r.l;x<=r.r;x++){
                assert(!coverage[y*w+x]);coverage[y*w+x]=true;
            }
        }
        for(size_t i=0;i<coverage.size();i++)
            assert((coverage[i]||!expected[i])&&(d.count*5>=((w+31)/32)*((h+31)/32)*3||coverage[i]==expected[i]));
    }
    assert(SDL_Init(SDL_INIT_VIDEO)==0);
    auto screen=SDL_CreateRGBSurfaceWithFormat(0,1200,720,32,SDL_PIXELFORMAT_ARGB8888);
    App a;a.ren=SDL_CreateSoftwareRenderer(screen);assert(a.ren);
    a.c=Canvas(Image(2560,1440));
    assert(a.c.insert(false));
    a.c.current().opacity=120;
    a.brush.ink=0xffee4488;a.brush.alpha=150;a.brush.radius=4;
    a.brush.line(a.c,{12,12},{2545,1427});a.history.commit(a.c);
    assert(a.c.insert(false));
    a.brush.ink=0xff3344bb;a.brush.alpha=255;
    a.brush.stamp(a.c,20,30);a.brush.stamp(a.c,2530,1410);a.history.commit(a.c);
    a.render();assert(a.c.dirty.empty());
    auto read=[&](){vector<Color> p(1200*720);
        assert(SDL_RenderReadPixels(a.ren,nullptr,SDL_PIXELFORMAT_ARGB8888,p.data(),1200*4)==0);return p;};
    auto before=read();
    a.c.select(0);a.history.step(a.c,false);
    int pixels=0;for(auto r:a.c.dirty.regions(2560,1440))pixels+=(r.r-r.l+1)*(r.b-r.t+1);
    assert(pixels<=8192&&a.c.active==2);
    a.render();auto partial=read();assert(partial!=before);
    a.c.invalidate();a.render();assert(read()==partial);
    a.history.step(a.c,true);a.render();assert(read()==before);
    // A long diagonal must only touch its tiles, not the entire bounding box.
    a.history.step(a.c,false);a.render();
    a.history.step(a.c,false);
    pixels=0;for(auto r:a.c.dirty.regions(2560,1440))pixels+=(r.r-r.l+1)*(r.b-r.t+1);
    assert(pixels<2560*1440/5);
    a.render();partial=read();a.c.invalidate();a.render();assert(read()==partial);
    SDL_DestroyTexture(a.gradient);SDL_DestroyTexture(a.tex);SDL_DestroyRenderer(a.ren);SDL_FreeSurface(screen);SDL_Quit();
    puts("PASS tile coverage, partial upload, undo/redo and full-vs-partial pixel equality");
}
