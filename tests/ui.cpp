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
    // Preview must never modify the image or record undo before release.
    a.action(16);a.render();
    for(Tool tool:{Line,Box,Oval}){
        a.brush.tool=tool;a.brush.radius=32;
        auto initial=a.c.im.p;
        size_t undo=a.history.back.size();
        a.press(145,167);
        for(int i=0;i<100;i++)a.motion(920-i%8,590);
        assert(a.down&&a.c.pending.empty()&&a.c.im.p==initial&&a.history.back.size()==undo);
        a.render();a.release();a.render();
        assert(a.c.im.p!=initial);
        a.history.step(a.c,false);
        assert(a.c.im.p==initial);
    }
    auto finger=[&](Uint32 type,int id,int x,int y){
        SDL_TouchFingerEvent e{};
        e.type=type;e.touchId=1;e.fingerId=id;e.x=(x+.25f)/1200;e.y=(y+.25f)/720;
        a.touch(e);
    };
    a.brush.tool=Pen;
    auto original=a.c.im.p;
    finger(SDL_FINGERDOWN,1,400,330);
    finger(SDL_FINGERMOTION,1,390,330);
    assert(a.down&&a.c.im.p!=original);
    finger(SDL_FINGERDOWN,2,600,330);
    assert(a.pinching&&!a.down&&a.c.im.p==original&&a.c.pending.empty());
    finger(SDL_FINGERMOTION,1,300,330);
    finger(SDL_FINGERMOTION,2,700,330);
    assert(a.zoom>1.8&&a.zoom<2);
    float z=a.zoom,dx=a.dx;
    finger(SDL_FINGERMOTION,1,350,350);
    finger(SDL_FINGERMOTION,2,750,350);
    assert(abs(a.zoom-z)<.001&&abs(a.dx-dx-50)<.1);
    finger(SDL_FINGERUP,2,750,350);
    finger(SDL_FINGERMOTION,1,500,390);
    finger(SDL_FINGERUP,1,500,390);
    assert(a.c.im.p==original&&a.fingers.empty());
    a.action(16);a.render();
    finger(SDL_FINGERDOWN,3,350,350);
    finger(SDL_FINGERMOTION,3,500,380);
    finger(SDL_FINGERUP,3,500,380);
    assert(a.c.im.p!=original);
    a.close();SDL_DestroyRenderer(a.ren);SDL_FreeSurface(screen);SDL_Quit();
    puts("PASS UI");
}
