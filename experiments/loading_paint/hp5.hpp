#pragma once
#include "hp4.hpp"
#ifdef PAINT_CONSOLE_ONLY
#include <dlfcn.h>
#else
#if __has_include(<SDL2/SDL.h>)
#include <SDL2/SDL.h>
#else
#include <SDL.h>
#endif
#endif
namespace paint {
// Load system zlib without requiring a separate linker flag in Cxxdroid.
struct Zlib {
    using Fn=int(*)(unsigned char*,unsigned long*,const unsigned char*,unsigned long);
    Fn pack=nullptr,unpack=nullptr;
    void* lib=nullptr;
    Zlib(){
#ifdef PAINT_CONSOLE_ONLY
        for(auto name:{"libz.so","libz.so.1"})
            if((lib=dlopen(name,RTLD_NOW|RTLD_LOCAL)))break;
        if(lib){
            pack=reinterpret_cast<Fn>(dlsym(lib,"compress"));
            unpack=reinterpret_cast<Fn>(dlsym(lib,"uncompress"));
        }
#else
        for(auto name:{"libz.so","libz.so.1","zlib1.dll"})
            if((lib=SDL_LoadObject(name)))break;
        if(lib){
            pack=(Fn)SDL_LoadFunction(lib,"compress");
            unpack=(Fn)SDL_LoadFunction(lib,"uncompress");
        }
#endif
    }
};
// First compression/decompression request initializes zlib (thread-safe
// local static); a clean launch, drawing, and BMP do not load it.
Zlib& zlibApi();
// 0 = untouched, 1 = available, 2 = unavailable, without triggering the load.
int compressionState();
using CodecCrcFn=uint32_t(*)(const unsigned char*,size_t);
extern thread_local CodecCrcFn codecCrc;
unsigned crc(const string& s,size_t start,size_t n);
void append32(string& s,unsigned x);
unsigned read32(const string& s,size_t i);
void chunk(string& s,const string& name,const string& data);
string png(const Image& im);
bool unpng(const string& in,Image& out);
inline const string alphabet="ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
string encode(const Image& im,const Brush* brush=nullptr);
bool decode(const string& code,Image& out,Brush& brush);
}
