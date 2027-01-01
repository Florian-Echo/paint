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
    vector<Bounds> regions(int w,int h)const;
};
struct Tile {
    int x,y;
    array<Color,side*side> data{};
    void transfer(Image& im,bool swapPixels);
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
enum BrushTip { Round, Soft, Pencil, Marker };
struct Stroke {
    Color ink=black;
    int radius=4,alpha=255;
    BrushTip tip=Round;
    vector<Point> points;
};
using Strokes=vector<shared_ptr<const Stroke>>;
using Scene=shared_ptr<const Strokes>; // Null identifies a raster layer.
constexpr int maxStrokePoints=16384, maxLayerPoints=65536, maxStrokes=2048;
bool validScene(const Strokes& scene);
struct Layer {
    string name="Paper";
    bool visible=true,locked=false;
    int opacity=255;
    Scene strokes;
    vector<Color> pixels; // The selected layer lives in Canvas::im.
};
struct Change:deque<Tile>{int layer=0;Scene strokes;};
struct Canvas {
    Image im;
    vector<Layer> layers{Layer{}};
    int active=0;
    int limit()const{return min(8,int(48*1024*1024/(4*im.p.size())));}
    Layer& current(){return layers[active];}
    const vector<Color>& pixels(int i)const{return active==i?im.p:layers[i].pixels;}
    void select(int i);
    bool insert(bool duplicate,bool editable=false);
    bool drop(bool merge);
    void reorder(int to);
    Color composite(size_t k)const{
        Color out=0;
        for(int i=0;i<int(layers.size());i++)
            if(layers[i].visible)out=over(out,pixels(i)[k],layers[i].opacity);
        return out;
    }
    Image flatten(bool matte=false)const;
    DirtyTiles dirty;
    Change pending;
    array<int,6400> index{};
    explicit Canvas(Image image=Image()):im(move(image)){invalidate();}
    void invalidate(){dirty.invalidate();}
    vector<unsigned char> coverage;
    Tile& capture(int x,int y){
        int& slot=index[y/side*80+x/side];
        if(!slot){
            pending.emplace_back();
            auto& tile=pending.back();
            tile.x=x/side*side;tile.y=y/side*side;
            tile.transfer(im,false);
            if(!coverage.empty()){
                for(int j=tile.y;j<min(im.h,tile.y+side);j++){
                    auto start=coverage.begin()+j*im.w+tile.x;
                    fill_n(start,min(side,im.w-tile.x),0);
                }
            }
            slot=int(pending.size());
        }
        return pending[slot-1];
    }
    void set(int x,int y,Color color){
        if(!im.inside(x,y)||im.at(x,y)==color)return;
        capture(x,y);
        im.at(x,y)=color;
        dirty.mark(x,y);
    }
    void put(int x,int y,Color ink,int alpha,bool variable=false){
        if(!alpha||!im.inside(x,y))return;
        if(variable&&coverage.empty())coverage.resize(im.p.size(),0);
        auto& tile=capture(x,y);
        if(variable){
            auto& best=coverage[y*im.w+x];
            if(best>=alpha)return;
            best=alpha;
        }
        Color old=tile.data[y%side*side+x%side];
        if(ink)im.at(x,y)=over(old,ink,alpha);
        else{
            unsigned a=((old>>24)*(255-alpha)+127)/255;
            im.at(x,y)=a?((old&0xffffff)|(a<<24)):0;
        }
        dirty.mark(x,y);
    }
    void endPixels(){pending.clear();index.fill(0);}
    void exchange(Change& c);
    void cancel();
};
}
