#include "hp7.hpp"
#include <random>

namespace paint {
bool App::beginTask(int id,const string& path){
    if(busy()||animationPreview||down)return false;
    string input;
    if(id==42){
        char* raw=SDL_GetClipboardText();
        if(raw){
            if(strlen(raw)<=20*1024*1024)input=raw;
            SDL_free(raw);
        }
    }
    task.id=id;
    static std::mt19937 rng(static_cast<unsigned>(SDL_GetPerformanceCounter()));
    task.variant=int(rng()%2);
    task.started=SDL_GetTicks();
    task.done.store(false,std::memory_order_relaxed);
    task.result=TaskResult{};
    task.active=true;
    const Canvas* source=&c;
    Brush snapshot=brush;
    int chosenSlot=slot;
    try{
        task.worker=std::thread([this,id,path,input=move(input),source,snapshot,chosenSlot](){
            try{task.result=executeTask(id,path,input,*source,snapshot,chosenSlot);}
            catch(...){task.result.ok=false;}
            task.done.store(true,std::memory_order_release);
        });
    }catch(...){
        task.active=false;
        return false; // use the existing synchronous action if thread creation fails
    }
    refresh=true;
    return true;
}

void App::finishTask(bool wait){
    if(!task.active)return;
    if(!wait&&!task.done.load(std::memory_order_acquire))return;
    if(task.worker.joinable())task.worker.join();
    task.active=false;
    auto result=move(task.result);
    lastCodec=result.module?"Dynamic module":"Built-in fallback";
    SDL_Log("PAINT_CODEC %s; TASK %d %s; ANIMATION %s; %s",
            result.module?"MODULE_OK":"BUILTIN_FALLBACK",task.id,result.ok?"PASS":"FAIL",
            task.variant==0?"A+B":"A+C",result.moduleNote.c_str());
    if(task.id==40||task.id==41){
        if(result.ok)status=SDL_SetClipboardText(result.clipboard.c_str())==0?"Copied":"Copy failed";
        else status=result.message;
    }else{
        status=result.message.empty()?"Background task failed":result.message;
        if(result.ok&&task.id==34)edited=false;
        if(result.ok&&result.incoming){
            history=History();clearSelection();selecting=false;
            c=move(*result.incoming);brush=result.brush;
            SDL_DestroyTexture(tex);tex=nullptr;
            zoom=1;dx=dy=0;edited=task.id!=37;autoPending=false;
        }
    }
    // Ignore input that happened while frozen; a fresh finger-down is needed.
    fingers.clear();down=false;slider=-1;pinching=false;
    touchStarted=false;ignoreTouch=false;refresh=true;
}

void App::renderLoading(){
    auto elapsed=SDL_GetTicks()-task.started;
    auto backend=drawLoader(ren,elapsed,task.variant,dark);
    if(loaderBackend!=backend){loaderBackend=backend;SDL_Log("PAINT_ANIMATION_BACKEND %s",backend.c_str());}
    string text=(task.id==34||task.id==35||task.id==43)?"Saving":
        (task.id==40||task.id==41)?"Encoding":"Opening";
    label({360,490,480,50},text,white);
    SDL_RenderPresent(ren);
}

void App::renderAnimationPreview(){
    const Uint32 now=SDL_GetTicks();
    static Uint32 epoch=0,last=0;static unsigned frames=0,fps=0;
    if(epoch!=previewStarted||now-last>2500){epoch=previewStarted;last=now;frames=0;fps=0;}
    ++frames;
    if(now-last>=1000){fps=unsigned((frames*1000.0)/(now-last)+.5);last=now;frames=0;}
    auto backend=drawLoader(ren,now-previewStarted,previewVariant,dark,forceLoaderFallback);
    if(loaderBackend!=backend){loaderBackend=backend;last=now;frames=0;fps=0;SDL_Log("PAINT_ANIMATION_BACKEND %s",backend.c_str());}
    // No canvas textures, worker task, saving or file access in this preview.
    const Color oldPaper=paper, oldFg=fg;
    paper=0xff303941;fg=white;
    buttons.clear();
    label({180,45,840,48},"Animation Preview",white);
    label({160,475,880,43},previewVariant==0?"A+B  /  Breathing":"A+C  /  Flow",white);
    btn(152,535,180,"A+B",52,previewVariant==0);
    btn(344,535,180,"A+C",53,previewVariant==1);
    btn(536,535,180,"Replay",54);
    btn(728,535,320,"Close",55);
    btn(375,599,450,forceLoaderFallback?"Fallback ON":"Fallback OFF",56,forceLoaderFallback,40);
    label({100,650,1000,31},backend+" / "+(fps?to_string(fps)+" FPS":"measuring FPS"),white);
    for(const auto& b:buttons)drawButton(b);
    paper=oldPaper;fg=oldFg;
    SDL_RenderPresent(ren);refresh=false;
}
}
