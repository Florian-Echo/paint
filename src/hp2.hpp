#pragma once
#include "hp1.hpp"
namespace paint {
struct Bounds {
    int l=3000,t=3000,r=-1,b=-1;
    void include(int x,int y){
        l=min(l,x);r=max(r,x);t=min(t,y);b=max(b,y);
    }
    bool empty()const{return r<l;}
};
constexpr int side=32;
struct Tile {
    int x,y;
    array<Color,side*side> data{};
    void transfer(Image& im,bool swapPixels){
        for(int j=0;j<side && y+j<im.h;j++)
            for(int i=0;i<side && x+i<im.w;i++){
                auto& a=data[j*side+i];
                auto& b=im.at(x+i,y+j);
                if(swapPixels) swap(a,b); else a=b;
            }
    }
};
using Change=deque<Tile>;
struct Canvas {
    Image im;
    Bounds dirty;
    Change pending;
    array<int,6400> index{};
    explicit Canvas(Image image=Image()):im(move(image)){invalidate();}
    void invalidate(){dirty.include(0,0);dirty.include(im.w-1,im.h-1);}
    void put(int x,int y,Color ink,int alpha){
        if(!im.inside(x,y))return;
        int& slot=index[y/side*80+x/side];
        if(!slot){
            pending.emplace_back();
            auto& tile=pending.back();
            tile.x=x/side*side; tile.y=y/side*side;
            tile.transfer(im,false);
            slot=int(pending.size());
        }
        // Blend once per stroke, even when brush stamps overlap.
        Color old=pending[slot-1].data[y%side*side+x%side];
        Color out=0xff000000u;
        for(int s:{0,8,16})
            out|=((((old>>s)&255)*(255-alpha)+((ink>>s)&255)*alpha+127)/255)<<s;
        im.at(x,y)=out;
        dirty.include(x,y);
    }
    void exchange(Change& c){
        for(auto& tile:c)tile.transfer(im,true);
        invalidate();
    }
    void cancel(){exchange(pending);pending.clear();index.fill(0);}
};
}
