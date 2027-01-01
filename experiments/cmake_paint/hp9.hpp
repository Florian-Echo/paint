#pragma once
#include "hp8.hpp"
namespace paint {
enum SelectShape { SelectBox, SelectEllipse, SelectLasso };
enum Edit { MoveSelection, RotateSelection, FlipHorizontal, FlipVertical,
            EnlargeSelection, ShrinkSelection, DeleteSelection, PasteSelection };
struct Mask {
    int x=0,y=0,w=0,h=0;
    vector<unsigned char> bits;
    bool contains(int px,int py)const{
        int u=px-x,v=py-y;
        return u>=0&&v>=0&&u<w&&v<h&&bits[v*w+u];
    }
    bool empty()const{return bits.empty()||none_of(bits.begin(),bits.end(),[](auto v){return v;});}
};
Mask selectionMask(SelectShape shape,Point a,Point b,const vector<Point>& path);
struct StrokeProbe {
    const Image& im;
    const Mask& mask;
    bool hit=false,outside=false;
    void put(int x,int y,Color,int alpha,bool){
        if(!alpha||!im.inside(x,y))return;
        if(mask.contains(x,y))hit=true;
        else outside=true;
    }
};
Bounds strokeBounds(const Stroke& s);
vector<size_t> selectStrokes(const Canvas& c,const Mask& mask,bool inside,bool tap);
struct Transform {
    Edit edit;
    int w,h,dx=0,dy=0;
    int width()const;
    int height()const;
    Point apply(Point p)const;
    Point source(int x,int y)const;
};
struct PixelClip {
    Mask mask;
    vector<Color> pixels;
};
PixelClip copyPixels(Canvas& c,const Mask& mask);
void erasePixels(Canvas& c,const Mask& mask);
Mask pastePixels(Canvas& c,const PixelClip& clip,const Transform& change,bool replace);
Bounds selectionBounds(const Strokes& strokes,const vector<size_t>& ids);
shared_ptr<const Stroke> transformStroke(const Stroke& old,Bounds box,const Transform& change);
bool replaceStrokes(Canvas& c,History& history,shared_ptr<Strokes> next);
}
