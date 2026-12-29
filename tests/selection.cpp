#include "../src/hp7.hpp"
#include <cassert>
using namespace paint;

int main(int,char**){
    assert(SDL_Init(SDL_INIT_VIDEO)==0);
    auto screen=SDL_CreateRGBSurfaceWithFormat(0,1200,720,32,SDL_PIXELFORMAT_ARGB8888);
    assert(screen);
    App a;
    a.ren=SDL_CreateSoftwareRenderer(screen);
    assert(a.ren);
    a.c=Canvas(Image(128,96));
    a.render();
    auto click=[&](int x,int y){a.press(x,y);a.release();a.render();};
    auto at=[&](int x,int y){
        auto d=a.view();
        return Point{d.x+(2*x+1)*d.w/(2*a.c.im.w),d.y+(2*y+1)*d.h/(2*a.c.im.h)};
    };
    auto drag=[&](int x,int y,int endX,int endY){
        auto start=at(x,y),finish=at(endX,endY);
        a.press(start.x,start.y);a.motion(finish.x,finish.y);a.release();a.render();
    };
    click(60,33);click(760,534);
    assert(a.c.current().strokes&&a.c.active==1);
    click(875,155);
    click(1100,30);click(480,238);
    assert(a.brush.tip==Soft);
    a.brush.radius=3;a.brush.alpha=150;a.brush.ink=0xff0055ee;
    drag(5,42,120,42);
    a.brush.tip=Round;a.brush.ink=0xffff3300;
    drag(61,11,61,85);
    auto strokes=a.c.current().strokes;
    auto original=a.c.im.p;
    assert(strokes->size()==2&&original==renderStrokes(128,96,*strokes).p);
    click(980,30);click(350,215);
    drag(9,40,14,43);
    assert(a.selected==vector<size_t>{0}); // Select the entire horizontal stroke.
    click(980,30);click(350,277);drag(12,42,12,50);
    assert(a.c.current().strokes->at(0)->points.front().y==50);
    assert(a.c.im.at(10,42)==0&&a.c.im.at(10,50)!=0&&a.c.im.at(61,42)!=0);
    click(450,30);
    assert(a.c.current().strokes==strokes&&a.c.im.p==original);
    click(530,30);
    assert(a.c.current().strokes->at(0)->points.front().y==50);
    drag(9,48,14,52);
    click(980,30);click(510,277);
    assert(a.c.current().strokes->at(0)->points.front().x==
           a.c.current().strokes->at(0)->points.back().x);
    auto expected=a.c.im.p;
    auto code=projectCode(a.c,a.brush);
    Canvas restored(Image(1,1));Brush brush;
    assert(loadProject(code,restored,brush)&&restored.im.p==expected&&restored.active==1);
    assert(restored.current().strokes->size()==2&&projectCode(restored,brush)==code);
    assert(!loadProject(code.substr(0,code.size()-10),restored,brush));
    assert(restored.im.p==expected);

    // Lasso and ellipse include different pixels from a rectangular selection.
    auto ellipse=selectionMask(SelectEllipse,{0,0},{10,10},{});
    assert(ellipse.contains(5,5)&&!ellipse.contains(0,0));
    auto lasso=selectionMask(SelectLasso,{0,0},{0,10},{{0,0},{10,0},{0,10}});
    assert(lasso.contains(3,3)&&!lasso.contains(8,8));
    a.clearSelection();
    a.c.select(0);a.c.im.at(10,10)=0xff3265e1;
    click(980,30);click(350,215);drag(10,10,11,11);
    auto before=a.c.im.p;
    click(980,30);click(350,277);drag(10,10,20,20);
    assert(a.c.im.at(10,10)==0&&a.c.im.at(20,20)==0xff3265e1);
    click(450,30);assert(a.c.im.p==before);
    SDL_DestroyTexture(a.gradient);
    SDL_DestroyTexture(a.tex);
    SDL_DestroyRenderer(a.ren);SDL_FreeSurface(screen);SDL_Quit();
    puts("PASS selection, stroke replay, transforms, undo/redo and PT3");
}
