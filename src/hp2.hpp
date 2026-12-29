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
// Track modified tiles across frames. Horizontal runs are merged vertically
// when their spans agree, keeping both recomposition and texture uploads small.
struct DirtyTiles {
    static constexpr int stride=80; // maximum canvas side / tile side
    array<unsigned char,stride*stride> bits{};
    bool full=true;
    int count=0;
    bool empty()const{return !full&&!count;}
    void clear(){full=false;bits.fill(0);count=0;}
    void invalidate(){full=true;}
    void mark(int x,int y){
        if(full)return;
        auto& b=bits[y/side*stride+x/side];
        if(!b){b=1;++count;}
    }
    vector<Bounds> regions(int w,int h)const{
        int cols=(w+side-1)/side,rows=(h+side-1)/side;
        if(full||count*5>=cols*rows*3)return {{0,0,w-1,h-1}};
        vector<Bounds> result;
        array<int,stride> previous,next;
        previous.fill(-1);
        for(int y=0;y<rows;y++){
            next.fill(-1);
            for(int x=0;x<cols;){
                if(!bits[y*stride+x]){++x;continue;}
                int first=x++;
                while(x<cols&&bits[y*stride+x])++x;
                int l=first*side,r=min(w,x*side)-1,b=min(h,(y+1)*side)-1;
                int id=previous[first];
                if(id>=0&&result[id].r==r)result[id].b=b;
                else{
                    id=int(result.size());result.push_back({l,y*side,r,b});
                }
                next[first]=id;
            }
            previous=next;
        }
        return result;
    }
};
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
// Straight-alpha source over destination.
inline Color over(Color dst,Color src,unsigned opacity=255){
    unsigned a=((src>>24)*opacity+127)/255;
    if(!a)return dst;
    if(a==255)return src;
    unsigned b=(dst>>24)*(255-a),weight=a*255+b;
    Color out=((weight+127)/255)<<24;
    for(int s:{0,8,16})
        out|=((((src>>s)&255)*a*255+((dst>>s)&255)*b+weight/2)/weight)<<s;
    return out;
}
struct Layer {
    string name="Paper";
    bool visible=true,locked=false;
    int opacity=255;
    vector<Color> pixels; // The selected layer lives in Canvas::im.
};
struct Change:deque<Tile>{int layer=0;};
struct Canvas {
    Image im;
    vector<Layer> layers{Layer{}};
    int active=0;
    int limit()const{return min(8,int(48*1024*1024/(4*im.p.size())));}
    Layer& current(){return layers[active];}
    const vector<Color>& pixels(int i)const{return active==i?im.p:layers[i].pixels;}
    void select(int i){
        if(i==active)return;
        im.p.swap(current().pixels);active=i;im.p.swap(current().pixels);
    }
    bool insert(bool duplicate){
        if(int(layers.size())>=limit())return false;
        Layer l;
        if(duplicate){l=current();l.pixels=im.p;l.locked=false;}
        else l.pixels.resize(im.p.size(),0);
        l.name="Layer "+to_string(layers.size()+1);
        layers.insert(layers.begin()+active+1,move(l));select(active+1);
        invalidate();return true;
    }
    bool drop(bool merge){
        if(layers.size()==1||current().locked)return false;
        int i=active;
        if(merge){
            if(!i||!current().visible||!layers[i-1].visible||layers[i-1].locked)return false;
            auto& below=layers[i-1];
            for(size_t j=0;j<im.p.size();j++)
                below.pixels[j]=over(over(0,below.pixels[j],below.opacity),im.p[j],current().opacity);
            below.opacity=255;
        }
        select(i?i-1:1);layers.erase(layers.begin()+i);
        if(!i)active=0;
        invalidate();return true;
    }
    void reorder(int to){
        swap(layers[active],layers[to]);active=to;invalidate();
    }
    Color composite(size_t k)const{
        Color out=0;
        for(int i=0;i<int(layers.size());i++)
            if(layers[i].visible)out=over(out,pixels(i)[k],layers[i].opacity);
        return out;
    }
    Image flatten(bool matte=false)const{
        Image result(im.w,im.h);
        for(size_t k=0;k<im.p.size();k++){
            auto v=composite(k);result.p[k]=matte?over(white,v):v;
        }
        return result;
    }
    DirtyTiles dirty;
    Change pending;
    array<int,6400> index{};
    explicit Canvas(Image image=Image()):im(move(image)){invalidate();}
    void invalidate(){dirty.invalidate();}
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
        if(ink)im.at(x,y)=over(old,ink,alpha);
        else{
            unsigned a=((old>>24)*(255-alpha)+127)/255;
            im.at(x,y)=a?((old&0xffffff)|(a<<24)):0;
        }
        dirty.mark(x,y);
    }
    void exchange(Change& c){
        for(auto& tile:c){
            tile.transfer(im,true);
            dirty.mark(tile.x,tile.y);
        }
    }
    void cancel(){exchange(pending);pending.clear();index.fill(0);}
};
}
