// Desktop-only: link hp15.cpp + hp16.cpp and SDL2, not the IDE app.
// Warmup and 180 frames use the same fixed path/time for old and new builds.
#include "hp13.hpp"
#include <chrono>
#include <cassert>
#include <iostream>
using namespace paint;
int main(int argc,char** argv){
 assert(SDL_Init(SDL_INIT_VIDEO)==0);
 SDL_Window* win=nullptr;
 SDL_Surface* screen=nullptr;
 SDL_Renderer* r=nullptr;
 if(argc>1){
   SDL_SetHint(SDL_HINT_RENDER_DRIVER,"opengles2");
   win=SDL_CreateWindow("Flow bench",0,0,1200,720,SDL_WINDOW_HIDDEN);
   assert(win);r=SDL_CreateRenderer(win,-1,SDL_RENDERER_ACCELERATED);assert(r);
 }else{
   screen=SDL_CreateRGBSurfaceWithFormat(0,1200,720,32,SDL_PIXELFORMAT_ARGB8888);
   assert(screen);r=SDL_CreateSoftwareRenderer(screen);assert(r);
 }
 std::string backend;
 // Warm-up outside measurement; preparation separately logged.
 for(int i=0;i<5;i++){backend=drawLoader(r,3000+i*10,1,true,true);SDL_RenderPresent(r);}
 auto start=std::chrono::steady_clock::now();
 for(int i=0;i<180;i++){drawLoader(r,3000+i*17,1,true,true);SDL_RenderPresent(r);}
 auto ms=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-start).count();
 std::cout<<backend<<" / "<<ms/180<<" ms/frame (render + present, no readback/UI)\n";
 SDL_DestroyRenderer(r);if(screen)SDL_FreeSurface(screen);if(win)SDL_DestroyWindow(win);SDL_Quit();
}
