#include "hp6.hpp"
#ifndef PAINT_CONSOLE_ONLY
#if __has_include(<SDL2/SDL.h>)
#include <SDL2/SDL.h>
#else
#include <SDL.h>
#endif
#endif

namespace paint {

string readFile(const string& path){
    ifstream in(path,ios::binary|ios::ate);
    auto n=in.tellg();
    if(n<=0||n>21*1024*1024)return {};
    string data(size_t(n),0);
    in.seekg(0);
    if(!in.read(data.data(),n))return {};
    return data;
}

bool saveFile(const string& path,const string& data){
    if(data.empty())return false;
    string temp=path+".tmp";
    ofstream f(temp,ios::binary);
    f.write(data.data(),data.size());f.close();
    return f.good()&&rename(temp.c_str(),path.c_str())==0;
}

#ifndef PAINT_CONSOLE_ONLY
bool bmp(const string& path,Image& im,bool save){
    if(save){
        auto s=SDL_CreateRGBSurfaceFrom(im.p.data(),im.w,im.h,32,im.w*4,0xff0000,0xff00,255,0);
        if(!s)return false;
        bool ok=SDL_SaveBMP(s,(path+".tmp").c_str())==0;
        SDL_FreeSurface(s);
        return ok&&rename((path+".tmp").c_str(),path.c_str())==0;
    }
    auto bytes=readFile(path);
    if(bytes.size()<54||bytes.substr(0,2)!="BM")return false;
    auto le=[&](int i){return SDL_Swap32(read32(bytes,i));};
    if(le(14)<40||!valid(le(18),le(22)))return false;
    auto src=SDL_LoadBMP_RW(SDL_RWFromConstMem(bytes.data(),bytes.size()),1);
    if(!src)return false;
    auto s=SDL_ConvertSurfaceFormat(src,SDL_PIXELFORMAT_ARGB8888,0);
    SDL_FreeSurface(src);
    if(!s)return false;
    im=Image(s->w,s->h);
    for(int y=0;y<s->h;y++){
        auto row=(Color*)((char*)s->pixels+s->pitch*y);
        for(int x=0;x<s->w;x++)im.at(x,y)=row[x]|0xff000000;
    }
    SDL_FreeSurface(s);return true;
}
#endif

}
