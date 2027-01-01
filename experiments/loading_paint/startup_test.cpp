// Desktop-only regression: lazy compression, opaque direct uploads, and
// identical compositing on opaque/mixed/partially updated regions.
#include "hp7.hpp"
#include <cassert>
#include <iostream>
using namespace paint;
int main(){
    assert(compressionState()==0);
    assert(SDL_Init(SDL_INIT_VIDEO)==0);
    auto screen=SDL_CreateRGBSurfaceWithFormat(0,1200,720,32,SDL_PIXELFORMAT_ARGB8888);assert(screen);
    App app;app.ren=SDL_CreateSoftwareRenderer(screen);assert(app.ren);
    app.init(false);app.dir="./";
    app.render();assert(app.display.empty()&&app.c.dirty.empty());
    assert(compressionState()==0); // no loading just to show the first canvas
    Image bmpProbe(16,16);assert(bmp("startup-probe.bmp",bmpProbe,true));
    Image bad(1,1);assert(!unpng("not a png",bad)&&compressionState()==0);
    app.c=Canvas(Image(128,128));
    std::fill(app.c.im.p.begin(),app.c.im.p.end(),0xff1b4261);
    SDL_DestroyTexture(app.tex);app.tex=nullptr;app.c.invalidate();
    app.render();assert(app.display.empty());
    auto read=[&](){
        vector<Color> p(1200u*720u);
        assert(SDL_RenderReadPixels(app.ren,nullptr,SDL_PIXELFORMAT_ARGB8888,p.data(),1200*4)==0);
        return p;
    };
    auto center=[&](){auto d=app.view();return size_t(d.y+d.h/2)*1200+d.x+d.w/2;};
    assert(read()[center()]==0xff1b4261);
    assert(app.c.insert(false));
    std::fill(app.c.im.p.begin(),app.c.im.p.end(),0xffe17841);
    app.c.invalidate();app.render();assert(app.display.empty());
    assert(read()[center()]==0xffe17841); // covered lower layer must not blend
    // A top layer with fractional global opacity must take the normal path.
    app.c.current().opacity=128;app.c.invalidate();app.render();assert(!app.display.empty());
    assert(read()[center()]==app.c.composite(size_t(64)*128+64));
    app.c.current().opacity=255;app.c.invalidate();app.render();
    // Mixed alpha tiles and offsets use the old compositing logic and pitch.
    for(int y=59;y<70;y++)for(int x=59;x<70;x++)app.c.set(x,y,0x80209fc0);
    app.c.endPixels();app.render();auto partial=read();
    assert(partial[center()]==app.c.composite(size_t(64)*128+64));
    app.c.invalidate();app.render();assert(read()==partial);
    assert(compressionState()==0);
    // The first real compressed task loads zlib only now, on its worker.
    app.asyncEnabled=true;
    assert(app.beginTask(34,"startup-test.paint"));app.finishTask(true);
    assert(!app.busy()&&compressionState()==1&&!readFile("startup-test.paint").empty());
    Canvas incoming(Image(1,1));Brush brush;
    assert(loadProject(readFile("startup-test.paint"),incoming,brush));
    assert(incoming.im.p==app.c.im.p&&incoming.layers.size()==app.c.layers.size());
    app.close();SDL_DestroyRenderer(app.ren);SDL_FreeSurface(screen);SDL_Quit();
    std::cout<<"PASS lazy startup/first worker compression, BMP independent, opaque and translucent pixel parity\n";
}
