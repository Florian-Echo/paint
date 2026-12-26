// Paint 0.1 for Cxxdroid. Keep hp1.hpp ... hp7.hpp beside this file.
#include <SDL2/SDL.h>
#if __has_include(<SDL2/SDL_ttf.h>)
#include <SDL2/SDL_ttf.h>
#endif
#include "hp7.hpp"

int main(int argc,char** argv){
    SDL_SetHint(SDL_HINT_TOUCH_MOUSE_EVENTS,"1");
    SDL_SetHint(SDL_HINT_ORIENTATIONS,"LandscapeLeft LandscapeRight");
    if(SDL_Init(SDL_INIT_VIDEO)!=0)return 1;
    auto win=SDL_CreateWindow("Paint",SDL_WINDOWPOS_CENTERED,SDL_WINDOWPOS_CENTERED,
        1200,720,SDL_WINDOW_RESIZABLE);
    if(!win){SDL_Quit();return 2;}
    paint::App app;
    app.ren=SDL_CreateRenderer(win,-1,SDL_RENDERER_ACCELERATED|SDL_RENDERER_PRESENTVSYNC);
    if(!app.ren)app.ren=SDL_CreateRenderer(win,-1,SDL_RENDERER_SOFTWARE);
    if(!app.ren){SDL_DestroyWindow(win);SDL_Quit();return 3;}
    SDL_RenderSetLogicalSize(app.ren,1200,720);
    app.init();
    bool run=true;
    while(run){
        if(app.refresh)app.render();
        SDL_Event e;
        if(SDL_WaitEventTimeout(&e,100)){
            int batch=0;
            do{
                switch(e.type){
                    case SDL_QUIT:run=false;break;
                    case SDL_APP_WILLENTERBACKGROUND:app.release();app.autosave();break;
                    case SDL_RENDER_DEVICE_RESET:
                        SDL_DestroyTexture(app.tex);app.tex=nullptr;app.refresh=true;break;
                    case SDL_WINDOWEVENT:
                        if(e.window.event==SDL_WINDOWEVENT_FOCUS_LOST)app.release();
                        app.refresh=true;break;
                    case SDL_KEYDOWN:
                        if(e.key.keysym.sym==SDLK_ESCAPE||e.key.keysym.sym==SDLK_AC_BACK){
                            if(app.menu){app.menu=0;app.refresh=true;}else run=false;
                        }
                        break;
                    case SDL_MOUSEBUTTONDOWN:
                        if(e.button.button==SDL_BUTTON_LEFT&&!app.down)app.press(e.button.x,e.button.y);
                        break;
                    case SDL_MOUSEMOTION:app.motion(e.motion.x,e.motion.y);break;
                    case SDL_MOUSEBUTTONUP:
                        if(e.button.button==SDL_BUTTON_LEFT){
                            app.motion(e.button.x,e.button.y);app.release();
                        }
                        break;
                }
                if(app.refresh&&!app.down)break;
            }while(run&&++batch<12&&SDL_PollEvent(&e));
        }
        if(app.autoPending&&!app.down&&SDL_GetTicks()-app.changed>5000)app.autosave();
    }
    app.close();
    SDL_DestroyRenderer(app.ren);SDL_DestroyWindow(win);SDL_Quit();
    return 0;
}
