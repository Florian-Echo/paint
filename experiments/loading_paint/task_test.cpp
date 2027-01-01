#include "hp7.hpp"
#include <cassert>
#include <iostream>

using namespace paint;
int main(int argc,char** argv){
    const bool expectModule=argc>1&&string(argv[1])=="module";
    assert(SDL_Init(SDL_INIT_VIDEO)==0);
    Canvas c(Image(320,200));Brush brush;brush.ink=0xff227766;
    c.set(10,11,brush.ink);c.endPixels();
    auto original=projectCode(c,brush);
    assert(!original.empty());
    auto saved=executeTask(34,"job.paint","",c,brush,1);
    assert(saved.ok&&saved.module==expectModule&&codecCrc==nullptr);
    assert(readFile("job.paint")==original);
    auto loaded=executeTask(37,"job.paint","",c,brush,1);
    assert(loaded.ok&&loaded.module==expectModule&&loaded.incoming);
    assert(loaded.incoming->im.p==c.im.p&&loaded.brush.ink==brush.ink&&codecCrc==nullptr);
    auto invalid=executeTask(37,"not-a-file","",c,brush,1);
    assert(!invalid.ok&&!invalid.incoming);
    auto pngTask=executeTask(35,"job.png","",c,brush,1);
    assert(pngTask.ok&&readFile("job.png")==png(c.flatten()));
    auto pngOpen=executeTask(38,"job.png","",c,brush,1);
    assert(pngOpen.ok&&pngOpen.incoming->im.p==c.flatten().p);
    auto code=executeTask(40,"","",c,brush,1);
    assert(code.ok&&code.clipboard==encode(c.flatten()));
    auto textOpen=executeTask(42,"",code.clipboard,c,brush,1);
    assert(textOpen.ok&&textOpen.incoming->im.p==c.flatten().p);
    auto screen=SDL_CreateRGBSurfaceWithFormat(0,1200,720,32,SDL_PIXELFORMAT_ARGB8888);
    assert(screen);
    App app;
    app.ren=SDL_CreateSoftwareRenderer(screen);assert(app.ren);
    app.init(false);app.dir="./";app.c=move(c);app.brush=brush;
    app.asyncEnabled=true;app.edited=true;
    auto pixels=app.c.im.p;
    app.action(34,true);assert(app.busy());
    app.press(250,250);app.motion(600,350);app.release();assert(app.c.im.p==pixels);
    app.renderLoading();
    app.finishTask(true);
    assert(!app.busy()&&!app.edited&&readFile("Paint-1.paint")==original);
    assert(app.status=="Saved slot 1");
    app.action(37,true);assert(app.busy());
    app.finishTask(true);
    assert(!app.busy()&&app.c.im.p==pixels);
    // Check both after-draw effects actually produce different frames.
    auto frame=[&](int t,int variant){
        drawLoader(app.ren,t,variant,false);SDL_RenderPresent(app.ren);
        return crc(string(static_cast<const char*>(screen->pixels),screen->pitch*screen->h),0,screen->pitch*screen->h);
    };
    auto a=frame(200,0);auto b=frame(2350,0);auto d=frame(2850,0);
    auto x=frame(3150,1);auto y=frame(3650,1);
    assert(a!=b&&b!=d&&x!=y&&b!=x);
    app.close();
    SDL_DestroyRenderer(app.ren);SDL_FreeSurface(screen);SDL_Quit();
    std::cout<<"PASS task lifecycle, module/fallback parity, PT3/PNG/code, frozen editing, A+B/A+C frames\n";
}
