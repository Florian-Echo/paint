// Paint loading/animation preview. Build the entire CMake project.
#include "hp7.hpp"
#include <chrono>
#ifdef PAINT_TEST_CENTER
#include "test_center.hpp"
#endif
namespace paint { void resetLoaderTexture(SDL_Renderer* renderer); }

int main(int argc,char** argv){
#ifdef PAINT_TEST_CENTER
    // Headless fresh-process run: no SDL init, no window, prints the report
    // and exits with the number of failing checks (0 on success).
    for(int i=1;i<argc;i++)
        if(std::string(argv[i])=="--test-center")
            return paint::tc::runConsole();
#endif
    using Clock=std::chrono::steady_clock;
    const auto began=Clock::now();
    auto ms=[&](){return std::chrono::duration<double,std::milli>(Clock::now()-began).count();};
    bool firstFrame=true;
    SDL_SetHint(SDL_HINT_TOUCH_MOUSE_EVENTS,"0");
    SDL_SetHint("SDL_MOUSE_TOUCH_EVENTS","0");
    SDL_SetHint(SDL_HINT_ORIENTATIONS,"LandscapeLeft LandscapeRight");
    if(SDL_Init(SDL_INIT_VIDEO)!=0)return 1;
    const double sdlMs=ms();
    auto win=SDL_CreateWindow("Paint - Prebuilt Preview",SDL_WINDOWPOS_CENTERED,SDL_WINDOWPOS_CENTERED,
        1200,720,SDL_WINDOW_RESIZABLE);
    if(!win){SDL_Quit();return 2;}
    const double windowMs=ms();
    paint::App app;
    const double canvasMs=ms();
    app.ren=SDL_CreateRenderer(win,-1,SDL_RENDERER_ACCELERATED|SDL_RENDERER_PRESENTVSYNC);
    if(!app.ren)app.ren=SDL_CreateRenderer(win,-1,SDL_RENDERER_SOFTWARE);
    if(!app.ren){SDL_DestroyWindow(win);SDL_Quit();return 3;}
    SDL_RenderSetLogicalSize(app.ren,1200,720);
    const double rendererMs=ms();
    app.init();
    const double initMs=ms();
    bool run=true;
    bool background=false;
    while(run){
        const auto frameStart=Clock::now();
        auto remaining=[&](){
            double spent=std::chrono::duration<double,std::milli>(Clock::now()-frameStart).count();
            // Present may already wait for VSync. Never add another full frame
            // delay after it, but still sleep on fast software rendering.
            return int(std::max(0.0,16.67-spent));
        };
        app.finishTask();
#ifdef PAINT_TEST_CENTER
        if(app.menu==10)app.refresh=true; // keep the dev panel live (progress/scroll)
#endif
        if(app.busy()){
            // Only lifecycle events are handled while a worker reads the canvas.
            // No canvas/UI editing, no SDL renderer work on the worker.
            if(!background)app.renderLoading();
            SDL_Event event;
            if(SDL_WaitEventTimeout(&event,background?100:remaining())){
                do{
                    if(event.type==SDL_QUIT)run=false;
                    if(event.type==SDL_APP_WILLENTERBACKGROUND)background=true;
                    if(event.type==SDL_APP_DIDENTERFOREGROUND)background=false;
                    if(event.type==SDL_RENDER_DEVICE_RESET){
                        paint::resetLoaderTexture(app.ren);
                        SDL_DestroyTexture(app.gradient);app.gradient=nullptr;
                        SDL_DestroyTexture(app.tex);app.tex=nullptr;app.refresh=true;
                    }
                }while(run&&SDL_PollEvent(&event));
            }
            continue;
        }
        if(!background&&(app.refresh||app.animationPreview)){
            app.render();
            if(firstFrame){
                const double renderMs=ms();
                app.bootMs=int(std::lround(renderMs));
                if(app.menu==2)app.refresh=true;
                SDL_Log("PAINT_BOOT_MS SDL=%.1f WINDOW=%.1f CANVAS=%.1f RENDERER=%.1f APP_INIT=%.1f FIRST_FRAME=%.1f TOTAL=%.1f",
                    sdlMs,windowMs-sdlMs,canvasMs-windowMs,rendererMs-canvasMs,initMs-rendererMs,renderMs-initMs,renderMs);
                firstFrame=false;
            }
        }
        SDL_Event e;
        if(SDL_WaitEventTimeout(&e,app.animationPreview&&!background?remaining():100)){
            int batch=0;
            do{
                switch(e.type){
                    case SDL_QUIT:run=false;break;
                    case SDL_APP_WILLENTERBACKGROUND:background=true;app.resetTouch();app.autosave();break;
                    case SDL_APP_DIDENTERFOREGROUND:background=false;app.refresh=true;break;
                    case SDL_RENDER_DEVICE_RESET:
                        paint::resetLoaderTexture(app.ren);SDL_DestroyTexture(app.gradient);app.gradient=nullptr;SDL_DestroyTexture(app.tex);app.tex=nullptr;app.refresh=true;break;
                    case SDL_WINDOWEVENT:
                        if(e.window.event==SDL_WINDOWEVENT_FOCUS_LOST)app.resetTouch();
                        app.refresh=true;break;
                    case SDL_TEXTINPUT:
                        if(app.menu==6){
                            std::string add=e.text.text;
                            if(app.layerName.size()+add.size()<=48&&add.find_first_of("\r\n")==std::string::npos)
                                app.layerName+=add;
                            app.refresh=true;
                        }
                        break;
                    case SDL_KEYDOWN:
                        if(app.menu==6){
                            auto key=e.key.keysym.sym;
                            if(key==SDLK_BACKSPACE&&!app.layerName.empty()){
                                size_t i=app.layerName.size()-1;
                                while(i&&(app.layerName[i]&192)==128)--i;
                                app.layerName.resize(i);app.refresh=true;
                            }
                            if(key==SDLK_RETURN||key==SDLK_ESCAPE||key==SDLK_AC_BACK)app.finishName(key==SDLK_RETURN);
                            break;
                        }
                        if(e.key.keysym.sym==SDLK_ESCAPE||e.key.keysym.sym==SDLK_AC_BACK){
                            if(app.animationPreview)app.action(55);
                            else if(app.menu){app.menu=0;app.refresh=true;}else run=false;
                        }
                        break;
                    case SDL_FINGERDOWN:
                    case SDL_FINGERMOTION:
                    case SDL_FINGERUP:app.touch(e.tfinger);break;
                    case SDL_MOUSEBUTTONDOWN:
                        if(e.button.which!=SDL_TOUCH_MOUSEID&&app.fingers.empty()&&e.button.button==SDL_BUTTON_LEFT&&!app.down)app.press(e.button.x,e.button.y);
                        break;
                    case SDL_MOUSEMOTION:
                        if(e.motion.which!=SDL_TOUCH_MOUSEID&&app.fingers.empty())app.motion(e.motion.x,e.motion.y);
                        break;
                    case SDL_MOUSEBUTTONUP:
                        if(e.button.which!=SDL_TOUCH_MOUSEID&&app.fingers.empty()&&e.button.button==SDL_BUTTON_LEFT){
                            app.motion(e.button.x,e.button.y);app.release();
                        }
                        break;
                }
                if(app.busy()||(app.refresh&&!app.down&&!app.pinching))break;
            }while(run&&++batch<12&&SDL_PollEvent(&e));
        }
        if(!app.busy()&&!app.animationPreview&&app.autoPending&&!app.down&&app.fingers.empty()&&SDL_GetTicks()-app.changed>5000)app.autosave();
    }
    app.close();
    paint::resetLoaderTexture(app.ren);
    SDL_DestroyRenderer(app.ren);SDL_DestroyWindow(win);SDL_Quit();
    return 0;
}
