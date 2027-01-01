#include <cstdio>
#include <dlfcn.h>
using Probe = int(*)(int);
int main(int argc, char** argv) {
    // Pass the exact module built alongside this executable, not an arbitrary library.
    const char* path = argc > 1 ? argv[1] : "./libpaint_env_probe.so";
    std::printf("MODULE path=%s\n",path);
    for(int i=0;i<2;++i) {
        void* handle=dlopen(path,RTLD_NOW|RTLD_LOCAL);
        if(!handle) { const char* err=dlerror(); std::printf("DLOPEN FAIL cycle=%d %s\n",i+1,err?err:"unknown"); return 1; }
        (void)dlerror();
        auto fn=reinterpret_cast<Probe>(dlsym(handle,"paint_env_probe"));
        const char* err=dlerror();
        if(err || !fn) {
            std::printf("DLSYM FAIL cycle=%d %s\n",i+1,err?err:"null function");
            dlclose(handle); return 2;
        }
        int value=fn(11);
        std::printf("DLSYM %s cycle=%d result=%d expected=40\n",value==40?"PASS":"FAIL",i+1,value);
        int close=dlclose(handle);
        if(close!=0) { const char* e=dlerror(); std::printf("DLCLOSE FAIL %s\n",e?e:"unknown"); return 3; }
        std::printf("DLCLOSE PASS cycle=%d (not proof of unmapping)\n",i+1);
        if(value!=40) return 4;
    }
    std::puts("MODULE_REOPEN PASS"); return 0;
}
