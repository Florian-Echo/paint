#include "../src/hp7.hpp"
#include <cassert>
using namespace paint;
int main(int,char**){
    assert(SDL_Init(SDL_INIT_VIDEO)==0);
    auto screen=SDL_CreateRGBSurfaceWithFormat(0,1200,720,32,SDL_PIXELFORMAT_ARGB8888);
    App a;a.ren=SDL_CreateSoftwareRenderer(screen);assert(a.ren);
    a.init(false);a.dir="./";a.render();
    auto click=[&](int x,int y){a.press(x,y);a.release();a.render();};
    a.press(350,300);a.motion(620,444);a.release();a.render();
    auto pixels=a.c.im.p;assert(pixels!=Image().p);
    SDL_SaveBMP(screen,"ui.bmp");
    click(450,30);assert(a.c.im.p==Image().p);
    click(530,30);assert(a.c.im.p==pixels);
    click(245,35);click(390,300);if(a.menu==4)click(730,412);
    assert(!a.edited);
    click(160,32);click(355,220);click(710,510);
    assert(a.c.im.w==1280);
    click(245,35);click(700,300);assert(a.c.im.p==pixels);
    click(55,540);a.press(350,240);a.motion(666,449);a.release();a.render();
    assert(a.c.im.p!=pixels);a.autosave();
    assert(!readFile("Paint-auto.paint").empty());
    a.close();SDL_DestroyRenderer(a.ren);SDL_FreeSurface(screen);SDL_Quit();
    puts("PASS UI");
}
