#pragma once
#include "hp8.hpp"
#include <atomic>
#include <thread>
#if __has_include(<SDL2/SDL.h>)
#include <SDL2/SDL.h>
#else
#include <SDL.h>
#endif

namespace paint {
// The GUI owns the canvas. Exactly one task may read it while editing is frozen.
// Results are transferred to the GUI thread only after joining.
struct TaskResult {
    bool ok=false,module=false;
    string message,clipboard,moduleNote;
    unique_ptr<Canvas> incoming;
    Brush brush;
};
struct TaskState {
    std::thread worker;
    std::atomic<bool> done{false};
    bool active=false;
    int id=0,variant=0;
    Uint32 started=0;
    TaskResult result;
    ~TaskState(){if(worker.joinable())worker.join();}
    TaskState()=default;
    TaskState(const TaskState&)=delete;
    TaskState& operator=(const TaskState&)=delete;
};
bool backgroundAction(int id);
TaskResult executeTask(int id,const string& path,const string& input,const Canvas& canvas,Brush brush,int slot);
string drawLoader(SDL_Renderer* renderer,Uint32 elapsed,int variant,bool dark,bool forceFallback=false);
}
