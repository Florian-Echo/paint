#include "../src/hp7.hpp"
#include <cassert>
using namespace paint;
int main(int,char**){
    Brush b;Canvas c(Image(80,60));History h;
    b.alpha=123;b.radius=6;b.ink=0xff4677aa;
    auto legacy=encode(c.im,&b);
    assert(saveFile("legacy.paint",legacy));
    Canvas v(Image(1,1));Brush q;
    assert(!loadProject(legacy,v,q)); // The standalone upgrader owns legacy project versions.
    assert(c.insert(false));c.current().name="Blue sky";
    b.stamp(c,30,20);h.commit(c);
    assert(c.im.at(30,20)==0x7b4677aa);
    b.tool=Erase;b.alpha=255;b.stamp(c,30,20);h.commit(c);
    assert(c.im.at(30,20)==0&&c.composite(20*80+30)==white);
    c.select(0);h.step(c,false);assert(c.active==1&&c.im.at(30,20)==0x7b4677aa);
    c.current().opacity=128;c.layers[0].visible=false;c.layers[0].locked=true;
    auto code=projectCode(c,b);
    assert(loadProject(code,v,q)&&v.active==1&&v.layers.size()==2);
    assert(v.current().name=="Blue sky"&&v.layers[0].locked&&!v.layers[0].visible);
    assert(v.current().opacity==128&&v.im.p==c.im.p&&v.pixels(0)==c.pixels(0));
    assert(v.flatten().p==c.flatten().p);
    Image transparent(1,1);
    assert(unpng(png(v.flatten()),transparent)&&transparent.p==v.flatten().p);
    code[10]^=1;assert(!loadProject(code,v,q)&&v.layers.size()==2);
    assert(!v.drop(true));v.layers[0].visible=true;v.layers[0].locked=false;
    auto result=v.flatten().p;assert(v.drop(true)&&v.im.p==result);
    assert(v.insert(true)&&v.im.p==result);v.reorder(0);assert(v.drop(false)&&v.active==0);
    assert(SDL_Init(SDL_INIT_VIDEO)==0);
    auto screen=SDL_CreateRGBSurfaceWithFormat(0,1200,720,32,SDL_PIXELFORMAT_ARGB8888);
    App app;app.ren=SDL_CreateSoftwareRenderer(screen);app.dir="./";app.render();
    auto click=[&](int x,int y){app.press(x,y);app.release();app.render();};
    click(60,30);click(690,210);assert(app.c.active==1);
    click(595,260);assert(app.c.layers[0].locked);
    click(680,470);assert(app.c.current().opacity==242);
    SDL_SaveBMP(screen,"layers.bmp");
    click(875,150);click(400,250);assert(app.c.im.at(0,0)==0);
    app.action(34,true);app.action(37,true);assert(app.c.active==1&&app.c.layers[0].locked);
    app.close();SDL_DestroyRenderer(app.ren);SDL_FreeSurface(screen);SDL_Quit();
    puts("PASS layers");
}
